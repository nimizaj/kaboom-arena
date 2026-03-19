#include "UI.hpp"
#include <stdio.h>
#include "Main.hpp"

static s8 fontId = -1;
static char strBuffer[256];
static char itemBuffer[256]; // Separate buffer for items

extern GameModifiers activeMods;

void UI_Load()
{
    fontId = AEGfxCreateFont("Assets/buggy-font.ttf", 30);
}

void UI_Draw(Player* pPlayer, bool isDebugMode, bool isFlying, float timeScale, float meteorSpeed)
{
    if (fontId < 0 || !pPlayer) return;

	// Camara Reset for UI
    // Lock the camera to (0,0) so UI and overlays draw relative 
    // to the monitor, ignoring the player's world coordinates.
    AEGfxSetCamPosition(0.0f, 0.0f);

	// Damage Feedback Overlay (Red Flash)
    if (pPlayer->justTookDamage > 0)
    {
        // 1. Tell the engine to stop using the Camera for a moment
        AEGfxSetRenderMode(AE_GFX_RM_COLOR);
        AEGfxSetBlendMode(AE_GFX_BM_BLEND);

        // 2. Clear the Transform (Identity Matrix) 
        // This forces the mesh to use raw screen coordinates (-1 to 1)
        AEMtx33 identity;
        AEMtx33Identity(&identity);
        AEGfxSetTransform(identity.m);

        // 3. Set color (Red with 40% Alpha)
        AEGfxSetColorToAdd(1.0f, 0.0f, 0.0f, 0.4f);

        // 4. Draw a massive mesh. 
        // Since we are in "Raw Screen Space," a scale of 2.0f 
        // covers the entire monitor from edge to edge.
        AEMtx33 scale;
        AEMtx33Scale(&scale, 2.0f, 2.0f);
        AEGfxSetTransform(scale.m);

        AEGfxMeshDraw(pPlayer->pMeshStand, AE_GFX_MDM_TRIANGLES);

        // 5. Reset the color so it doesn't leak into other UI elements
        AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    }

	// UI and Debug Text
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    // Reset the additive color so the UI text doesn't turn red
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);

	// Main HUD (Lives, Score, Multiplier)
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f); // White

    sprintf_s(strBuffer, "Lives: %d   Score: %d   [Bonus: %.1fx]", pPlayer->lives, (int)pPlayer->score, activeMods.scoreMultiplier);
    AEGfxPrint(fontId, strBuffer, -0.95f, 0.90f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);

    // Power-up Tracker
    float textX = -0.10f; // Slightly left of center-right
    float textY = 0.80f;

    // 1. Helmet Buff
    if (pPlayer->helmetLives > 0) {
        AEGfxSetColorToMultiply(1.0f, 0.8f, 0.0f, 1.0f); // Gold

        sprintf_s(itemBuffer, "Shields: %d (Absorbs Hits)", pPlayer->helmetLives);
        AEGfxPrint(fontId, itemBuffer, textX, textY, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);

        textY -= 0.10f;
    }

    // 2. Speed Buff
    if (pPlayer->speedMultiplier > 1.0f) {
        AEGfxSetColorToMultiply(0.0f, 0.5f, 1.0f, 1.0f); // Blue

        sprintf_s(itemBuffer, "Speed: %.1fx Boost", pPlayer->speedMultiplier);
        AEGfxPrint(fontId, itemBuffer, textX, textY, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);

        textY -= 0.10f;
    }

	// Debug Overlay (Position, Meteor Speed, Modifiers)
    if (isDebugMode) {
        float debugY = -0.45f;
        AEGfxSetColorToMultiply(0.0f, 1.0f, 0.0f, 1.0f); // Bright Green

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