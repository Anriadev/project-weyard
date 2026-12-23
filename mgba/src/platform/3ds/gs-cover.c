/* Portada animada de la pantalla inicial (proyecto GoldenSun3DS).
 * Los dibujos son propios: los pinta tools/portada/pinta.py y los guarda empaqueta.py.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "gs-cover.h"

#include "ctr-gpu.h"
#include "gs-ui.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

asm(".section .rodata\n.balign 4\n.global gsCoverData\n.global gsCoverEnd\ngsCoverData:\n.incbin \"" GS_COVER_FILE "\"\ngsCoverEnd:\n.previous\n");
extern const u8 gsCoverData[];
extern const u8 gsCoverEnd[];

#define MARGIN 12 /* lo que sobra de cada capa a los lados */
#define LAYER_W (400 + MARGIN * 2)
#define LAYER_H 240
#define SUN_X 200
#define SUN_Y 128
#define RAYS 256
#define RAYS_SIZE 430
#define GLOW 32
#define SPARKS 46
#define FADE_MS 700
#define SHINE_EVERY 6500
#define SHINE_MS 1300

enum Layer { SKY, CLOUDS, NEAR, HEROES, LOGO, BEAMS, LAYERS };

static const struct {
	u16 w, h;
	u16 texW;
	GPU_TEXCOLOR format;
	u8 bytes;
	float depth; /* separacion entre los ojos; positivo, hacia dentro */
	float sway; /* cuanto se mece */
} layers[LAYERS] = {
	[SKY] = { LAYER_W, LAYER_H, 512, GPU_RGB8, 3, 5.f, .8f },
	[CLOUDS] = { LAYER_W, LAYER_H, 512, GPU_RGBA8, 4, 3.4f, 1.8f },
	[NEAR] = { LAYER_W, LAYER_H, 512, GPU_RGBA8, 4, 1.8f, 3.4f },
	[HEROES] = { LAYER_W, LAYER_H, 512, GPU_RGBA8, 4, 0.f, 0.f },
	[LOGO] = { LAYER_W, LAYER_H, 512, GPU_RGBA8, 4, -2.f, 0.f },
	[BEAMS] = { RAYS, RAYS, 256, GPU_A8, 1, 0.f, 0.f },
};

/* El fuego de cada faro */
static const struct {
	enum Layer layer;
	s16 x, y;
	u8 size;
	u32 color; /* BGR */
} fires[4] = {
	{ NEAR, 38, 57, 62, 0x40C8FF },
	{ CLOUDS, 298, 82, 40, 0xFFA050 },
	{ CLOUDS, 102, 82, 40, 0x3850FF },
	{ NEAR, 362, 57, 62, 0xFF60C0 },
};

static C3D_Tex textures[LAYERS];
static C3D_Tex glow;
static C3D_RenderTarget* right;
static bool loaded = false;
static bool stereo = false;
static u64 started = 0;

static bool _unpack(enum Layer i, const u8* data, u32 length) {
	uLongf size = layers[i].w * layers[i].h * layers[i].bytes;
	u8* pixels = malloc(size);
	if (!pixels) {
		return false;
	}
	if (!C3D_TexInit(&textures[i], layers[i].texW, 256, layers[i].format)) {
		textures[i].data = NULL;
		free(pixels);
		return false;
	}
	uLongf got = size;
	bool ok = uncompress(pixels, &got, data, length) == Z_OK && got == size;
	if (ok) {
		/* De ocho en ocho lineas, que es como estan los cuadros */
		u32 from = layers[i].w * 8 * layers[i].bytes;
		u32 to = layers[i].texW * 8 * layers[i].bytes;
		int first = (256 - layers[i].h) / 8;
		int row;
		memset(textures[i].data, 0, textures[i].size);
		for (row = 0; row < layers[i].h / 8; ++row) {
			memcpy((u8*) textures[i].data + (first + row) * to, pixels + row * from, from);
		}
		C3D_TexFlush(&textures[i]);
		C3D_TexSetFilter(&textures[i], GPU_LINEAR, GPU_LINEAR);
	}
	free(pixels);
	return ok;
}

static bool _makeGlow(void) {
	int x, y;
	if (!C3D_TexInit(&glow, GLOW, GLOW, GPU_LA8)) {
		glow.data = NULL;
		return false;
	}
	for (y = 0; y < GLOW; ++y) {
		for (x = 0; x < GLOW; ++x) {
			float dx = (x + .5f) / GLOW * 2 - 1;
			float dy = (y + .5f) / GLOW * 2 - 1;
			float d = 1 - sqrtf(dx * dx + dy * dy);
			/* Alfa en el byte bajo */
			gsUiTexel(&glow, x, y, 0xFF00 | (d > 0 ? (u8) (d * d * 255) : 0));
		}
	}
	C3D_TexFlush(&glow);
	C3D_TexSetFilter(&glow, GPU_LINEAR, GPU_LINEAR);
	return true;
}

bool gsCoverLoad(void) {
	const u8* p = gsCoverData;
	int i;
	if (loaded) {
		return true;
	}
	loaded = _makeGlow();
	for (i = 0; loaded && i < LAYERS; ++i) {
		u32 length;
		memcpy(&length, p, 4);
		p += 4;
		loaded = p + length <= gsCoverEnd && _unpack(i, p, length);
		p += length;
	}
	if (!loaded) {
		gsCoverFree();
		return false;
	}
	/* Sin ella solo falta el efecto 3D */
	right = C3D_RenderTargetCreate(240, 400, GPU_RB_RGB8, 0);
	if (!started) {
		started = osGetTime();
	}
	return true;
}

void gsCoverFree(void) {
	int i;
	/* Al cerrar desde HOME, citro3d ya no cuenta refrescos: esperar uno seria para siempre.
	 * Tampoco hace falta, porque al suspender ya espero a que acabara la GPU */
	if (!aptShouldClose()) {
		C3D_FrameSync();
	}
	if (stereo) {
		gfxSet3D(false);
		stereo = false;
	}
	if (right) {
		C3D_RenderTargetDelete(right);
		right = NULL;
	}
	for (i = 0; i < LAYERS; ++i) {
		if (textures[i].data) {
			C3D_TexDelete(&textures[i]);
			textures[i].data = NULL;
		}
	}
	if (glow.data) {
		C3D_TexDelete(&glow);
		glow.data = NULL;
	}
	loaded = false;
}

void gsCoverPrepare(void) {
	bool want = loaded && right && osGet3DSliderState() > .02f;
	if (want != stereo) {
		stereo = want;
		gfxSet3D(stereo);
	}
}

static void _add(bool on) {
	ctrFlushBatch();
	C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_SRC_ALPHA, on ? GPU_ONE : GPU_ONE_MINUS_SRC_ALPHA, GPU_SRC_ALPHA, on ? GPU_ONE : GPU_ONE_MINUS_SRC_ALPHA);
}

static u32 _alpha(u32 color, float alpha) {
	return (color & 0xFFFFFF) | (u32) (alpha < 0 ? 0 : alpha > 1 ? 255 : alpha * 255) << 24;
}

static void _glow(float x, float y, int size, u32 color) {
	ctrActivateTexture(&glow);
	ctrAddRectEx(color, x - size / 2.f + .5f, y - size / 2.f + .5f, size, size, 0, 0, GLOW, GLOW, 0);
}

/* Lo que se dibuje a partir de aqui va a la distancia de esa capa */
static void _place(enum Layer i, float t, float eye) {
	ctrFlushBatch();
	ctrSetShift(400, 240, sinf(t * .31f) * layers[i].sway + eye * layers[i].depth, 0);
}

static void _layer(enum Layer i, float t, float eye) {
	_place(i, t, eye);
	ctrActivateTexture(&textures[i]);
	ctrAddRectEx(0xFFFFFFFF, -MARGIN, 0, LAYER_W, LAYER_H, 0, 0, LAYER_W, LAYER_H, 0);
}

static void _rays(float angle, u32 color) {
	/* El giro es alrededor de la esquina de la pantalla: se busca el sitio que acaba en el sol */
	float c = cosf(angle), s = sinf(angle);
	ctrActivateTexture(&textures[BEAMS]);
	ctrAddRectEx(color, floorf(c * SUN_X - s * SUN_Y - RAYS_SIZE / 2.f + .5f), floorf(s * SUN_X + c * SUN_Y - RAYS_SIZE / 2.f + .5f), RAYS_SIZE, RAYS_SIZE, 0, 0, RAYS, RAYS, angle);
}

static void _fires(enum Layer layer, float t) {
	int i;
	for (i = 0; i < 4; ++i) {
		if (fires[i].layer == layer) {
			float beat = .5f + .5f * sinf(t * 1.7f + i * 1.9f);
			int size = fires[i].size;
			_glow(fires[i].x, fires[i].y, size, _alpha(fires[i].color, .35f + .45f * beat));
			_glow(fires[i].x, fires[i].y, size / 3, _alpha(0xFFFFFF, .35f + .5f * beat));
		}
	}
}

/* Motas de luz que suben, como al usar la Psinergia */
static void _sparks(float t, bool front) {
	static const u32 colors[4] = { 0x90E0FF, 0x70C8FF, 0xB0F0FF, 0x90A8FF };
	int i;
	for (i = 0; i < SPARKS; ++i) {
		if ((i % 4 == 0) != front) {
			continue;
		}
		unsigned r = i * 2654435761u;
		float life = 5.f + (r >> 8 & 0xFF) / 50.f;
		float at = t / life + (r >> 16 & 0xFF) / 256.f;
		int turn = at;
		at -= turn;
		r = (r ^ turn * 40503u) * 2654435761u;
		float x = (r >> 12) % 400 + sinf(at * 7 + i) * 9;
		float y = 232 - at * (110 + (r >> 4 & 0x3F));
		float shine = sinf(at * 3.1416f) * (.65f + .35f * sinf(t * 6 + i * 2.3f));
		_glow(x, y, front ? 9 : 4 + (i & 3), _alpha(colors[i & 3], shine));
	}
}

/* Un destello blanco que recorre las letras, en una franja inclinada */
static void _shine(float ms) {
	static const struct { s8 x; u8 w; u8 alpha; } bands[3] = { { -14, 8, 60 }, { -6, 12, 165 }, { 6, 8, 60 } };
	int y, i;
	float middle = ms / SHINE_MS * (LAYER_W + 40) - 20;
	ctrActivateTexture(&textures[LOGO]);
	ctrFlushBatch();
	/* Del dibujo, solo la forma. La siguiente textura que se active lo deja como estaba. */
	C3D_TexEnv* env = C3D_GetTexEnv(0);
	C3D_TexEnvInit(env);
	C3D_TexEnvSrc(env, C3D_RGB, GPU_PRIMARY_COLOR, 0, 0);
	C3D_TexEnvFunc(env, C3D_RGB, GPU_REPLACE);
	C3D_TexEnvSrc(env, C3D_Alpha, GPU_TEXTURE0, GPU_PRIMARY_COLOR, 0);
	C3D_TexEnvFunc(env, C3D_Alpha, GPU_MODULATE);
	for (y = 12; y < 86; y += 2) {
		for (i = 0; i < 3; ++i) {
			int x = (int) middle + (48 - y) / 2 + bands[i].x;
			if (x >= 0 && x + bands[i].w <= LAYER_W) {
				ctrAddRectEx(0xFFFFFF | bands[i].alpha << 24, x - MARGIN, y, bands[i].w, 2, x, y, bands[i].w, 2, 0);
			}
		}
	}
}

static void _draw(float eye) {
	u32 ms = osGetTime() - started;
	float t = ms / 1000.f;
	_layer(SKY, t, eye);
	_add(true);
	_rays(t * .035f, _alpha(0x80D0FF, .42f + .08f * sinf(t * .9f)));
	_rays(-t * .022f - 2, _alpha(0x60A8FF, .34f));
	_glow(SUN_X, SUN_Y, 210, _alpha(0x50A0FF, .20f + .08f * sinf(t * .8f)));
	_add(false);
	_layer(CLOUDS, t, eye);
	_add(true);
	_fires(CLOUDS, t);
	_add(false);
	_layer(NEAR, t, eye);
	_add(true);
	_fires(NEAR, t);
	_sparks(t, false);
	_add(false);
	_layer(HEROES, t, eye);
	_layer(LOGO, t, eye);
	_add(true);
	if (ms % SHINE_EVERY < SHINE_MS) {
		_shine(ms % SHINE_EVERY);
	}
	_sparks(t, true);
	_add(false);
	_place(HEROES, t, eye);
	if (ms < FADE_MS) {
		/* Solo al arrancar */
		gsRect(0, 0, 400, 240, _alpha(0, 1 - (float) ms / FADE_MS));
	}
	ctrFlushBatch();
}

void gsCoverDraw(void) {
	if (!loaded) {
		return;
	}
	float slider = stereo ? osGet3DSliderState() : 0;
	ctrSetViewportSize(400, 240, true);
	_draw(-slider);
	if (stereo) {
		C3D_FrameDrawOn(right);
		C3D_RenderTargetSetOutput(right, GFX_TOP, GFX_RIGHT, GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGB8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8));
		ctrSetViewportSize(400, 240, true);
		_draw(slider);
	}
}
