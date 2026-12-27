/* Copyright (c) 2013-2015 Jeffrey Pfau
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include <mgba/core/core.h>
#include <mgba/core/serialize.h>
#ifdef M_CORE_GBA
#include <mgba/gba/interface.h>
#include <mgba/internal/gba/gba.h>
#include <mgba/internal/gba/input.h>
#include <mgba/internal/gba/renderers/proxy.h>
#include <mgba/feature/video-logger.h>
#endif
#ifdef M_CORE_GB
#include <mgba/internal/gb/gb.h>
#endif
#include "feature/gui/gui-runner.h"
#include <mgba-util/gui.h>
#include <mgba-util/gui/file-select.h>
#include <mgba-util/gui/font.h>
#include <mgba-util/gui/menu.h>
#include <mgba-util/math.h>
#include <mgba-util/memory.h>

#include <mgba-util/platform/3ds/3ds-vfs.h>
#include <mgba-util/threading.h>
#include "ctr-gpu.h"
#include "gs-chests.h"
#include "gs-djinn.h"
#include "gs-heal.h"
#include "gs-items.h"
#include "gs-backups.h"
#include "gs-menu.h"
#include "gs-panel.h"
#include "gs-shortcuts.h"
#include "gs-selector.h"
#include "gs-tower.h"
#include "gs-ui.h"

#include <3ds.h>
#include <3ds/gpu/gx.h>

mLOG_DECLARE_CATEGORY(GUI_3DS);
mLOG_DEFINE_CATEGORY(GUI_3DS, "3DS", "gui.3ds");

static enum ScreenMode {
	SM_PA_BOTTOM,
	SM_AF_BOTTOM,
	SM_SF_BOTTOM,
	SM_PA_TOP,
	SM_AF_TOP,
	SM_SF_TOP,
	SM_MAX
} screenMode = SM_AF_TOP;

static enum FilterMode {
	FM_NEAREST,
	FM_LINEAR_1x,
	FM_LINEAR_2x,
	FM_LINEAR_3x,
	FM_MAX
} filterMode = FM_LINEAR_3x;

static enum DarkenMode {
	DM_NATIVE,
	DM_MULT,
	DM_MULT_SCALE,
	DM_MULT_SCALE_BIAS,
	DM_MAX
} darkenMode = DM_NATIVE;

#define _3DS_INPUT 0x3344534B

#define AUDIO_SAMPLES 1024
#define DSP_BUFFERS 16
#define FRAMES_BEHIND 4 // cuantos fotogramas de retraso se recuperan

static struct m3DSRotationSource {
	struct mRotationSource d;
	accelVector accel;
	angularRate gyro;
} rotation;

static struct m3DSImageSource {
	struct mImageSource d;
	Handle handles[2];
	u32 bufferSize;
	u32 transferSize;
	void* buffer;
	unsigned cam;
} camera;

static enum {
	NO_SOUND,
	DSP_SUPPORTED
} hasSound;

// TODO: Move into context
static mColor* outputBuffer = NULL;

// GS3DS: el hilo de dibujo va por su cuenta y deja aqui cada fotograma terminado;
// asi la pantalla nunca ensena uno a medias
#define READY_BUFFERS 3
#define FRAME_TICKS (SYSCLOCK_ARM11 / 60)
static mColor* readyBuffer[READY_BUFFERS];
static LightLock readyLock;
static LightEvent readyEvent;
static int readyNow = -1; // el ultimo completo
static int readyShown = -1; // el que esta leyendo la GPU
static bool readyFresh = false; // aun no se ha ensenado
static u64 gameTicks = 0; // cuando empezo a emularse este fotograma
static u64 drawTicks = 0;
static s64 lateTicks = 0; // lo que se arrastra de retraso
static mColor* screenshotBuffer = NULL;
static struct mAVStream stream;
static int16_t* audioLeft = NULL;
static double fpsRatio;
static C3D_Tex outputTexture[2];
static int activeOutputTexture = 0;
static ndspWaveBuf dspBuffer[DSP_BUFFERS];
static int bufferId = 0;
static unsigned audioRate = 32768; // la del juego
static double audioBend = 1;
static bool audioFilling = true; // juntando la reserva, en silencio
static bool frameLimiter = true;
static u32 frameCounter;

static C3D_RenderTarget* topScreen;
static C3D_RenderTarget* bottomScreen;
static bool frameStarted = false;

// GS3DS: la pantalla inferior conserva el panel hasta que algo cambie
static bool panelKept = false; // lo que hay pintado es el panel, entero y al dia
static bool panelThisFrame = false;
static int panelVertices = 0;

static C3D_RenderTarget* upscaleBuffer;
static C3D_Tex upscaleBufferTex;
static bool interframeBlending = false;
static bool sgbCrop = false;

static bool core2;

static bool _initGpu(void) {
	if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)) {
		return false;
	}

	if (gfxIsWide()) {
		topScreen = C3D_RenderTargetCreate(240, 800, GPU_RB_RGB8, 0);
	} else {
		topScreen = C3D_RenderTargetCreate(240, 400, GPU_RB_RGB8, 0);
	}
	bottomScreen = C3D_RenderTargetCreate(240, 320, GPU_RB_RGB8, 0);
	if (!topScreen || !bottomScreen) {
		return false;
	}

	C3D_FrameBegin(0);
	C3D_FrameDrawOn(bottomScreen);
	C3D_RenderTargetClear(bottomScreen, C3D_CLEAR_COLOR, 0, 0);
	C3D_FrameDrawOn(topScreen);
	C3D_RenderTargetClear(topScreen, C3D_CLEAR_COLOR, 0, 0);
	C3D_RenderTargetSetOutput(topScreen, GFX_TOP, GFX_LEFT, GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGB8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8));
	C3D_RenderTargetSetOutput(bottomScreen, GFX_BOTTOM, GFX_LEFT, GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGB8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8));
	C3D_FrameEnd(0);

	if (!C3D_TexInitVRAM(&upscaleBufferTex, 1024, 512, GPU_RGB8)) {
		__builtin_trap();
		return false;
	}
	upscaleBuffer = C3D_RenderTargetCreateFromTex(&upscaleBufferTex, GPU_TEXFACE_2D, 0, 0);
	if (!upscaleBuffer) {
		return false;
	}

	C3D_FrameBegin(0);
	C3D_FrameDrawOn(upscaleBuffer);
	C3D_RenderTargetClear(upscaleBuffer, C3D_CLEAR_COLOR, 0, 0);
	C3D_FrameEnd(0);

	return ctrInitGpu();
}

#ifdef GS_PRUEBA
static volatile int testPictures = 0;
static volatile int testOffset = -1;
static bool testReal = false; /* con el ritmo de verdad, en vez de a todo correr */
static bool testPlay = false; /* pulsa teclas solo */
static int testRound = 0;
#ifdef GS_PERFIL
void __gcov_dump(void);
#endif
static u64 testWorst = 0;
static int testSilences = 0; /* veces que el altavoz se quedo sin nada */
static int testDrops = 0; /* bloques tirados por no caber */
static int testLate = 0; /* fotogramas que pasan de 16,7 ms */
static unsigned testRate = 0;
extern uint64_t mVideoThreadWaited;
#endif

static void _frameReady(void) {
	LightLock_Lock(&readyLock);
	int next = 0;
	while (next == readyNow || next == readyShown) {
		++next;
	}
	LightLock_Unlock(&readyLock);
	memcpy(readyBuffer[next], outputBuffer, 256 * GBA_VIDEO_VERTICAL_PIXELS * sizeof(mColor));
	LightLock_Lock(&readyLock);
	readyNow = next;
	readyFresh = true;
	LightLock_Unlock(&readyLock);
	LightEvent_Signal(&readyEvent);
#ifdef GS_PRUEBA
	++testPictures;
	int id = testPictures + testOffset;
	if (testOffset >= 0 && id % 100 == 0) {
		u64 h = 1469598103934665603ULL;
		int i;
		for (i = 0; i < 256 * 160 / 2; ++i) {
			h = (h ^ ((u32*) readyBuffer[next])[i]) * 0x100000001B3ULL;
		}
		FILE* f = fopen("/mGBA/imagen.txt", "a");
		if (f) {
			fprintf(f, "%u %08lX%08lX\n", (unsigned) id, (unsigned long) (h >> 32), (unsigned long) h);
			fclose(f);
		}
	}
#endif
}

// El fotograma mas nuevo que este completo
static mColor* _takeFrame(void) {
	u64 now = svcGetSystemTick();
	if (drawTicks) {
		lateTicks += (s64) (now - drawTicks) - FRAME_TICKS - FRAME_TICKS / 32;
		if (lateTicks < 0) {
			lateTicks = 0;
		} else if (lateTicks > FRAME_TICKS * 2) {
			lateTicks = FRAME_TICKS * 2;
		}
	}
	drawTicks = now;
	if (readyNow >= 0 && !lateTicks && !gsShortcutsFast()) {
		// Vamos bien de tiempo: esperar un poco a que acabe el de ahora
		s64 left = FRAME_TICKS * 3 / 4 - (s64) (now - gameTicks);
		while (!readyFresh && left > 0) {
			LightEvent_WaitTimeout(&readyEvent, left * 1000 / (SYSCLOCK_ARM11 / 1000000));
			left = FRAME_TICKS * 3 / 4 - (s64) (svcGetSystemTick() - gameTicks);
		}
	}
	LightLock_Lock(&readyLock);
	readyShown = readyNow;
	readyFresh = false;
	LightLock_Unlock(&readyLock);
	return readyShown < 0 ? outputBuffer : readyBuffer[readyShown];
}

static void _cleanup(void) {
	GBAVideoProxyFrameReady = NULL;
	int ready;
	for (ready = 0; ready < READY_BUFFERS; ++ready) {
		if (readyBuffer[ready]) {
			linearFree(readyBuffer[ready]);
			readyBuffer[ready] = NULL;
		}
	}
	if (outputBuffer) {
		linearFree(outputBuffer);
		outputBuffer = NULL;
	}
	if (screenshotBuffer) {
		linearFree(screenshotBuffer);
		screenshotBuffer = NULL;
	}

	C3D_RenderTargetDelete(topScreen);
	C3D_RenderTargetDelete(bottomScreen);
	C3D_RenderTargetDelete(upscaleBuffer);
	C3D_TexDelete(&upscaleBufferTex);
	C3D_TexDelete(&outputTexture[0]);
	C3D_TexDelete(&outputTexture[1]);
	C3D_Fini();

	gsPanelDeinit();
	ctrDeinitGpu();

	gfxExit();

	if (hasSound != NO_SOUND) {
		linearFree(audioLeft);
	}

	if (hasSound == DSP_SUPPORTED) {
		ndspExit();
	}

	camExit();
	ndspExit();
	ptmuExit();
	mcuHwcExit();
}

static void _map3DSKey(struct mInputMap* map, int ctrKey, int key) {
	mInputBindKey(map, _3DS_INPUT, __builtin_ctz(ctrKey), key);
}

static void _drawStart(void) {
	if (frameStarted) {
		return;
	}
	frameStarted = true;

	int screen = screenMode >= SM_PA_TOP ? GSP_SCREEN_TOP : GSP_SCREEN_BOTTOM;
	u32 now = C3D_FrameCounter(screen);
	if (frameLimiter) {
		// GS3DS: cada fotograma tiene su turno. Si uno se retrasa, los siguientes no esperan
		// hasta recuperar lo perdido; asi el juego y la musica no se quedan atras
		++frameCounter;
		if ((s32) (now - frameCounter) > FRAMES_BEHIND || (s32) (frameCounter - now) > 1) {
			frameCounter = now > FRAMES_BEHIND ? now - FRAMES_BEHIND : now;
		}
		while ((s32) (C3D_FrameCounter(screen) - frameCounter) < 0) {
			gspWaitForAnyEvent();
		}
	} else {
		frameCounter = now;
	}
	C3D_FrameBegin(0);
	ctrStartFrame();

	panelThisFrame = false;
	C3D_FrameDrawOn(bottomScreen);
	if (!panelKept) {
		C3D_RenderTargetClear(bottomScreen, C3D_CLEAR_COLOR, 0, 0);
	}
	C3D_FrameDrawOn(topScreen);
	C3D_RenderTargetClear(topScreen, C3D_CLEAR_COLOR, 0, 0);
}

static void _forgetPanel(void) {
	if (panelKept && !panelThisFrame) {
		ctrFlushBatch();
		C3D_RenderTargetClear(bottomScreen, C3D_CLEAR_COLOR, 0, 0);
	}
	panelKept = false;
}

static void _drawEnd(void) {
	if (!frameStarted) {
		return;
	}
	ctrEndFrame();
	C3D_RenderTargetSetOutput(topScreen, GFX_TOP, GFX_LEFT, GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGB8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8));
	C3D_RenderTargetSetOutput(bottomScreen, GFX_BOTTOM, GFX_LEFT, GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGB8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8));
	C3D_FrameEnd(0);
	frameStarted = false;
}

static int _batteryState(void) {
	u8 charge;
	u8 adapter;
	PTMU_GetBatteryChargeState(&adapter);

	int state = 0;
	if (R_SUCCEEDED(MCUHWC_GetBatteryLevel(&charge))) {
		charge |= BATTERY_PERCENTAGE_VALID;
	} else {
		PTMU_GetBatteryLevel(&charge);
		if (charge > 0) {
			--charge;
		}
	}
	if (adapter) {
		state |= BATTERY_CHARGING;
	}
	return state | charge;
}

static void _guiPrepare(void) {
	if (panelThisFrame) {
		panelVertices = ctrVertexCount();
	} else {
		_forgetPanel();
	}
	C3D_FrameDrawOn(bottomScreen);
	ctrSetViewportSize(320, 240, true);
}

static void _guiFinish(void) {
	if (panelThisFrame && ctrVertexCount() != panelVertices) {
		// Un aviso de mGBA ha quedado encima del panel
		panelKept = false;
	}
	ctrFlushBatch();
}

static void _resetCamera(struct m3DSImageSource* imageSource) {
	if (!imageSource->cam) {
		return;
	}
	CAMU_SetSize(imageSource->cam, SIZE_QCIF, CONTEXT_A);
	CAMU_SetOutputFormat(imageSource->cam, OUTPUT_RGB_565, CONTEXT_A);
	CAMU_SetFrameRate(imageSource->cam, FRAME_RATE_30);
	CAMU_FlipImage(imageSource->cam, FLIP_NONE, CONTEXT_A);

	CAMU_SetNoiseFilter(imageSource->cam, true);
	CAMU_SetAutoExposure(imageSource->cam, false);
	CAMU_SetAutoWhiteBalance(imageSource->cam, false);
}

static void _setup(struct mGUIRunner* runner) {
	if (core2) {
		mCoreConfigSetDefaultIntValue(&runner->config, "threadedVideo", 1);
		mCoreConfigSetDefaultIntValue(&runner->config, "threadedVideo.flushScanline", 0);
		mCoreLoadForeignConfig(runner->core, &runner->config);
	}

	runner->core->setPeripheral(runner->core, mPERIPH_ROTATION, &rotation.d);
	runner->core->setPeripheral(runner->core, mPERIPH_IMAGE_SOURCE, &camera.d);
	if (hasSound != NO_SOUND) {
		runner->core->setAVStream(runner->core, &stream);
	}

	_map3DSKey(&runner->core->inputMap, KEY_A, GBA_KEY_A);
	_map3DSKey(&runner->core->inputMap, KEY_B, GBA_KEY_B);
	_map3DSKey(&runner->core->inputMap, KEY_START, GBA_KEY_START);
	_map3DSKey(&runner->core->inputMap, KEY_SELECT, GBA_KEY_SELECT);
	_map3DSKey(&runner->core->inputMap, KEY_UP, GBA_KEY_UP);
	_map3DSKey(&runner->core->inputMap, KEY_DOWN, GBA_KEY_DOWN);
	_map3DSKey(&runner->core->inputMap, KEY_LEFT, GBA_KEY_LEFT);
	_map3DSKey(&runner->core->inputMap, KEY_RIGHT, GBA_KEY_RIGHT);
	_map3DSKey(&runner->core->inputMap, KEY_L, GBA_KEY_L);
	_map3DSKey(&runner->core->inputMap, KEY_R, GBA_KEY_R);

	memset(outputBuffer, 0, 256 * 224 * sizeof(mColor));
	LightLock_Lock(&readyLock);
	readyNow = readyShown = -1;
	readyFresh = false;
	lateTicks = 0;
	drawTicks = 0;
	LightLock_Unlock(&readyLock);
	runner->core->setVideoBuffer(runner->core, outputBuffer, 256);

	unsigned mode;
	if (mCoreConfigGetUIntValue(&runner->config, "screenMode", &mode) && mode < SM_MAX) {
		screenMode = mode;
	}
	if (mCoreConfigGetUIntValue(&runner->config, "filterMode", &mode) && mode < FM_MAX) {
		filterMode = mode;
		if (filterMode == FM_NEAREST) {
			C3D_TexSetFilter(&upscaleBufferTex, GPU_NEAREST, GPU_NEAREST);
		} else {
			C3D_TexSetFilter(&upscaleBufferTex, GPU_LINEAR, GPU_LINEAR);
		}
	}
	if (mCoreConfigGetUIntValue(&runner->config, "darkenMode", &mode) && mode < DM_MAX) {
		darkenMode = mode;
	}
	frameLimiter = true;

	runner->core->setAudioBufferSize(runner->core, AUDIO_SAMPLES);
}

static void _gameLoaded(struct mGUIRunner* runner);

// GS3DS: el sonido no empieza hasta tener una reserva, y si se agota se vuelve a juntar:
// asi un fotograma lento no lo corta. Mientras suena, la velocidad se ajusta un pelo
// (menos de lo que se nota al oido) para que la reserva ni se vacie ni se desborde.
// Solo si la consola no da abasto un buen rato se frena mas: mejor lento que a trozos.
#define AUDIO_RESERVE 80 // milisegundos
#define AUDIO_BEND 0.008 // cuanto se ajusta normalmente, a cada lado
#define AUDIO_BRAKE 0.15 // cuanto se frena con la reserva casi vacia

static void _audioRate(void) {
	ndspChnSetRate(0, audioRate * fpsRatio * audioBend);
}

static int _audioQueued(void) {
	int queued = 0;
	int i;
	for (i = 0; i < DSP_BUFFERS; ++i) {
		queued += dspBuffer[i].status == NDSP_WBUF_QUEUED || dspBuffer[i].status == NDSP_WBUF_PLAYING;
	}
	return queued;
}

static int _audioReserve(void) {
	int blocks = (audioRate * AUDIO_RESERVE / 1000 + AUDIO_SAMPLES - 1) / AUDIO_SAMPLES;
	return blocks < 2 ? 2 : blocks > DSP_BUFFERS / 2 ? DSP_BUFFERS / 2 : blocks;
}

static void _restartAudio(unsigned rate) {
	int i;
	ndspChnWaveBufClear(0);
	for (i = 0; i < DSP_BUFFERS; ++i) {
		dspBuffer[i].status = NDSP_WBUF_FREE;
	}
	bufferId = 0;
	audioRate = rate;
	audioBend = 1;
	audioFilling = true;
	ndspChnSetPaused(0, true);
	_audioRate();
}

/* Al abrir un juego; al volver de la pausa solo hace falta _gameLoaded */
static void _gameOpened(struct mGUIRunner* runner) {
	gsBackupsOpenGame(runner->alone ? NULL : runner->core);
	_gameLoaded(runner);
}

static void _gameLoaded(struct mGUIRunner* runner) {
	switch (runner->core->platform(runner->core)) {
#ifdef M_CORE_GBA
		// TODO: Move these to callbacks
	case mPLATFORM_GBA:
		if (((struct GBA*) runner->core->board)->memory.hw.devices & HW_TILT) {
			HIDUSER_EnableAccelerometer();
		}
		if (((struct GBA*) runner->core->board)->memory.hw.devices & HW_GYRO) {
			HIDUSER_EnableGyroscope();
		}
		break;
#endif
#ifdef M_CORE_GB
	case mPLATFORM_GB:
		if (((struct GB*) runner->core->board)->memory.mbcType == GB_MBC7) {
			HIDUSER_EnableAccelerometer();
		}
		break;
#endif
	default:
		break;
	}
	osSetSpeedupEnable(true);
	frameCounter = C3D_FrameCounter(screenMode >= SM_PA_TOP ? GSP_SCREEN_TOP : GSP_SCREEN_BOTTOM);
#ifdef GS_PRUEBA
	FILE* test = fopen("/mGBA/prueba.txt", "r");
	if (test) {
		fgetc(test);
		testReal = fgetc(test) == 'r';
		testPlay = fgetc(test) == 'k';
		fclose(test);
	}
#endif
	gsPanelLoadGame(runner->core);
	gsFavoritesLoad(&runner->config);
	gsChestsLoad(&runner->config);
	gsTowerLoad(&runner->config);

	if (hasSound == DSP_SUPPORTED) {
		unsigned sampleRate = runner->core->audioSampleRate(runner->core);
		if (!sampleRate) {
			sampleRate = 32768;
		}
		fpsRatio = mCoreCalculateFramerateRatio(runner->core, 16756991. / 280095.);
		_restartAudio(sampleRate);
	}
	unsigned mode;
	if (mCoreConfigGetUIntValue(&runner->config, "screenMode", &mode) && mode < SM_MAX) {
		screenMode = mode;
	}
	if (mCoreConfigGetUIntValue(&runner->config, "filterMode", &mode) && mode < FM_MAX) {
		filterMode = mode;
		if (filterMode == FM_NEAREST) {
			C3D_TexSetFilter(&upscaleBufferTex, GPU_NEAREST, GPU_NEAREST);
		} else {
			C3D_TexSetFilter(&upscaleBufferTex, GPU_LINEAR, GPU_LINEAR);
		}
	}
	if (mCoreConfigGetUIntValue(&runner->config, "darkenMode", &mode) && mode < DM_MAX) {
		darkenMode = mode;
	}
	if (mCoreConfigGetUIntValue(&runner->config, "camera", &mode)) {
		switch (mode) {
		case 0:
		default:
			mode = SELECT_NONE;
			break;
		case 1:
			mode = SELECT_IN1;
			break;
		case 2:
			mode = SELECT_OUT1;
			break;
		}
		if (mode != camera.cam) {
			camera.cam = mode;
			if (camera.buffer) {
				_resetCamera(&camera);
				CAMU_Activate(camera.cam);
			}
		}
	}

	int fakeBool;
	if (mCoreConfigGetIntValue(&runner->config, "interframeBlending", &fakeBool)) {
		interframeBlending = fakeBool;
	}

	if (mCoreConfigGetIntValue(&runner->config, "sgb.borderCrop", &fakeBool)) {
		sgbCrop = fakeBool;
	}
}

static void _gameUnloaded(struct mGUIRunner* runner);
static void _gameClosed(struct mGUIRunner* runner) {
	gsTowerClose(runner->core);
	gsTowerSave(&runner->config);
	_gameUnloaded(runner);
}

static void _gameUnloaded(struct mGUIRunner* runner) {
	gsShortcutsPause(runner->core);
	gsDjinnCancel();
	gsItemsCancel();
	osSetSpeedupEnable(false);
	frameLimiter = true;

	switch (runner->core->platform(runner->core)) {
#ifdef M_CORE_GBA
		// TODO: Move these to callbacks
	case mPLATFORM_GBA:
		if (((struct GBA*) runner->core->board)->memory.hw.devices & HW_TILT) {
			HIDUSER_DisableAccelerometer();
		}
		if (((struct GBA*) runner->core->board)->memory.hw.devices & HW_GYRO) {
			HIDUSER_DisableGyroscope();
		}
		break;
#endif
#ifdef M_CORE_GB
	case mPLATFORM_GB:
		if (((struct GB*) runner->core->board)->memory.mbcType == GB_MBC7) {
			HIDUSER_DisableAccelerometer();
		}
		break;
#endif
	default:
		break;
	}
}

static u32 _setupTex(int out, bool faded) {
	ctrActivateTexture(&outputTexture[out]);
	u32 color;
	if (!faded) {
		color = 0xFFFFFFFF;
		switch (darkenMode) {
		case DM_NATIVE:
		case DM_MAX:
			break;
		case DM_MULT_SCALE_BIAS:
			ctrTextureBias(0x070707);
			// Fall through
		case DM_MULT_SCALE:
			color = 0xFF707070;
			// Fall through
		case DM_MULT:
			ctrTextureMultiply();
			break;
		}
	} else {
		color = 0xFF484848;
		switch (darkenMode) {
		case DM_NATIVE:
		case DM_MAX:
			break;
		case DM_MULT_SCALE_BIAS:
			ctrTextureBias(0x030303);
			// Fall through
		case DM_MULT_SCALE:
			color = 0xFF303030;
			// Fall through
		case DM_MULT:
			ctrTextureMultiply();
			break;
		}

	}
	return color;
}

static void _drawTex(struct mCore* core, bool faded, bool both) {
	unsigned screen_w, screen_h;
	bool isWide = screenMode >= SM_PA_TOP && gfxIsWide();

	if (filterMode < FM_LINEAR_1x || filterMode > FM_LINEAR_3x) {
		// Out-of-range filtering modes are not supported
		filterMode = FM_LINEAR_3x;
	}
	int mult = 1 + filterMode - FM_LINEAR_1x;

	switch (screenMode) {
	case SM_PA_BOTTOM:
		C3D_FrameDrawOn(bottomScreen);
		screen_w = 320;
		screen_h = 240;
		break;
	case SM_PA_TOP:
		C3D_FrameDrawOn(topScreen);
		screen_w = isWide ? 800 : 400;
		screen_h = 240;
		break;
	default:
		C3D_FrameDrawOn(upscaleBuffer);
		// PICA200 erratum: if viewport X coord exceeds 1023, entire polygon
		// is not rendered. If viewport Y coord exceeds 1016, GPU hangs.
		// This can not be mitigated by scissor testing.
		// C3D_FrameDrawOn sets the viewport dims to the texture's dims,
		// thus we must re-set the viewport ourselves.
		screen_w = 256 * mult;
		screen_h = 256 * mult;
		break;
	}
	int wide = isWide ? 2 : 1;

	unsigned corew, coreh;
	core->currentVideoSize(core, &corew, &coreh);

	int w = corew;
	int h = coreh;
	if (sgbCrop && w == 256 && h == 224) {
		w = GB_VIDEO_HORIZONTAL_PIXELS;
		h = GB_VIDEO_VERTICAL_PIXELS;
	}
	int aspectw = w;
	int aspecth = h;
	int gcd = reduceFraction(&aspecth, &aspectw);
	int x = 0;
	int y = 0;

	switch (screenMode) {
	case SM_PA_TOP:
	case SM_PA_BOTTOM:
		w = corew * wide;
		h = coreh;
		x = (screen_w - w) / 2;
		y = (screen_h - h) / 2;
		ctrSetViewportSize(screen_w, screen_h, true);
		break;
	case SM_AF_TOP:
	case SM_AF_BOTTOM:
	case SM_SF_TOP:
	case SM_SF_BOTTOM:
	default: {
		w = corew * mult;
		h = coreh * mult;
		ctrSetViewportSize(screen_w, screen_h, false);
		break;
	}
	}

	uint32_t color = _setupTex(activeOutputTexture, faded);
	ctrAddRectEx(color, x, y, w, h, 0, 0, corew, coreh, 0);
	if (both) {
		color = _setupTex(activeOutputTexture ^ 1, faded);
		ctrAddRectEx(color & 0x7FFFFFFF, x, y, w, h, 0, 0, corew, coreh, 0);
	}
	ctrFlushBatch();

	int innerw = corew;
	int innerh = coreh;
	corew = w;
	coreh = h;
	screen_h = 240;
	if (screenMode < SM_PA_TOP) {
		C3D_FrameDrawOn(bottomScreen);
		screen_w = 320;
	} else {
		C3D_FrameDrawOn(topScreen);
		screen_w = isWide ? 800 : 400;
	}
	ctrSetViewportSize(screen_w, screen_h, true);

	float afw, afh;
	switch (screenMode) {
	default:
		return;
	case SM_AF_TOP:
	case SM_AF_BOTTOM:
		afw = screen_w / (float) aspectw;
		afh = screen_h / (float) aspecth;
		innerw *= wide;
		if (afw * aspecth > screen_h) {
			w = innerw * afh / gcd;
			h = innerh * afh / gcd;
		} else {
			h = innerh * afw / gcd;
			w = innerw * afw / gcd;
		}
		break;
	case SM_SF_TOP:
	case SM_SF_BOTTOM:
		w = screen_w;
		h = screen_h;
		break;
	}

	x = (screen_w - w) / 2;
	y = (screen_h - h) / 2;
	ctrActivateTexture(&upscaleBufferTex);
	ctrAddRectEx(0xFFFFFFFF, x, y, w, h, 0, 0, corew, coreh, 0);
	ctrFlushBatch();
}

static void _prepareForFrame(struct mGUIRunner* runner) {
	UNUSED(runner);
	activeOutputTexture ^= 1;
}

#ifdef GS_PRUEBA
static u64 testStart, testCore, testOther, testDraw;
static int testFrames = 0;
static FILE* testLog;
#endif

static void _drawFrame(struct mGUIRunner* runner, bool faded) {
	UNUSED(runner);
#ifdef GS_PRUEBA
	u64 testNow = svcGetSystemTick();
	if (testStart) {
		testCore += testNow - testStart;
		if (testNow - testStart > testWorst) {
			testWorst = testNow - testStart;
		}
		testLate += testNow - testStart > FRAME_TICKS;
	}
	testDraw = testNow;
	if (testOffset < 0 && testCore > 60 * FRAME_TICKS / 60) {
		/* Al empezar todo va a la par: la imagen n es la del fotograma n + offset */
		testOffset = runner->core->frameCounter(runner->core) - testPictures - runner->core->videoLogger->framesPending;
	}
	/* Huella de la RAM y los registros, para compararla con la del PC */
	if (runner->core->platform(runner->core) == mPLATFORM_GBA && runner->core->frameCounter(runner->core) % 100 == 0) {
		const struct GBA* gba = runner->core->board;
		u64 h = 1469598103934665603ULL;
		int i;
		for (i = 0; i < 0x48000 / 4; ++i) {
			h = (h ^ gba->memory.wram[i]) * 0x100000001B3ULL;
		}
		for (i = 0; i < 16; ++i) {
			h = (h ^ (uint32_t) gba->cpu->gprs[i]) * 0x100000001B3ULL;
		}
		h = (h ^ (uint32_t) gba->cpu->cpsr.packed) * 0x100000001B3ULL;
		h = (h ^ (uint32_t) gba->cpu->cycles) * 0x100000001B3ULL;
		FILE* f = fopen("/mGBA/huella.txt", "a");
		if (f) {
			fprintf(f, "%u %08lX%08lX\n", (unsigned) runner->core->frameCounter(runner->core), (unsigned long) (h >> 32), (unsigned long) h);
			fclose(f);
		}
	}
	if (++testFrames == 120) {
		if (!testLog) {
			testLog = fopen("/mGBA/medida.txt", "w");
		}
		fprintf(testLog, "juego %.2f ms  peor %.2f  tarde %i  resto %.2f ms  silencios %i  tirados %i  audio %u  espera %.2f\n", testCore / 120 / 268111.856, testWorst / 268111.856, testLate, testOther / 120 / 268111.856, testSilences, testDrops, testRate, mVideoThreadWaited / 120 / 268111.856);
		mVideoThreadWaited = 0;
		testWorst = 0;
		testLate = testSilences = testDrops = 0;
		fflush(testLog);
		testCore = testOther = 0;
		testFrames = 0;
	}
#endif
	C3D_Tex* tex = &outputTexture[activeOutputTexture];

	mColor* frame = _takeFrame();
	GSPGPU_FlushDataCache(frame, 256 * GBA_VIDEO_VERTICAL_PIXELS * 2);
	C3D_SyncDisplayTransfer(
			(u32*) frame, GX_BUFFER_DIM(256, GBA_VIDEO_VERTICAL_PIXELS),
			tex->data, GX_BUFFER_DIM(256, 256),
			GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGB565) |
				GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB565) |
				GX_TRANSFER_OUT_TILED(1) | GX_TRANSFER_FLIP_VERT(1));

	if (hasSound == NO_SOUND) {
		mAudioBufferClear(runner->core->getAudioBuffer(runner->core));
	}

	_drawTex(runner->core, faded, interframeBlending);

	// GS3DS: panel tactil, solo si el juego ocupa la pantalla superior y no hay menu
	if (!faded && screenMode >= SM_PA_TOP) {
		C3D_FrameDrawOn(bottomScreen);
		ctrSetViewportSize(320, 240, true);
		panelThisFrame = gsPanelDraw(runner->core, runner->params.font, panelKept);
		ctrFlushBatch();
		if (panelThisFrame) {
			panelKept = true;
		} else {
			_forgetPanel();
		}
	} else {
		_forgetPanel();
	}

	// GS3DS: el contador, en la pantalla de arriba para no tapar el panel
	runner->fpsDrawn = panelThisFrame && runner->showFps;
	if (runner->fpsDrawn) {
		C3D_FrameDrawOn(topScreen);
		ctrSetViewportSize(400, 240, true);
		gsUiText(runner->params.font, 397, 12, GUI_ALIGN_RIGHT, COL_GOLD, "%.1f", runner->fps);
		ctrFlushBatch();
	}
}

static void _drawScreenshot(struct mGUIRunner* runner, const mColor* pixels, unsigned width, unsigned height, bool faded) {
	C3D_Tex* tex = &outputTexture[activeOutputTexture];

	if (!screenshotBuffer) {
		screenshotBuffer = linearMemAlign(256 * 224 * sizeof(mColor), 0x80);
	}
	unsigned y;
	for (y = 0; y < height; ++y) {
		memcpy(&screenshotBuffer[y * 256], &pixels[y * width], width * sizeof(mColor));
		memset(&screenshotBuffer[y * 256 + width], 0, (256 - width) * sizeof(mColor));
	}

	GSPGPU_FlushDataCache(screenshotBuffer, 256 * height * sizeof(mColor));
	C3D_SyncDisplayTransfer(
			(u32*) screenshotBuffer, GX_BUFFER_DIM(256, height),
			tex->data, GX_BUFFER_DIM(256, 256),
			GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGB565) |
				GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB565) |
				GX_TRANSFER_OUT_TILED(1) | GX_TRANSFER_FLIP_VERT(1));

	_drawTex(runner->core, faded, false);
}

static uint16_t _pollGameInput(struct mGUIRunner* runner) {
	UNUSED(runner);

	hidScanInput();
	uint32_t activeKeys = hidKeysHeld();
	uint16_t keys = mInputMapKeyBits(&runner->core->inputMap, _3DS_INPUT, activeKeys, 0);
	keys |= (activeKeys >> 24) & 0xF0;
	// GS3DS: teclas que pulsa el panel, guardado y avance rapidos
	if (!gsShortcutsCasting()) {
		gsDjinnRun(runner->core);
		gsItemsRun(runner->core);
		gsHealRun(runner->core);
	}
	keys = gsTowerRun(runner->core, keys);
	keys = gsShortcutsInput(runner->core, keys);
	gsFavoritesSave(&runner->config);
	gsChestsSave(&runner->config);
	gsTowerSave(&runner->config);
	// Al salir de la torre se vuelve a la pantalla de inicio
	runner->finish = gsTowerLeft();
	if (screenMode >= SM_PA_TOP) {
		unsigned mode = SM_PA_TOP + gsShortcutsScreen(screenMode - SM_PA_TOP);
		if (mode != screenMode) {
			screenMode = mode;
			mCoreConfigSetUIntValue(&runner->config, "screenMode", mode);
			mCoreConfigSave(&runner->config);
		}
	}
	gameTicks = svcGetSystemTick();
#ifdef GS_PRUEBA
	if (testPlay && !gsTowerBooting()) {
		static const uint16_t pressed[] = { 0, 0x10, 0x80, 0, 1, 2, 0x40, 0x20, 0x200, 0, 8, 8, 0, 0x100, 1, 1 };
		++testRound;
		if (gsTowerOpened()) {
			struct GsTowerView view;
			gsTowerRead(&view);
			if (testRound % 60 == 0 && view.state == TOWER_LOBBY && !view.busy) {
				gsTowerClimb();
			}
			keys |= testRound % 16 < 4 ? 1 : 0;
		} else {
			keys |= pressed[testRound / 40 % 16];
		}
	}
#ifdef GS_PERFIL
	static int played = 0;
	if (++played == 1500) {
		__gcov_dump();
		FILE* f = fopen("/mGBA/perfil.txt", "w");
		fprintf(f, "ok\n");
		fclose(f);
	}
#endif
	if (!testReal) {
		frameLimiter = false;
	}
	testStart = svcGetSystemTick();
	if (testDraw) {
		testOther += testStart - testDraw;
	}
#endif
	return keys;
}

static void _incrementScreenMode(struct mGUIRunner* runner) {
	UNUSED(runner);
	screenMode = (screenMode + 1) % SM_MAX;
	mCoreConfigSetUIntValue(&runner->config, "screenMode", screenMode);
}

static void _setFrameLimiter(struct mGUIRunner* runner, bool limit) {
	UNUSED(runner);
	limit = limit && !gsShortcutsFast();
	if (frameLimiter == limit) {
		return;
	}
	frameLimiter = limit;
}

static bool _running(struct mGUIRunner* runner) {
	UNUSED(runner);
	return aptMainLoop();
}

static uint32_t _pollInput(const struct mInputMap* map) {
	hidScanInput();
	int activeKeys = hidKeysHeld();
	return mInputMapKeyBits(map, _3DS_INPUT, activeKeys, 0);
}

static enum GUICursorState _pollCursor(unsigned* x, unsigned* y) {
	hidScanInput();
	if (!(hidKeysHeld() & KEY_TOUCH)) {
		return GUI_CURSOR_NOT_PRESENT;
	}
	touchPosition pos;
	hidTouchRead(&pos);
	*x = pos.px;
	*y = pos.py;
	return GUI_CURSOR_DOWN;
}

static void _sampleRotation(struct mRotationSource* source) {
	struct m3DSRotationSource* rotation = (struct m3DSRotationSource*) source;
	// Work around ctrulib getting the entries wrong
	rotation->accel = *(accelVector*) &hidSharedMem[0x48];
	rotation->gyro = *(angularRate*) &hidSharedMem[0x5C];
}

static int32_t _readTiltX(struct mRotationSource* source) {
	struct m3DSRotationSource* rotation = (struct m3DSRotationSource*) source;
	return rotation->accel.x << 18L;
}

static int32_t _readTiltY(struct mRotationSource* source) {
	struct m3DSRotationSource* rotation = (struct m3DSRotationSource*) source;
	return rotation->accel.y << 18L;
}

static int32_t _readGyroZ(struct mRotationSource* source) {
	struct m3DSRotationSource* rotation = (struct m3DSRotationSource*) source;
	return rotation->gyro.y << 17L; // Yes, y
}

static void _startRequestImage(struct mImageSource* source, unsigned w, unsigned h, int colorFormats) {
	UNUSED(colorFormats);
	struct m3DSImageSource* imageSource = (struct m3DSImageSource*) source;

	_resetCamera(imageSource);

	CAMU_SetTrimming(PORT_CAM1, true);
	CAMU_SetTrimmingParamsCenter(PORT_CAM1, w, h, 176, 144);
	CAMU_GetBufferErrorInterruptEvent(&imageSource->handles[1], PORT_CAM1);

	if (imageSource->bufferSize != w * h * 2 && imageSource->buffer) {
		free(imageSource->buffer);
		imageSource->buffer = NULL;
	}
	imageSource->bufferSize = w * h * 2;
	if (!imageSource->buffer) {
		imageSource->buffer = malloc(imageSource->bufferSize);
	}
	CAMU_GetMaxBytes(&imageSource->transferSize, w, h);
	CAMU_SetTransferBytes(PORT_CAM1, imageSource->transferSize, w, h);
	CAMU_Activate(imageSource->cam);
	CAMU_ClearBuffer(PORT_CAM1);
	CAMU_StartCapture(PORT_CAM1);

	if (imageSource->cam) {
		CAMU_SetReceiving(&imageSource->handles[0], imageSource->buffer, PORT_CAM1, imageSource->bufferSize, imageSource->transferSize);
	}
}

static void _stopRequestImage(struct mImageSource* source) {
	struct m3DSImageSource* imageSource = (struct m3DSImageSource*) source;

	free(imageSource->buffer);
	imageSource->buffer = NULL;
	svcCloseHandle(imageSource->handles[0]);
	svcCloseHandle(imageSource->handles[1]);

	CAMU_StopCapture(PORT_CAM1);
	CAMU_Activate(SELECT_NONE);
}


static void _requestImage(struct mImageSource* source, const void** buffer, size_t* stride, enum mColorFormat* colorFormat) {
	struct m3DSImageSource* imageSource = (struct m3DSImageSource*) source;

	if (!imageSource->cam) {
		memset(imageSource->buffer, 0, imageSource->bufferSize);
		*buffer = imageSource->buffer;
		*stride = 128;
		*colorFormat = mCOLOR_RGB565;
		return;
	}

	s32 i;
	svcWaitSynchronizationN(&i, imageSource->handles, 2, false, U64_MAX);

	if (i == 0) {
		*buffer = imageSource->buffer;
		*stride = 128;
		*colorFormat = mCOLOR_RGB565;
	} else {
		CAMU_ClearBuffer(PORT_CAM1);
		CAMU_StartCapture(PORT_CAM1);
	}

	svcCloseHandle(imageSource->handles[0]);
	CAMU_SetReceiving(&imageSource->handles[0], imageSource->buffer, PORT_CAM1, imageSource->bufferSize, imageSource->transferSize);
}

static void _postAudioBuffer(struct mAVStream* stream, struct mAudioBuffer* buffer) {
	UNUSED(stream);
	if (hasSound != DSP_SUPPORTED) {
		return;
	}
	int queued = _audioQueued();
	int reserve = _audioReserve();
	if (!queued && !audioFilling) {
		audioFilling = true;
		ndspChnSetPaused(0, true);
#ifdef GS_PRUEBA
		++testSilences;
#endif
	}
	if (queued == DSP_BUFFERS || (queued > reserve * 2 && !frameLimiter)) {
		// Con el avance rapido sobra sonido
		mAudioBufferClear(buffer);
#ifdef GS_PRUEBA
		++testDrops;
#endif
		return;
	}
	ndspWaveBuf* block = &dspBuffer[bufferId];
	int16_t* samples = block->data_pcm16;
	bufferId = (bufferId + 1) % DSP_BUFFERS;
	memset(block, 0, sizeof(*block));
	block->data_pcm16 = samples;
	block->nsamples = AUDIO_SAMPLES;
	mAudioBufferRead(buffer, samples, AUDIO_SAMPLES);
	DSP_FlushDataCache(samples, AUDIO_SAMPLES * 2 * sizeof(int16_t));
	ndspChnWaveBufAdd(0, block);
	++queued;

	if (audioFilling) {
		if (queued >= reserve) {
			audioFilling = false;
			ndspChnSetPaused(0, false);
		}
		return;
	}
	double off = (double) (queued - reserve) / reserve;
	double bend = 1 + AUDIO_BEND * (off > 1 ? 1 : off);
	if (off < -0.5) {
		bend -= AUDIO_BRAKE * (-0.5 - off) * 2;
	}
	audioBend += (bend - audioBend) / (off < -0.5 ? 6 : 16);
	_audioRate();
}

static void _audioRateChanged(struct mAVStream* stream, unsigned sampleRate) {
	UNUSED(stream);
	audioRate = sampleRate ? sampleRate : 32768;
#ifdef GS_PRUEBA
	testRate = audioRate;
#endif
	if (hasSound == DSP_SUPPORTED) {
		_audioRate();
	}
}

static enum GUIKeyboardStatus _keyboardRun(struct GUIKeyboardParams* keyboard) {
	SwkbdState swkbd;
	swkbdInit(&swkbd, SWKBD_TYPE_NORMAL, 2, keyboard->maxLen);
	swkbdSetInitialText(&swkbd, keyboard->result);
	if (keyboard->multiline) {
		swkbdSetFeatures(&swkbd, SWKBD_MULTILINE);
	}

	SwkbdButton button = swkbdInputText(&swkbd,  keyboard->result, sizeof( keyboard->result));
	if (button == SWKBD_BUTTON_CONFIRM) {
		return GUI_KEYBOARD_DONE;
	} else {
		return GUI_KEYBOARD_CANCEL;
	}
}

THREAD_ENTRY _core2Test(void* context) {
	UNUSED(context);
}

int main(int argc, char* argv[]) {
	char initialPath[PATH_MAX] = { 0 };
	if (argc > 1) {
		strncpy(initialPath, argv[1], sizeof(PATH_MAX));
	} else {
		u8 hmac[0x20];
		memset(hmac, 0, sizeof(hmac));
		APT_ReceiveDeliverArg(initialPath, sizeof(initialPath), hmac, NULL, NULL);
	}

	rotation.d.sample = _sampleRotation;
	rotation.d.readTiltX = _readTiltX;
	rotation.d.readTiltY = _readTiltY;
	rotation.d.readGyroZ = _readGyroZ;

	stream.videoDimensionsChanged = NULL;
	stream.postVideoFrame = NULL;
	stream.postAudioFrame = NULL;
	stream.postAudioBuffer = _postAudioBuffer;
	stream.audioRateChanged = _audioRateChanged;

	camera.d.startRequestImage = _startRequestImage;
	camera.d.stopRequestImage = _stopRequestImage;
	camera.d.requestImage = _requestImage;
	camera.buffer = NULL;
	camera.bufferSize = 0;
	camera.cam = SELECT_IN1;

	ptmuInit();
	mcuHwcInit();
	camInit();

	hasSound = NO_SOUND;
	if (!ndspInit()) {
		hasSound = DSP_SUPPORTED;
		ndspSetOutputMode(NDSP_OUTPUT_STEREO);
		ndspSetOutputCount(1);
		ndspChnReset(0);
		ndspChnSetFormat(0, NDSP_FORMAT_STEREO_PCM16);
		ndspChnSetInterp(0, NDSP_INTERP_NONE);
		ndspChnWaveBufClear(0);
		audioLeft = linearMemAlign(AUDIO_SAMPLES * DSP_BUFFERS * 2 * sizeof(int16_t), 0x80);
		memset(dspBuffer, 0, sizeof(dspBuffer));
		int i;
		for (i = 0; i < DSP_BUFFERS; ++i) {
			dspBuffer[i].data_pcm16 = &audioLeft[AUDIO_SAMPLES * i * 2];
			dspBuffer[i].nsamples = AUDIO_SAMPLES;
		}
	}

	gfxInit(GSP_BGR8_OES, GSP_BGR8_OES, true);

	// GS3DS: no activamos el modo ancho (800 px). Azahar lo muestra estirado y cortado,
	// y en "Pixel-Accurate" solo duplica cada pixel, asi que no aporta nitidez.
	gfxSetWide(false);

	if (!_initGpu()) {
		outputTexture[0].data = NULL;
		_cleanup();
		return 1;
	}

	C3D_TexSetWrap(&upscaleBufferTex, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
	C3D_TexSetFilter(&upscaleBufferTex, GPU_LINEAR, GPU_LINEAR);

	int i;
	for (i = 0; i < 2; ++i) {
		if (!C3D_TexInitVRAM(&outputTexture[i], 256, 256, GPU_RGB565)) {
			_cleanup();
			return 1;
		}
		C3D_TexSetWrap(&outputTexture[i], GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
		C3D_TexSetFilter(&outputTexture[i], GPU_NEAREST, GPU_NEAREST);
		void* outputTextureEnd = (u8*)outputTexture[i].data + 256 * 256 * 2;

		// Zero texture data to make sure no garbage around the border interferes with filtering
		GX_MemoryFill(
				outputTexture[i].data, 0x0000, outputTextureEnd, GX_FILL_16BIT_DEPTH | GX_FILL_TRIGGER,
				NULL, 0, NULL, 0);
		gspWaitForPSC0();
	}

	gsPanelInit();
	gsMenuInit();

	struct GUIFont* font = GUIFontCreate();

	if (!font) {
		_cleanup();
		return 1;
	}
	outputBuffer = linearMemAlign(256 * 224 * sizeof(mColor), 0x80);
	LightLock_Init(&readyLock);
	LightEvent_Init(&readyEvent, RESET_ONESHOT);
	bool readyAll = true;
	int ready;
	for (ready = 0; ready < READY_BUFFERS; ++ready) {
		readyBuffer[ready] = linearMemAlign(256 * GBA_VIDEO_VERTICAL_PIXELS * sizeof(mColor), 0x80);
		readyAll = readyAll && readyBuffer[ready];
	}
	if (readyAll) {
		GBAVideoProxyFrameReady = _frameReady;
	}

	struct mGUIRunner runner = {
		.params = {
			320, 240,
			font, "/",
			_drawStart, _drawEnd,
			_pollInput, _pollCursor,
			_batteryState,
			_guiPrepare, _guiFinish,
			_keyboardRun,
		},
		.keySources = (struct GUIInputKeys[]) {
			{
				.name = "3DS Input",
				.id = _3DS_INPUT,
				.keyNames = (const char*[]) {
					"A",
					"B",
					"Select",
					"Start",
					"D-Pad Right",
					"D-Pad Left",
					"D-Pad Up",
					"D-Pad Down",
					"R",
					"L",
					"X",
					"Y",
					0,
					0,
					"ZL",
					"ZR",
					0,
					0,
					0,
					0,
					0,
					0,
					0,
					0,
					"C-Stick Right",
					"C-Stick Left",
					"C-Stick Up",
					"C-Stick Down",
				},
				.nKeys = 28
			},
			{ .id = 0 }
		},
		.configExtra = (struct GUIMenuItem[]) {
#ifdef M_CORE_GBA
			{
				.title = "Sync",
				.data = GUI_V_S("threadedVideo.flushScanline"),
				.state = 0,
				.validStates = (const char*[]) {
					"Loose (faster, can tear)", "Strict (slower, less input lag)"
				},
				.stateMappings = (const struct GUIVariant[]) {
					GUI_V_I(0),
					GUI_V_I(-1),
				},
				.nStates = 2
			},
#endif

			{
				.title = "Screen mode",
				.data = GUI_V_S("screenMode"),
				.submenu = 0,
				.state = SM_AF_TOP,
				.validStates = (const char*[]) {
					"Pixel-Accurate/Bottom",
					"Aspect-Ratio Fit/Bottom",
					"Stretched/Bottom",
					"Pixel-Accurate/Top",
					"Aspect-Ratio Fit/Top",
					"Stretched/Top",
				},
				.nStates = 6
			},
			{
				.title = "Filtering",
				.data = GUI_V_S("filterMode"),
				.submenu = 0,
				.state = FM_LINEAR_3x,
				.validStates = (const char*[]) {
					NULL, // Disable choosing nearest neighbor; it always looks bad
					"Bilinear (smoother)",
					"Bilinear (pixelated)",
					"Bilinear (ultrasharp)",
				},
				.nStates = 4
			},
			{
				.title = "Screen darkening",
				.data = GUI_V_S("darkenMode"),
				.submenu = 0,
				.state = DM_NATIVE,
				.validStates = (const char*[]) {
					"None",
					"Dark",
					"Very dark",
					"Grayed",
				},
				.nStates = 4
			},
			{
				.title = "Camera",
				.data = GUI_V_S("camera"),
				.submenu = 0,
				.state = 1,
				.validStates = (const char*[]) {
					"None",
					"Inner",
					"Outer",
				},
				.nStates = 3
			}
		},
#ifdef M_CORE_GBA
		.nConfigExtra = 4,
#else
		.nConfigExtra = 5,
#endif
		.setup = _setup,
		.teardown = NULL,
		.gameLoaded = _gameOpened,
		.gameUnloaded = _gameClosed,
		.prepareForFrame = _prepareForFrame,
		.drawFrame = _drawFrame,
		.drawScreenshot = _drawScreenshot,
		.paused = _gameUnloaded,
		.unpaused = _gameLoaded,
		.incrementScreenMode = _incrementScreenMode,
		.setFrameLimiter = _setFrameLimiter,
		.pollGameInput = _pollGameInput,
		.running = _running
	};

	runner.autosave.pending = false;
	runner.autosave.running = true;
	runner.autosave.core = NULL;
	MutexInit(&runner.autosave.mutex);
	ConditionInit(&runner.autosave.cond);

	APT_SetAppCpuTimeLimit(20);
	runner.autosave.thread = threadCreate(mGUIAutosaveThread, &runner.autosave, 0x2000, 0x1F, 1, false);

	Thread thread2;
	if (ThreadCreate(&thread2, _core2Test, NULL) == 0) {
		core2 = true;
		ThreadJoin(&thread2);
	}

	mGUIInit(&runner, "3ds");

	_map3DSKey(&runner.params.keyMap, KEY_X, GUI_INPUT_CANCEL);
	_map3DSKey(&runner.params.keyMap, KEY_Y, mGUI_INPUT_SCREEN_MODE);
	_map3DSKey(&runner.params.keyMap, KEY_B, GUI_INPUT_BACK);
	_map3DSKey(&runner.params.keyMap, KEY_A, GUI_INPUT_SELECT);
	_map3DSKey(&runner.params.keyMap, KEY_UP, GUI_INPUT_UP);
	_map3DSKey(&runner.params.keyMap, KEY_DOWN, GUI_INPUT_DOWN);
	_map3DSKey(&runner.params.keyMap, KEY_LEFT, GUI_INPUT_LEFT);
	_map3DSKey(&runner.params.keyMap, KEY_RIGHT, GUI_INPUT_RIGHT);
	_map3DSKey(&runner.params.keyMap, KEY_CSTICK_UP, mGUI_INPUT_INCREASE_BRIGHTNESS);
	_map3DSKey(&runner.params.keyMap, KEY_CSTICK_DOWN, mGUI_INPUT_DECREASE_BRIGHTNESS);

	Result res = romfsInit();
	bool useRomfs = false;
	if (R_SUCCEEDED(res)) {
		useRomfs = mGUIGetRom(&runner, initialPath, sizeof(initialPath));
		if (!useRomfs) {
			romfsExit();
			GUIFontDestroy(font);
			_cleanup();
			return 1;
		}
	}

	if (initialPath[0] == '/' || useRomfs) {
		mGUILoadInputMaps(&runner);
		mGUIRun(&runner, initialPath);
	} else {
		gsSelectorRun(&runner);
	}

	mGUIDeinit(&runner);

	if (useRomfs) {
		romfsExit();
	}
	GUIFontDestroy(font);
	_cleanup();
	return 0;
}
