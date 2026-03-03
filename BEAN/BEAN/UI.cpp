#include "UI.hpp"
#include <stdio.h>

static s8 fontId = -1;
static char strBuffer[256];
static char itemBuffer[256]; // Separate buffer for items

void UI_Load()
{
    fontId = AEGfxCreateFont("Assets/buggy-font.ttf", 30);
}

void UI_Draw(Player* pPlayer, bool isDebugMode, bool isFlying, float timeScale, float meteorSpeed)
{
    if (fontId < 0 || !pPlayer) return;

    // 1. Lock UI to Screen
    AEGfxSetCamPosition(0.0f, 0.0f);

    // Setup Text Rendering
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    // --- DRAW MAIN STATS ---
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f); // White
    sprintf_s(strBuffer, "Lives: %d   Score: %d", pPlayer->lives, (int)pPlayer->score);
    AEGfxPrint(fontId, strBuffer, -0.95f, 0.90f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);

    // --- DRAW POWER-UP LIST ---
    // Moved Left to avoid Cut-off: 
    // -0.10f places it slightly left of center-right, ensuring room for text.
    float textX = -0.10f;
    float textY = 0.80f;

    // 1. Check for Helmet
    if (pPlayer->helmetLives > 0) {
        AEGfxSetColorToMultiply(1.0f, 0.8f, 0.0f, 1.0f); // Gold

        // Dynamic Text: Shows number of shields
        sprintf_s(itemBuffer, "Shields: %d (Absorbs Hits)", pPlayer->helmetLives);
        AEGfxPrint(fontId, itemBuffer, textX, textY, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);

        textY -= 0.10f;
    }

    // 2. Check for Sneakers
    if (pPlayer->speedMultiplier > 1.0f) {
        AEGfxSetColorToMultiply(0.0f, 0.5f, 1.0f, 1.0f); // Blue

        // Dynamic Text: Shows current speed multiplier
        sprintf_s(itemBuffer, "Speed: %.1fx Boost", pPlayer->speedMultiplier);
        AEGfxPrint(fontId, itemBuffer, textX, textY, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);

        textY -= 0.10f;
    }

    // --- NEW: DRAW DEBUG STATS (Bottom-Left) ---
    if (isDebugMode) {
        float debugY = -0.45f;
        AEGfxSetColorToMultiply(0.0f, 1.0f, 0.0f, 1.0f); // Bright Green text

        sprintf_s(strBuffer, "POS: X:%.0f  Y:%.0f", pPlayer->position.x, pPlayer->position.y);
        AEGfxPrint(fontId, strBuffer, -0.95f, debugY, 0.8f, 1.0f, 1.0f, 1.0f, 1.0f);
        debugY -= 0.08f;

        sprintf_s(strBuffer, "METEOR SPEED: %.1f", meteorSpeed);
        AEGfxPrint(fontId, strBuffer, -0.95f, debugY, 0.8f, 1.0f, 1.0f, 1.0f, 1.0f);
        debugY -= 0.08f;

        sprintf_s(strBuffer, "FLY MODE (F): %s", isFlying ? "ON" : "OFF");
        AEGfxPrint(fontId, strBuffer, -0.95f, debugY, 0.8f, 1.0f, 1.0f, 1.0f, 1.0f);
        debugY -= 0.08f;

        sprintf_s(strBuffer, "SLOW-MO (SHIFT): %.1fx", timeScale);
        AEGfxPrint(fontId, strBuffer, -0.95f, debugY, 0.8f, 1.0f, 1.0f, 1.0f, 1.0f);
        debugY -= 0.08f;

        AEGfxPrint(fontId, "SPAWN: 1:Speed  2:Shield  3:Time", -0.95f, debugY, 0.8f, 1.0f, 1.0f, 1.0f, 1.0f);
        debugY -= 0.08f;

        AEGfxPrint(fontId, "NUKE: BACKSPACE", -0.95f, debugY, 0.8f, 1.0f, 1.0f, 1.0f, 1.0f);
    }
}

void UI_Unload()
{
    if (fontId >= 0) {
        AEGfxDestroyFont(fontId);
        fontId = -1;
    }
}