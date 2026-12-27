/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

/* Los dos Golden Sun gastan entre un 25 y un 60 % de sus instrucciones en unos
 * pocos bucles que mezclan el sonido (y en una raiz cuadrada). Aqui se ejecutan de forma nativa, pero con
 * el MISMO resultado que el interprete: memoria, registros, banderas y ciclos.
 *
 * - Se entra al saltar hacia atras un B, o sea, en la cabeza del bucle, y tras
 *   cada evento si el juego se habia quedado a mitad de uno.
 * - El bucle se reconoce por la huella de TODAS sus instrucciones en cada
 *   entrada; si el juego lo cambia (lo reescribe segun el tono), no coincide
 *   y sigue el interprete.
 * - Las vueltas que caben enteras antes del siguiente evento (interrupcion, DMA,
 *   linea...) se hacen de golpe; las demas, instruccion a instruccion, parando
 *   justo donde pararia el interprete.
 */
#include <mgba/internal/arm/arm.h>
#include <mgba/internal/gba/gba.h>

#define INLINE static inline __attribute__((always_inline))
#ifdef _MSC_VER
#undef INLINE
#define INLINE static __forceinline
#endif

#define ROL(X, N) (((X) << (N)) | ((X) >> (32 - (N))))
#define ROR32(X, N) (((X) >> (N)) | ((X) << (32 - (N))))
#define ASR(X, N) ((uint32_t) ((int32_t) (X) >> (N)))

/* Memoria donde un acceso no tiene efectos secundarios */
struct Zone {
	uint8_t* base;
	uint32_t mask;
	int region;
};

INLINE bool _zone(struct GBA* gba, uint32_t address, uint32_t bytes, bool write, struct Zone* z) {
	int region = address >> BASE_OFFSET;
	z->region = region;
	if ((address + bytes) >> BASE_OFFSET != (uint32_t) region) {
		return false;
	}
	if (region == GBA_REGION_IWRAM) {
		z->base = (uint8_t*) gba->memory.iwram;
		z->mask = GBA_SIZE_IWRAM - 1;
		return true;
	}
	if (region == GBA_REGION_EWRAM) {
		z->base = (uint8_t*) gba->memory.wram;
		z->mask = GBA_SIZE_EWRAM - 1;
		return true;
	}
	if (!write && region >= GBA_REGION_ROM0 && region <= GBA_REGION_ROM2) {
		z->base = (uint8_t*) gba->memory.rom;
		z->mask = GBA_SIZE_ROM0 - 1;
		return (address & z->mask) + bytes < gba->memory.romSize;
	}
	return false;
}

/* Los bytes escritos no deben tocar el propio bucle */
INLINE bool _hitsCode(const struct Zone* z, uint32_t address, uint32_t bytes, uint32_t code, uint32_t codeBytes) {
	if (z->region != GBA_REGION_IWRAM) {
		return false;
	}
	return ((address - code + bytes) & (GBA_SIZE_IWRAM - 1)) < codeBytes + bytes;
}

INLINE uint32_t* _word(const struct Zone* z, uint32_t address) {
	return (uint32_t*) &z->base[address & z->mask];
}

INLINE int32_t _s8(const struct Zone* z, uint32_t address) {
	return (int8_t) z->base[address & z->mask];
}

INLINE int _mulWait(uint32_t r) {
	r ^= ASR(r, 31);
	if (!(r >> 8)) {
		return 1;
	}
	if (!(r >> 16)) {
		return 2;
	}
	return r >> 24 ? 4 : 3;
}

/* Costes en ciclos, iguales a los de memory.c con el codigo en IWRAM */
struct Costs {
	int op; /* una instruccion cualquiera */
	int ns; /* extra tras cargar, guardar o multiplicar */
	int branch;
};

INLINE int _ldm(struct GBA* gba, const struct Costs* c, int region, int n) {
	int seq = gba->memory.waitstatesSeq32[region];
	return c->op + c->ns + seq - gba->memory.waitstatesNonseq32[region] + n * (seq + 1) + 1;
}

INLINE int _stm(struct GBA* gba, const struct Costs* c, int region, int n) {
	return _ldm(gba, c, region, n) - 1;
}

/* Banderas tras un SUBS de contador que sigue siendo positivo */
INLINE void _flagsPositive(struct ARMCore* cpu) {
	cpu->cpsr.n = 0;
	cpu->cpsr.z = 0;
	cpu->cpsr.c = 1;
	cpu->cpsr.v = 0;
}

struct Voice {
	uint32_t r3, r6, r7, r9, ip;
	int cycles;
	bool zero;
};

/* Una muestra de una voz con interpolacion. El juego tiene tres versiones segun
 * cuanto avance por muestra: menos de 1, menos de 2, o lo que sea. */
INLINE uint32_t _sample(struct Voice* v, uint32_t acc, uint32_t step, uint32_t volume, const struct Zone* src, int kind, bool first, int extraMul, int extraLoad) {
	if (first || !v->zero) {
		v->r9 = v->r7 * v->ip;
		v->cycles += _mulWait(v->ip) + extraMul;
	}
	if (kind == 0) {
		v->r9 = ASR(v->r9, 22) + (v->r6 << 1);
	} else {
		v->r9 = v->r6 + ASR(v->r9, 23);
	}
	if (v->r9) {
		acc += volume * v->r9;
		v->cycles += _mulWait(v->r9) + 1 + extraMul;
	}
	if (kind == 0) {
		v->r7 += step;
		v->zero = false;
		if (!(v->r7 >> 31)) {
			v->r6 += v->ip;
			v->ip = _s8(src, ++v->r3) - v->r6;
			v->zero = !v->ip;
			v->cycles += extraLoad;
		}
	} else {
		if (kind == 1) {
			v->r6 += v->ip;
			v->r7 += step;
			if (!(v->r7 >> 31)) {
				v->r6 = _s8(src, ++v->r3);
				v->cycles += extraLoad;
			}
		} else {
			v->r7 += step;
			v->r3 += v->r7 >> 23;
			v->r6 = _s8(src, v->r3);
			v->cycles += extraLoad;
		}
		v->ip = _s8(src, ++v->r3) - v->r6;
		v->zero = !v->ip;
		v->cycles += extraLoad;
	}
	v->r7 &= 0x007FFFFF;
	return acc;
}

INLINE void _mix(struct ARMCore* cpu, const struct Costs* c, uint32_t code, int samples, int kind) {
	struct GBA* gba = (struct GBA*) cpu->master;
	uint32_t* r = (uint32_t*) cpu->gprs;
	uint32_t step = r[4];
	uint32_t volume = r[11];
	uint32_t advance = kind == 2 ? (((uint64_t) step + 0x7FFFFF) >> 23) + 2 : 2;
	int32_t left = r[8];
	uint32_t out = r[5];
	uint32_t acc[8];
	struct Zone src;
	struct Zone dst;
	struct Voice v = { r[3], r[6], r[7], r[9], r[12], 0, false };
	int cycles = cpu->cycles;
	bool done = false;

	if (r[2] != 0xFF000000 || (out & 3) || left > 0x4000 || advance > 0x1000) {
		return;
	}
	int fixed = samples / 4 * (_ldm(gba, c, out >> BASE_OFFSET & 0xF, 4) + _stm(gba, c, out >> BASE_OFFSET & 0xF, 4)) + (samples * 9 + 1) * c->op;
	while (left > samples) {
		if (!_zone(gba, out, samples * 4, true, &dst) || !_zone(gba, v.r3, advance * samples, false, &src) || _hitsCode(&dst, out, samples * 4, code, samples * 40)) {
			break;
		}
		struct Voice next = v;
		next.cycles = fixed;
		int extraLoad = 2 + c->ns + (src.region >= GBA_REGION_ROM0 || src.region == GBA_REGION_EWRAM ? gba->memory.waitstatesNonseq16[src.region] : 0);
		int i;
		for (i = 0; i < samples; ++i) {
			acc[i] = _sample(&next, *_word(&dst, out + i * 4), step, volume, &src, kind, i == 0, c->ns, extraLoad);
		}
		if (cycles + next.cycles >= cpu->nextEvent) {
			break;
		}
		for (i = 0; i < samples; ++i) {
			*_word(&dst, out + i * 4) = acc[i];
		}
		r[0] = acc[samples - 4];
		r[1] = acc[samples - 3];
		r[10] = acc[samples - 2];
		r[14] = acc[samples - 1];
		cycles += next.cycles + c->branch;
		out += samples * 4;
		left -= samples;
		v = next;
		done = true;
		if (cycles >= cpu->nextEvent) {
			break;
		}
	}
	if (!done) {
		return;
	}
	r[3] = v.r3;
	r[5] = out;
	r[6] = v.r6;
	r[7] = v.r7;
	r[8] = left;
	r[9] = v.r9;
	r[12] = v.ip;
	cpu->cycles = cycles;
	_flagsPositive(cpu);
}

/* Onda cuadrada */
INLINE void _square(struct ARMCore* cpu, const struct Costs* c, uint32_t code, int samples) {
	static const uint8_t regs4[] = { 0, 1, 10, 14 };
	static const uint8_t regs8[] = { 0, 1, 2, 3, 9, 10, 12, 14 };
	const uint8_t* regs = samples == 4 ? regs4 : regs8;
	struct GBA* gba = (struct GBA*) cpu->master;
	uint32_t* r = (uint32_t*) cpu->gprs;
	uint32_t volume = r[11] << 6;
	uint32_t step = r[4] << 3;
	int32_t left = r[8];
	struct Zone dst;

	if ((r[5] & 3) || left > 0x4000 || !_zone(gba, r[5], 1, true, &dst)) {
		return;
	}
	int cost = _ldm(gba, c, dst.region, samples) + _stm(gba, c, dst.region, samples) + (samples * 4 + 1) * c->op;
	while (left > samples && cpu->cycles + cost < cpu->nextEvent) {
		if (!_zone(gba, r[5], samples * 4, true, &dst) || _hitsCode(&dst, r[5], samples * 4, code, samples * 20)) {
			break;
		}
		int i;
		for (i = 0; i < samples; ++i) {
			uint32_t* p = _word(&dst, r[5]);
			*p = r[7] < r[6] ? *p + volume : *p - volume;
			r[regs[i]] = *p;
			r[7] += step;
			r[5] += 4;
		}
		left -= samples;
		r[8] = left;
		cpu->cycles += cost + c->branch;
		_flagsPositive(cpu);
	}
}

/* GS1: pasa la mezcla a 8 bits y prepara el eco. El juego lo reescribe para dos
 * fuerzas de eco (longer: el eco pesa el doble y la mezcla la mitad) */
INLINE uint32_t _echo1(uint32_t* sum, uint32_t a, uint32_t b, uint32_t* last, int longer) {
	int mix = longer ? 19 : 18;
	int old = longer ? 18 : 19;
	uint32_t bias = longer ? 72 : 40;
	uint32_t hi = ASR(*sum, mix) + ASR(a, old);
	if (hi >> 31) {
		hi += bias;
	}
	uint32_t lo = ASR(ROR32(*sum, 16), mix) + ASR(b, old);
	if (lo >> 31) {
		lo += bias;
	}
	*sum = lo + (hi << 16);
	*last = lo;
	return hi;
}

INLINE void _output1(struct ARMCore* cpu, const struct Costs* c, uint32_t code, int longer) {
	struct GBA* gba = (struct GBA*) cpu->master;
	uint32_t* r = (uint32_t*) cpu->gprs;
	int32_t left = r[9];
	struct Zone src;
	struct Zone dst;

	if ((r[0] & 3) || (r[5] & 3) || r[8] != 0xFF00FF00 || r[10] != 0x80000000 || r[14] != 0x80008000 || left > 0x4000) {
		return;
	}
	if (!_zone(gba, r[0], 1, true, &src) || !_zone(gba, r[5], 1, true, &dst)) {
		return;
	}
	int load = c->op + c->ns + gba->memory.waitstatesNonseq32[dst.region] + 2;
	int cost = _ldm(gba, c, src.region, 4) + _stm(gba, c, src.region, 4) + 4 * load - 2 + 58 * c->op;
	while (left > 4 && cpu->cycles + cost < cpu->nextEvent) {
		if (!_zone(gba, r[0], 16, true, &src) || !_zone(gba, r[5], 1588, true, &dst) || _hitsCode(&src, r[0], 16, code, 260) || _hitsCode(&dst, r[5], 4, code, 260) || _hitsCode(&dst, r[5] + 1584, 4, code, 260)) {
			break;
		}
		uint32_t s1 = *_word(&src, r[0]);
		uint32_t s2 = *_word(&src, r[0] + 4);
		uint32_t s3 = *_word(&src, r[0] + 8);
		uint32_t s4 = *_word(&src, r[0] + 12);
		/* Alguna muestra se sale de rango: la recorta el juego */
		if (((s1 ^ (s1 << 1)) | (s2 ^ (s2 << 1)) | (s3 ^ (s3 << 1)) | (s4 ^ (s4 << 1))) & 0x80008000) {
			break;
		}
		uint32_t r6 = (r[8] & ROR32(s2, 15)) | ((r[8] & ROR32(s1, 15)) >> 8);
		uint32_t r7 = (r[8] & ROR32(s4, 15)) | ((r[8] & ROR32(s3, 15)) >> 8);
		uint32_t left8 = (r6 & 0x0000FFFF) | (r7 << 16);
		uint32_t right8 = (r7 & 0xFFFF0000) | (r6 >> 16);
		uint32_t* p = _word(&dst, r[5] + 1584);
		uint32_t b = *p;
		*p = left8;
		p = _word(&dst, r[5]);
		uint32_t a = *p;
		*p = right8;
		r[5] += 4;
		uint32_t lo;
		_echo1(&s4, a, b, &lo, longer);
		a = ROR32(a, 16);
		b = ROR32(b, 16);
		_echo1(&s2, a, b, &lo, longer);
		a = ROR32(a, 8);
		b = ROR32(b, 8);
		_echo1(&s3, a, b, &lo, longer);
		a = ROR32(a, 16);
		b = ROR32(b, 16);
		r[6] = _echo1(&s1, a, b, &lo, longer);
		r[7] = lo;
		r[11] = a;
		r[12] = b;
		*_word(&src, r[0]) = r[1] = s1;
		*_word(&src, r[0] + 4) = r[2] = s2;
		*_word(&src, r[0] + 8) = r[3] = s3;
		*_word(&src, r[0] + 12) = r[4] = s4;
		r[0] += 16;
		left -= 4;
		r[9] = left;
		cpu->cycles += cost + c->branch;
		_flagsPositive(cpu);
	}
}

/* GS2: lo mismo, con otra reverberacion. Un fotograma si y otro no redondea antes
 * (round: dos instrucciones mas al principio) */
INLINE uint32_t _pack2(uint32_t s, uint32_t round) {
	uint32_t hi = s + ((s & round) >> 9);
	uint32_t lo = hi - (round >> 9);
	return (0xFF00FF00 & ROR32(lo, 15)) | ((0xFF00FF00 & ROR32(hi, 15)) >> 8);
}

INLINE void _output2(struct ARMCore* cpu, const struct Costs* c, uint32_t code, int round) {
	uint32_t bytes = round ? 184 : 176;
	struct GBA* gba = (struct GBA*) cpu->master;
	uint32_t* r = (uint32_t*) cpu->gprs;
	int32_t left = r[9];
	struct Zone src;
	struct Zone dst;
	struct Zone echo;

	if ((r[0] & 3) || (r[5] & 3) || (r[3] & 3) || (r[10] & 1) || r[3] < 8 || r[3] > 0x4000 || r[8] != 0xFF00FF00 || left > 0x4000) {
		return;
	}
	uint32_t r3 = r[3];
	while (left > 2) {
		uint32_t r5 = r[5];
		uint32_t r10 = r[10];
		if (!_zone(gba, r[0], 16, true, &src) || !_zone(gba, r5, r3 + 4, true, &dst) || !_zone(gba, r10, 4, true, &echo)) {
			break;
		}
		if (_hitsCode(&src, r[0], 8, code, bytes) || _hitsCode(&dst, r5, 4, code, bytes) || _hitsCode(&dst, r5 + r3, 4, code, bytes)) {
			break;
		}
		/* El eco se lee tras escribir la salida: si coinciden, que decida el juego */
		if (echo.region == dst.region && (((r10 - r5 + 3) & dst.mask) < 7 || ((r10 - r5 - r3 + 3) & dst.mask) < 7)) {
			break;
		}
		if (src.region == dst.region) {
			break;
		}
		uint32_t s2 = r[2] + (round ? r[14] >> 9 : 0);
		uint32_t s4 = r[4] + (round ? r[14] >> 9 : 0);
		if (((s2 ^ (s2 << 1)) | (s4 ^ (s4 << 1))) & r[14]) {
			break;
		}
		uint32_t ip = _pack2(s2, r[14]);
		uint32_t r7 = _pack2(s4, r[14]);
		uint32_t a = _s8(&dst, r5);
		uint32_t b = _s8(&dst, r5 + 2);
		uint32_t d = _s8(&dst, r5 + r3);
		uint32_t e = _s8(&dst, r5 + r3 + 2);
		int dstWait16 = gba->memory.waitstatesNonseq16[dst.region];
		int cost = (round ? 43 : 41) * c->op + _stm(gba, c, src.region, 2) + _ldm(gba, c, src.region, 2)
		    + _mulWait(a) + _mulWait(b) + _mulWait(d) + _mulWait(e) + 2 + 4 * c->ns /* multiplicaciones */
		    + 4 * (2 + dstWait16 + c->ns) /* lecturas de 8 bits */
		    + 2 * (1 + dstWait16 + c->ns) + 1 + gba->memory.waitstatesNonseq32[dst.region] + c->ns /* escrituras */
		    + 2 * (2 + gba->memory.waitstatesNonseq16[echo.region] + c->ns);
		if (cpu->cycles + cost >= cpu->nextEvent) {
			break;
		}
		uint32_t both = (r7 & 0xFFFF0000) | (ip >> 16);
		s2 = r[1] * a + r[6] * d;
		s4 = r[1] * b + r[6] * e;
		*_word(&dst, r5 + r3) = (ip & 0xFFFF) | (r7 << 16);
		*_word(&dst, r5) = both;
		r7 = both & 0xFF00FF00;
		r7 += r7 >> 7;
		s4 += ASR(r7, 19);
		r7 = ROR32(r7, 16);
		s2 += ASR(r7, 19);
		s2 += (uint32_t) _s8(&echo, r10) << 21;
		uint32_t fp = _s8(&echo, r10 + 2);
		s4 += fp << 21;
		*_word(&src, r[0]) = s2;
		*_word(&src, r[0] + 4) = s4;
		r[0] += 8;
		r[2] = *_word(&src, r[0]);
		r[4] = *_word(&src, r[0] + 4);
		r[5] = r5 + 4;
		r[7] = r7;
		r[10] = r10 + 4;
		r[11] = fp;
		r[12] = ip;
		left -= 2;
		r[9] = left;
		cpu->cycles += cost + c->branch;
		_flagsPositive(cpu);
	}
}

/* ---- Vueltas a medias ----
 * Entre evento y evento caben pocas vueltas enteras, asi que tambien hay una version
 * instruccion a instruccion que empieza y para en cualquier punto del bucle. */

#ifdef __GNUC__
/* Cada caso sigue en el siguiente a proposito: son instrucciones seguidas */
#pragma GCC diagnostic ignored "-Wimplicit-fallthrough"
#endif

struct Flags {
	uint32_t n, z, c, v;
};

#define STEP(K) \
	case K: \
	if (cy >= limit) { \
		at = K; \
		goto out; \
	} \
	cy += op;

/* Deja la instruccion al interprete */
#define GIVE_UP(K) \
	{ \
		cy -= op; \
		at = K; \
		*stop = true; \
		goto out; \
	}

#define SET_NZ(R) f.n = (R) >> 31; f.z = !(R);
#define ADDS(D, A, B) \
	{ \
		uint32_t x = (A), y = (B), t = x + y; \
		SET_NZ(t); \
		f.c = t < x; \
		f.v = ((x ^ t) & (y ^ t)) >> 31; \
		D = t; \
	}
#define SUBS(D, A, B) \
	{ \
		uint32_t x = (A), y = (B), t = x - y; \
		SET_NZ(t); \
		f.c = x >= y; \
		f.v = ((x ^ y) & (x ^ t)) >> 31; \
		D = t; \
	}
#define GT (!f.z && f.n == f.v)

#define ACCESS(K, ADDRESS, BYTES, WRITE) \
	if (!_zone(gba, ADDRESS, BYTES, WRITE, &m) || (WRITE && _hitsCode(&m, ADDRESS, BYTES, code, bytes))) \
		GIVE_UP(K)

#define LOADB(K, D, ADDRESS, AFTER) \
	{ \
		uint32_t a = (ADDRESS); \
		ACCESS(K, a, 1, false) \
		AFTER; \
		D = _s8(&m, a); \
		cy += 2 + ns + gba->memory.waitstatesNonseq16[m.region]; \
	}
#define LOADW(K, D, ADDRESS) \
	{ \
		uint32_t a = (ADDRESS); \
		if (a & 3) \
			GIVE_UP(K) \
		ACCESS(K, a, 4, true) \
		D = *_word(&m, a); \
		cy += 2 + ns + gba->memory.waitstatesNonseq32[m.region]; \
	}
#define STOREW(K, S, ADDRESS, AFTER) \
	{ \
		uint32_t a = (ADDRESS); \
		if (a & 3) \
			GIVE_UP(K) \
		ACCESS(K, a, 4, true) \
		*_word(&m, a) = S; \
		AFTER; \
		cy += 1 + ns + gba->memory.waitstatesNonseq32[m.region]; \
	}
#define STOREH(K, S, ADDRESS, AFTER) \
	{ \
		uint32_t a = (ADDRESS); \
		if (a & 1) \
			GIVE_UP(K) \
		ACCESS(K, a, 2, true) \
		*(uint16_t*) &m.base[a & m.mask] = S; \
		AFTER; \
		cy += 1 + ns + gba->memory.waitstatesNonseq16[m.region]; \
	}
#define LOADM(K, BASE, REGS, N) \
	{ \
		uint32_t a = (BASE); \
		if (a & 3) \
			GIVE_UP(K) \
		ACCESS(K, a, (N) * 4, true) \
		int i; \
		for (i = 0; i < (N); ++i) { \
			r[(REGS)[i]] = *_word(&m, a + i * 4); \
		} \
		cy += _ldm(gba, costs, m.region, N) - op; \
	}
#define STOREM(K, BASE, REGS, N) \
	{ \
		uint32_t a = (BASE); \
		if (a & 3) \
			GIVE_UP(K) \
		ACCESS(K, a, (N) * 4, true) \
		int i; \
		for (i = 0; i < (N); ++i) { \
			*_word(&m, a + i * 4) = r[(REGS)[i]]; \
		} \
		BASE = a + (N) * 4; \
		cy += _stm(gba, costs, m.region, N) - op; \
	}
#define MUL(D, M, S) \
	cy += _mulWait(S) + ns; \
	D = (M) * (S);
#define MLA(D, M, S, A) \
	cy += _mulWait(S) + 1 + ns; \
	D = (M) * (S) + (A);

/* Devuelve la siguiente instruccion; 0 = ha saltado a la cabeza */
#define PARTIAL_BEGIN \
	struct GBA* gba = (struct GBA*) cpu->master; \
	uint32_t* r = (uint32_t*) cpu->gprs; \
	struct Flags f = { cpu->cpsr.n, cpu->cpsr.z, cpu->cpsr.c, cpu->cpsr.v }; \
	struct Zone m; \
	int cy = cpu->cycles; \
	int limit = cpu->nextEvent; \
	int op = costs->op; \
	int ns = costs->ns; \
	(void) ns; \
	uint32_t bytes = words * 4; \
	switch (at) {

#define PARTIAL_END(K) \
	STEP(K) \
		if (GT) { \
			cy += costs->branch - op; \
			at = 0; \
			*jumped = true; \
		} else { \
			at = (K) + 1; \
			*stop = true; \
		} \
	} \
out: \
	cpu->cycles = cy; \
	cpu->cpsr.n = f.n; \
	cpu->cpsr.z = f.z; \
	cpu->cpsr.c = f.c; \
	cpu->cpsr.v = f.v; \
	return at;

#define SAMPLE(B, ACC, FIRST) \
	STEP(B) \
		if (FIRST || !f.z) { \
			MUL(r[9], r[7], r[12]) \
		} \
	STEP(B + 1) \
		if (kind == 0) { \
			r[9] = ASR(r[9], 22); \
		} else { \
			ADDS(r[9], r[6], ASR(r[9], 23)) \
		} \
	STEP(B + 2) \
		if (kind == 0) { \
			ADDS(r[9], r[9], r[6] << 1) \
		} else if (kind == 1) { \
			r[6] += r[12]; \
		} else { \
			r[7] += r[4]; \
		} \
	STEP(B + 3) \
		if (!f.z) { \
			MLA(ACC, r[11], r[9], ACC) \
		} \
	STEP(B + 4) \
		if (kind != 2) { \
			ADDS(r[7], r[7], r[4]) \
		} else if (samples == 4) { \
			r[12] = r[7] >> 23; \
		} else { \
			r[3] += r[7] >> 23; \
		} \
	STEP(B + 5) \
		if (kind == 0) { \
			if (!f.n) { \
				r[6] += r[12]; \
			} \
		} else if (kind == 1) { \
			if (!f.n) { \
				LOADB(B + 5, r[6], r[3] + 1, r[3] = a) \
			} \
		} else if (samples == 4) { \
			LOADB(B + 5, r[6], r[3] + r[12], r[3] = a) \
		} else { \
			LOADB(B + 5, r[6], r[3], ) \
		} \
	STEP(B + 6) \
		if (kind || !f.n) { \
			LOADB(B + 6, r[12], r[3] + 1, r[3] = a) \
		} \
	STEP(B + 7) \
		if (kind || !f.n) { \
			SUBS(r[12], r[12], r[6]) \
		} \
	STEP(B + 8) \
		r[7] &= 0x007FFFFF;

static const uint8_t accs[] = { 0, 1, 10, 14 };
static const uint8_t accs8[] = { 0, 1, 2, 3, 9, 10, 12, 14 };

#define PARTIAL_ARGS struct ARMCore* cpu, const struct Costs* costs, uint32_t code, int words, int at, bool* jumped, bool* stop

INLINE int _mix4Partial(PARTIAL_ARGS, int kind) {
	enum { samples = 4 };
	PARTIAL_BEGIN
	STEP(0) LOADM(0, r[5], accs, 4)
	SAMPLE(1, r[0], 1)
	SAMPLE(10, r[1], 0)
	SAMPLE(19, r[10], 0)
	SAMPLE(28, r[14], 0)
	STEP(37) STOREM(37, r[5], accs, 4)
	STEP(38) SUBS(r[8], r[8], 4)
	PARTIAL_END(39)
}

INLINE int _mix8Partial(PARTIAL_ARGS, int kind) {
	enum { samples = 8 };
	PARTIAL_BEGIN
	STEP(0) LOADM(0, r[5], accs, 4)
	SAMPLE(1, r[0], 1)
	SAMPLE(10, r[1], 0)
	SAMPLE(19, r[10], 0)
	SAMPLE(28, r[14], 0)
	STEP(37) STOREM(37, r[5], accs, 4)
	STEP(38) LOADM(38, r[5], accs, 4)
	SAMPLE(39, r[0], 0)
	SAMPLE(48, r[1], 0)
	SAMPLE(57, r[10], 0)
	SAMPLE(66, r[14], 0)
	STEP(75) STOREM(75, r[5], accs, 4)
	STEP(76) SUBS(r[8], r[8], 8)
	PARTIAL_END(77)
}

#define SQUARE(B, D) \
	STEP(B) \
		{ \
			uint32_t t; \
			SUBS(t, r[7], r[6]) \
			(void) t; \
		} \
	STEP(B + 1) \
		if (!f.c) { \
			D += r[11] << 6; \
		} \
	STEP(B + 2) \
		if (f.c) { \
			D -= r[11] << 6; \
		} \
	STEP(B + 3) \
		ADDS(r[7], r[7], r[4] << 3)

static int _square4Partial(PARTIAL_ARGS) {
	PARTIAL_BEGIN
	STEP(0) LOADM(0, r[5], accs, 4)
	SQUARE(1, r[0])
	SQUARE(5, r[1])
	SQUARE(9, r[10])
	SQUARE(13, r[14])
	STEP(17) STOREM(17, r[5], accs, 4)
	STEP(18) SUBS(r[8], r[8], 4)
	PARTIAL_END(19)
}

static int _square8Partial(PARTIAL_ARGS) {
	PARTIAL_BEGIN
	STEP(0) LOADM(0, r[5], accs8, 8)
	SQUARE(1, r[0])
	SQUARE(5, r[1])
	SQUARE(9, r[2])
	SQUARE(13, r[3])
	SQUARE(17, r[9])
	SQUARE(21, r[10])
	SQUARE(25, r[12])
	SQUARE(29, r[14])
	STEP(33) STOREM(33, r[5], accs8, 8)
	STEP(34) SUBS(r[8], r[8], 8)
	PARTIAL_END(35)
}

#define CLIP_TEST(K, D, S) \
	STEP(K) \
		if (f.z) { \
			D = (S) ^ ((S) << 1); \
		} \
	STEP(K + 1) \
		if (f.z) { \
			D &= r[14]; \
			SET_NZ(D) \
		}

#define ASRS(D, S, N) \
	{ \
		uint32_t t = (S); \
		f.c = t >> ((N) - 1) & 1; \
		D = ASR(t, N); \
		SET_NZ(D) \
	}

#define ECHO(B, S) \
	STEP(B) ASRS(r[6], S, mix) \
	STEP(B + 1) ADDS(r[6], r[6], ASR(r[11], old)) \
	STEP(B + 2) \
		if (f.n) { \
			r[6] += bias; \
		} \
	STEP(B + 3) S = ROR32(S, 16); \
	STEP(B + 4) ASRS(r[7], S, mix) \
	STEP(B + 5) ADDS(r[7], r[7], ASR(r[12], old)) \
	STEP(B + 6) \
		if (f.n) { \
			r[7] += bias; \
		} \
	STEP(B + 7) ADDS(S, r[7], r[6] << 16)

#define TURN(B, N) \
	STEP(B) r[11] = ROR32(r[11], N); \
	STEP(B + 1) r[12] = ROR32(r[12], N);

INLINE int _output1Partial(PARTIAL_ARGS, int longer) {
	int mix = longer ? 19 : 18;
	int old = longer ? 18 : 19;
	uint32_t bias = longer ? 72 : 40;
	static const uint8_t regs[] = { 1, 2, 3, 4 };
	PARTIAL_BEGIN
	STEP(0) LOADM(0, r[0], regs, 4)
	STEP(1) r[6] = r[1] ^ (r[1] << 1);
	STEP(2) r[6] &= r[14]; SET_NZ(r[6])
	CLIP_TEST(3, r[6], r[2])
	CLIP_TEST(5, r[6], r[3])
	CLIP_TEST(7, r[6], r[4])
	STEP(9)
		if (!f.z)
			GIVE_UP(9)
	STEP(10) r[6] = r[8] & ROR32(r[1], 15);
	STEP(11) r[7] = r[8] & ROR32(r[2], 15);
	STEP(12) r[6] = r[7] | (r[6] >> 8);
	STEP(13) r[11] = r[8] & ROR32(r[3], 15);
	STEP(14) r[7] = r[8] & ROR32(r[4], 15);
	STEP(15) r[7] |= r[11] >> 8;
	STEP(16) r[11] = r[6] & ~ASR(r[10], 15);
	STEP(17) r[11] |= r[7] << 16;
	STEP(18) r[7] &= ASR(r[10], 15);
	STEP(19) r[7] |= r[6] >> 16;
	STEP(20) LOADW(20, r[12], r[5] + 1584)
	STEP(21) STOREW(21, r[11], r[5] + 1584, )
	STEP(22) LOADW(22, r[11], r[5])
	STEP(23) STOREW(23, r[7], r[5], r[5] = a + 4)
	ECHO(24, r[4])
	TURN(32, 16)
	ECHO(34, r[2])
	TURN(42, 8)
	ECHO(44, r[3])
	TURN(52, 16)
	ECHO(54, r[1])
	STEP(62) STOREM(62, r[0], regs, 4)
	STEP(63) SUBS(r[9], r[9], 4)
	PARTIAL_END(64)
}

static int _output2Partial(PARTIAL_ARGS) {
	static const uint8_t regs[] = { 2, 4 };
	PARTIAL_BEGIN
	STEP(0) r[12] = r[2] ^ (r[2] << 1);
	STEP(1) r[12] &= r[14]; SET_NZ(r[12])
	CLIP_TEST(2, r[12], r[4])
	STEP(4)
		if (!f.z)
			GIVE_UP(4)
	STEP(5) r[12] = r[2] & r[14];
	STEP(6) r[12] = r[2] + (r[12] >> 9);
	STEP(7) r[2] = r[12] - (r[14] >> 9);
	STEP(8) r[12] = r[8] & ROR32(r[12], 15);
	STEP(9) r[7] = r[8] & ROR32(r[2], 15);
	STEP(10) r[12] = r[7] | (r[12] >> 8);
	STEP(11) r[11] = r[4] & r[14];
	STEP(12) r[11] = r[4] + (r[11] >> 9);
	STEP(13) r[4] = r[11] - (r[14] >> 9);
	STEP(14) r[11] = r[8] & ROR32(r[11], 15);
	STEP(15) r[7] = r[8] & ROR32(r[4], 15);
	STEP(16) r[7] |= r[11] >> 8;
	STEP(17) LOADB(17, r[2], r[5], )
	STEP(18) MUL(r[2], r[1], r[2])
	STEP(19) LOADB(19, r[4], r[5] + 2, )
	STEP(20) MUL(r[4], r[1], r[4])
	STEP(21) LOADB(21, r[11], r[5] + r[3], r[5] = a)
	STEP(22) MLA(r[2], r[6], r[11], r[2])
	STEP(23) LOADB(23, r[11], r[5] + 2, r[5] = a)
	STEP(24) MLA(r[4], r[6], r[11], r[4])
	STEP(25) STOREH(25, r[7], r[5], r[5] = a - 2)
	STEP(26) STOREH(26, r[12], r[5], r[5] = a - r[3])
	STEP(27) r[7] &= ~0xFFu;
	STEP(28) r[7] &= ~0xFF00u;
	STEP(29) r[7] |= r[12] >> 16;
	STEP(30) STOREW(30, r[7], r[5], r[5] = a + 4)
	STEP(31) r[7] &= r[8];
	STEP(32) r[7] += r[7] >> 7;
	STEP(33) r[4] += ASR(r[7], 19);
	STEP(34) r[7] = ROR32(r[7], 16); f.c = r[7] >> 31; SET_NZ(r[7])
	STEP(35) r[2] += ASR(r[7], 19);
	STEP(36) LOADB(36, r[11], r[10], r[10] = a + 2)
	STEP(37) r[2] += r[11] << 21;
	STEP(38) LOADB(38, r[11], r[10], r[10] = a + 2)
	STEP(39) r[4] += r[11] << 21;
	STEP(40) STOREM(40, r[0], regs, 2)
	STEP(41) SUBS(r[9], r[9], 2)
	STEP(42)
		if (GT) {
			LOADM(42, r[0], regs, 2)
		}
	PARTIAL_END(43)
}

static int _output2RoundPartial(PARTIAL_ARGS) {
	uint32_t* r = (uint32_t*) cpu->gprs;
	bool again = false;
	for (; at < 2; ++at) {
		if (cpu->cycles >= cpu->nextEvent) {
			return at;
		}
		cpu->cycles += costs->op;
		r[at ? 4 : 2] += r[14] >> 9;
	}
	at = _output2Partial(cpu, costs, code, words, at - 2, &again, stop);
	if (again) {
		*jumped = true;
		return at;
	}
	return at + 2;
}

/* GS1: una voz, muestra a muestra. Se usa cuando la onda da la vuelta enseguida */
static int _shortPartial(PARTIAL_ARGS) {
	struct GBA* gba = (struct GBA*) cpu->master;
	uint32_t* r = (uint32_t*) cpu->gprs;
	struct Flags f = { cpu->cpsr.n, cpu->cpsr.z, cpu->cpsr.c, cpu->cpsr.v };
	struct Zone m;
	int cy = cpu->cycles;
	int limit = cpu->nextEvent;
	int op = costs->op;
	int ns = costs->ns;
	uint32_t bytes = words * 4;
	uint32_t start = cpu->irqh.loopStart;
	(void) jumped;
again:
	switch (at) {
	STEP(0) MUL(r[9], r[7], r[12])
	STEP(1) r[9] = ASR(r[9], 22);
	STEP(2) ADDS(r[9], r[9], r[6] << 1)
	STEP(3)
		if (!f.z) {
			LOADW(3, r[0], r[5] - (r[8] << 2))
		}
	STEP(4)
		if (!f.z) {
			MLA(r[0], r[11], r[9], r[0])
		}
	STEP(5)
		if (!f.z) {
			STOREW(5, r[0], r[5] - (r[8] << 2), )
		}
	STEP(6) r[7] += r[4];
	STEP(7)
		f.c = r[7] >> 22 & 1;
		r[9] = r[7] >> 23;
		SET_NZ(r[9])
	STEP(8)
		if (f.z) {
			cy += costs->branch - op;
			at = 17;
			gba->lastJump = start + 17 * WORD_SIZE_ARM;
			gba->memory.lastPrefetchedPc = 0;
			goto again;
		}
	STEP(9) SUBS(r[2], r[2], r[7] >> 23)
	STEP(10)
		if (!GT)
			GIVE_UP(10)
	STEP(11) SUBS(r[9], r[9], 1)
	STEP(12)
		if (f.z) {
			r[6] += r[12];
		}
	STEP(13)
		if (!f.z) {
			LOADB(13, r[6], r[3] + r[9], r[3] = a)
		}
	STEP(14) LOADB(14, r[12], r[3] + 1, r[3] = a)
	STEP(15) r[12] -= r[6];
	STEP(16) r[7] &= ~0x3F800000u;
	STEP(17) SUBS(r[8], r[8], 1)
	STEP(18)
		if (GT) {
			cy += costs->branch - op;
			at = 0;
			gba->lastJump = start;
			gba->memory.lastPrefetchedPc = 0;
			goto again;
		}
		at = words;
		*stop = true;
	}
out:
	cpu->cycles = cy;
	cpu->cpsr.n = f.n;
	cpu->cpsr.z = f.z;
	cpu->cpsr.c = f.c;
	cpu->cpsr.v = f.v;
	return at;
}

/* Raiz cuadrada entera: la usan los dos juegos para distancias y mapas */
static int _rootPartial(PARTIAL_ARGS) {
	(void) code;
	uint32_t* r = (uint32_t*) cpu->gprs;
	struct Flags f = { cpu->cpsr.n, cpu->cpsr.z, cpu->cpsr.c, cpu->cpsr.v };
	int cy = cpu->cycles;
	int limit = cpu->nextEvent;
	int op = costs->op;
	int ns = costs->ns;
again:
	switch (at) {
#define TRY(B, BIT) \
	STEP(B) r[0] += BIT; \
	STEP(B + 1) MUL(r[3], r[0], r[0]) \
	STEP(B + 2) \
		{ \
			uint32_t t; \
			SUBS(t, r[3], r[1]) \
			(void) t; \
		} \
	STEP(B + 3) \
		if (f.c && !f.z) { \
			r[0] -= BIT; \
		}
	TRY(0, r[2])
	TRY(4, (r[2] >> 1))
	STEP(8)
		f.c = r[2] >> 1 & 1;
		r[2] >>= 2;
		SET_NZ(r[2])
	STEP(9)
		if (!f.z) {
			cy += costs->branch - op;
			at = 0;
			*jumped = true;
			goto again;
		}
		at = words;
		*stop = true;
	}
out:
	cpu->cycles = cy;
	cpu->cpsr.n = f.n;
	cpu->cpsr.z = f.z;
	cpu->cpsr.c = f.c;
	cpu->cpsr.v = f.v;
	return at;
}

#define WHOLE_OR_PARTIAL(WHOLE, PARTIAL) \
	for (;;) { \
		if (!at) { \
			WHOLE; \
		} \
		if (cpu->cycles >= cpu->nextEvent) { \
			break; \
		} \
		at = PARTIAL; \
		if (at || stop) { \
			break; \
		} \
	}

/* words: instrucciones del bucle al que se acaba de saltar, o 0 para retomar el
 * ultimo a mitad */
void GBAGoldenSunLoop(struct ARMCore* cpu, int words) {
	uint32_t start;
	int at = 0;
	if (words) {
		if (words != 78 && words != 40 && words != 44 && words != 65 && words != 20 && words != 36 && words != 10 && words != 46 && words != 19) {
			return;
		}
		start = cpu->gprs[ARM_PC] - WORD_SIZE_ARM;
	} else {
		start = cpu->irqh.loopStart;
		words = cpu->irqh.loopBytes / WORD_SIZE_ARM;
		at = (cpu->gprs[ARM_PC] - WORD_SIZE_ARM - start) / WORD_SIZE_ARM;
	}
	struct GBA* gba = (struct GBA*) cpu->master;
	uint32_t code = start & (GBA_SIZE_IWRAM - 1);
	if (gba->memory.activeRegion != GBA_REGION_IWRAM || cpu->executionMode != MODE_ARM || cpu->cycles >= cpu->nextEvent || code + words * 4 + 8 > GBA_SIZE_IWRAM) {
		return;
	}
	const uint32_t* p = &gba->memory.iwram[code >> 2];
	if (cpu->prefetch[0] != p[at] || cpu->prefetch[1] != p[at + 1]) {
		return;
	}
	uint32_t hash = 0;
	int i;
	for (i = 0; i < words; ++i) {
		hash = (ROL(hash, 5) ^ p[i]) * 0x9E3779B1;
	}
	struct Costs c;
	c.op = 1 + cpu->memory.activeSeqCycles32;
	c.ns = cpu->memory.activeNonseqCycles32 - cpu->memory.activeSeqCycles32;
	c.branch = c.op + 2 + cpu->memory.activeNonseqCycles32 + cpu->memory.activeSeqCycles32;
	bool jumped = false;
	bool stop = false;
#define ARGS cpu, &c, code, words, at, &jumped, &stop
	switch (hash) {
	case 0x24BA3744:
		WHOLE_OR_PARTIAL(_mix(cpu, &c, code, 4, 0), _mix4Partial(ARGS, 0))
		break;
	case 0xCE469768:
		WHOLE_OR_PARTIAL(_mix(cpu, &c, code, 4, 1), _mix4Partial(ARGS, 1))
		break;
	case 0x2B3FBB45:
		WHOLE_OR_PARTIAL(_mix(cpu, &c, code, 4, 2), _mix4Partial(ARGS, 2))
		break;
	case 0xE26D6435:
		WHOLE_OR_PARTIAL(_mix(cpu, &c, code, 8, 0), _mix8Partial(ARGS, 0))
		break;
	case 0xFCED39DF:
		WHOLE_OR_PARTIAL(_mix(cpu, &c, code, 8, 1), _mix8Partial(ARGS, 1))
		break;
	case 0x359E820A:
		WHOLE_OR_PARTIAL(_mix(cpu, &c, code, 8, 2), _mix8Partial(ARGS, 2))
		break;
	case 0x4BE7A4CC:
		WHOLE_OR_PARTIAL(_output1(cpu, &c, code, 0), _output1Partial(ARGS, 0))
		break;
	case 0x093C23BC:
		WHOLE_OR_PARTIAL(_output1(cpu, &c, code, 1), _output1Partial(ARGS, 1))
		break;
	case 0xAEE86FE6:
		WHOLE_OR_PARTIAL(_output2(cpu, &c, code, 0), _output2Partial(ARGS))
		break;
	case 0x31AF9974:
		WHOLE_OR_PARTIAL(_output2(cpu, &c, code, 1), _output2RoundPartial(ARGS))
		break;
	case 0x3745A644:
		cpu->irqh.loopStart = start;
		WHOLE_OR_PARTIAL(, _shortPartial(ARGS))
		break;
	case 0x508524AC:
		WHOLE_OR_PARTIAL(_square(cpu, &c, code, 4), _square4Partial(ARGS))
		break;
	case 0xCCA314F0:
		WHOLE_OR_PARTIAL(_square(cpu, &c, code, 8), _square8Partial(ARGS))
		break;
	case 0x71EBDCD0:
		WHOLE_OR_PARTIAL(, _rootPartial(ARGS))
		break;
	default:
		cpu->irqh.loopBytes = 0;
		return;
	}
	cpu->irqh.loopStart = start;
	cpu->irqh.loopBytes = words * WORD_SIZE_ARM;
	cpu->gprs[ARM_PC] = start + (at + 1) * WORD_SIZE_ARM;
	cpu->prefetch[0] = p[at];
	cpu->prefetch[1] = p[at + 1];
	if (jumped) {
		/* Lo que deja anotado un salto */
		gba->lastJump = start;
		gba->memory.lastPrefetchedPc = 0;
	}
}
