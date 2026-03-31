#include "Main.hpp"
#include "Utils.hpp"
#include "AEMtx33.h"
#include "AEGraphics.h"
#include "SFX.hpp"

//fade-in fade-out
static AEGfxVertexList* fadeMesh = 0;
static float fadeAlpha = 1.f;
static float fadeSpeed = 0.8f;
static bool fadeIn = true;
static bool fadeOut = false;
static float logoWidth = 0.0f;
static float logoHeight = 0.0f;

//pause
static float pause = 1.f; //logo will be visible for 2 secs
static float timer = 0.f;

//to display digipen logo
static AEMtx33 transform;
static AEGfxVertexList* start = 0;
static AEVec2 position = { 0, 0 };
AEGfxTexture* pTex;

static s8 gFont = -1;

static void printText(s8 font, const char* text, AEVec2 pos) {
	AEGfxPrint(font, text, pos.x, pos.y, 1.f, 0.f, 0.f, 0.f, 1.f);
}

void start_init() {
	start = sqrMesh(0xFFFFFFFF);
	fadeMesh = sqrMesh(0xFF000000);
	gFont = AEGfxCreateFont("Assets/liberation-mono.ttf", 15);

	fadeAlpha = 1.f;
	fadeIn = true;
	fadeOut = false;
	timer = 0.f;

	pTex = AEGfxTextureLoad("Assets/DigiPen_Singapore_WEB_BLACK.png");
}

void start_update() {

	if (AEInputCheckTriggered(AEVK_SPACE)) {
		SFX_PlayBGM(BGM_GAMEPLAY);
		nextState = GS_MENU;
	}

	if(fadeIn) {
		fadeAlpha -= fadeSpeed * g_dt;

		if (fadeAlpha <= 0.f) {
			fadeAlpha = 0.f;
			fadeIn = false;
		}

	}

	else if (!fadeOut) {
		timer += g_dt;

		if (timer >= pause) {
			fadeOut = true;
		}
	}

	else if (fadeOut) {
		fadeAlpha += fadeSpeed * g_dt;

		if (fadeAlpha >= 1.f) {
			fadeAlpha = 1.f;

			SFX_PlayBGM(BGM_GAMEPLAY);
			nextState = GS_MENU;	
		}
	}
}

void start_draw() {
	AEGfxSetCamPosition(0, 0);
	AEGfxSetBackgroundColor(1.f, 1.f, 1.f);

	// Draw DigiPen logo
	if (pTex)
	{
		AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
		AEGfxSetColorToMultiply(1.f, 1.f, 1.f, 1.f); // no tint
		AEGfxSetColorToAdd(0.f, 0.f, 0.f, 0.f);      // no additive
		AEGfxTextureSet(pTex, 0, 0);
		AEGfxSetBlendMode(AE_GFX_BM_NONE);

		// Draw at center of screen, size is actual image size
		DrawMesh(start, { 0, 0 }, 1524.f, 445.f);

		printText(gFont, "Hit \"Space\" to enter mainmenu", { -0.15f, -0.85f });
	}

	// Draw fade overlay
	AEGfxSetRenderMode(AE_GFX_RM_COLOR);
	AEGfxSetBlendMode(AE_GFX_BM_BLEND);

	AEGfxSetTransparency(fadeAlpha);
	DrawMesh(fadeMesh, { 0,0 }, 1600.f, 900.f);

	AEGfxSetTransparency(1.f);
}

void start_free() {
	if (start) AEGfxMeshFree(start);
	if (fadeMesh) AEGfxMeshFree(fadeMesh);
	if (pTex) AEGfxTextureUnload(pTex);
}