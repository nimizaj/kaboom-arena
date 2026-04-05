//Afif, Yun Xi
#include "Main.hpp"
#include "Utils.hpp"
#include "AEMtx33.h"
#include "AEGraphics.h"
#include "SFX.hpp"

// Internal State
namespace
{
    // Fade-in / Fade-out mechanics
    // We achieve the fade effect by drawing a pure black rectangle over the entire screen 
    // and slowly changing its transparency (alpha) over time.
    static AEGfxVertexList* fadeMesh = nullptr;
    static float fadeAlpha = 1.0f;
    static float fadeSpeed = 0.8f;
    static bool fadeIn = true;
    static bool fadeOut = false;

    // Timing
    static float pause = 1.0f; // How long the logo stays fully visible
    static float timer = 0.0f;

    // Logo Rendering Data
    static AEGfxVertexList* start = nullptr;
    static AEGfxTexture* pTex = nullptr;
    static s8 gFont = -1;

    // Helper Functions
    static void printText(s8 font, const char* text, AEVec2 pos) {
        AEGfxPrint(font, text, pos.x, pos.y, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    }
}

// System Functions

void start_init() {
    // Load a white square for the logo texture to sit on
    start = sqrMesh(0xFFFFFFFF);

    // Load a pure black square to act as our screen-dimming overlay
    fadeMesh = sqrMesh(0xFF000000);

    gFont = AEGfxCreateFont("Assets/liberation-mono.ttf", 15);
    pTex = AEGfxTextureLoad("Assets/DigiPen_Singapore_WEB_BLACK.png");

    // Reset the fade state machine in case the player somehow returns here
    fadeAlpha = 1.0f;
    fadeIn = true;
    fadeOut = false;
    timer = 0.0f;
}

void start_update() {

    // Early Skip: Let the user bypass the splash screen immediately
    if (AEInputCheckTriggered(AEVK_SPACE)) {
        SFX_PlayBGM(BGM_GAMEPLAY);
        nextState = GS_MENU;
    }

    // Phase 1: Fade In (Decrease black overlay alpha to 0)
    if (fadeIn) {
        fadeAlpha -= fadeSpeed * g_dt;

        if (fadeAlpha <= 0.0f) {
            fadeAlpha = 0.0f;
            fadeIn = false;
        }
    }
    // Phase 2: Hold (Wait for a few seconds so the user can read the logo)
    else if (!fadeOut) {
        timer += g_dt;

        if (timer >= pause) {
            fadeOut = true;
        }
    }
    // Phase 3: Fade Out (Increase black overlay alpha back to 1)
    else if (fadeOut) {
        fadeAlpha += fadeSpeed * g_dt;

        if (fadeAlpha >= 1.0f) {
            fadeAlpha = 1.0f;

            // Transition finished! Start the menu music and switch states.
            SFX_PlayBGM(BGM_GAMEPLAY);
            nextState = GS_MENU;
        }
    }
}

void start_draw() {
    // Reset camera so the logo is perfectly centered
    AEGfxSetCamPosition(0.0f, 0.0f);

    // White background for the DigiPen logo
    AEGfxSetBackgroundColor(1.0f, 1.0f, 1.0f);

    // Draw DigiPen logo
    if (pTex)
    {
        AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
        AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f); // No tint
        AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);      // No additive glow
        AEGfxTextureSet(pTex, 0, 0);
        AEGfxSetBlendMode(AE_GFX_BM_NONE);

        // Draw at center of screen. Size is hardcoded to match the actual image resolution.
        DrawMesh(start, { 0.0f, 0.0f }, 1524.0f, 445.0f);

        printText(gFont, "Hit \"Space\" to skip", { -0.15f, -0.85f });
    }

    // Draw Fade Overlay
    // This must be drawn last so it covers the logo and text completely.
    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);
    AEGfxSetTransparency(fadeAlpha);

    DrawMesh(fadeMesh, { 0.0f, 0.0f }, 1600.0f, 900.0f);

    // Reset transparency for the next frame/state
    AEGfxSetTransparency(1.0f);
}

void start_free() {
    if (start) {
        AEGfxMeshFree(start);
        start = nullptr;
    }
    if (fadeMesh) {
        AEGfxMeshFree(fadeMesh);
        fadeMesh = nullptr;
    }
    if (pTex) {
        AEGfxTextureUnload(pTex);
        pTex = nullptr;
    }
    if (gFont >= 0) {
        AEGfxDestroyFont(gFont);
        gFont = -1;
    }
}