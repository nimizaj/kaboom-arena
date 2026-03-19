#include "Modifiers.hpp"
#include "Main.hpp"
#include "AEEngine.h"
#include "SFX.hpp"
#include <stdio.h>

static s8 modFont = -1;
static char textBuffer[256];

void Modifiers_Load() {
    modFont = AEGfxCreateFont("Assets/buggy-font.ttf", 35);
}

void Modifiers_Update() {
    // Toggle Modifiers (1-9)
    if (AEInputCheckTriggered(AEVK_1)) { activeMods.moonGravity = !activeMods.moonGravity; SFX_Play(SFX_HOVER); }
    if (AEInputCheckTriggered(AEVK_2)) { activeMods.shadowHamster = !activeMods.shadowHamster; SFX_Play(SFX_HOVER); }
    if (AEInputCheckTriggered(AEVK_3)) { activeMods.fragile = !activeMods.fragile; SFX_Play(SFX_HOVER); }
    if (AEInputCheckTriggered(AEVK_4)) { activeMods.slowMode = !activeMods.slowMode; SFX_Play(SFX_HOVER); }
    if (AEInputCheckTriggered(AEVK_5)) { activeMods.noDash = !activeMods.noDash; SFX_Play(SFX_HOVER); }
    if (AEInputCheckTriggered(AEVK_6)) { activeMods.chonkMode = !activeMods.chonkMode; SFX_Play(SFX_HOVER); }
    if (AEInputCheckTriggered(AEVK_7)) { activeMods.armageddon = !activeMods.armageddon; SFX_Play(SFX_HOVER); }
    if (AEInputCheckTriggered(AEVK_8)) { activeMods.itemDrought = !activeMods.itemDrought; SFX_Play(SFX_HOVER); }
    if (AEInputCheckTriggered(AEVK_9)) { activeMods.heavyweight = !activeMods.heavyweight; SFX_Play(SFX_HOVER); }

    // Multiplier Math
    activeMods.scoreMultiplier = 1.0f;
    if (activeMods.moonGravity) activeMods.scoreMultiplier += 0.5f;
    if (activeMods.shadowHamster) activeMods.scoreMultiplier += 0.5f;
    if (activeMods.fragile) activeMods.scoreMultiplier += 1.0f;
    if (activeMods.slowMode) activeMods.scoreMultiplier += 0.5f;
    if (activeMods.noDash) activeMods.scoreMultiplier += 0.5f;
    if (activeMods.chonkMode) activeMods.scoreMultiplier += 0.5f;
    if (activeMods.armageddon) activeMods.scoreMultiplier += 1.0f;
    if (activeMods.itemDrought) activeMods.scoreMultiplier += 1.0f;
    if (activeMods.heavyweight) activeMods.scoreMultiplier += 0.5f;

    if (AEInputCheckTriggered(AEVK_RETURN)) nextState = GS_PLAYING;
    if (AEInputCheckTriggered(AEVK_ESCAPE)) nextState = GS_MENU;
}

void Modifiers_Draw() {
    AEGfxSetBackgroundColor(0.1f, 0.1f, 0.2f);
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    // Header remains large and centered
    AEGfxPrint(modFont, "--- CHALLENGE MODIFIERS ---", -0.55f, 0.80f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f);

    float startY = 0.5f;
    float spacing = 0.15f;

    // --- LAYOUT FIXES ---
    // Pushed the columns further apart so they don't overlap
    float col1 = -0.90f; // Pushed further left
    float col2 = 0.10f;  // Pushed further right

    // Scaled the list text down to 80% so it fits beautifully on one line
    float textSize = 0.8f;

    // --- COLUMN 1 ---
    sprintf_s(textBuffer, "[1] Moon Gravity: %s", activeMods.moonGravity ? "ON" : "OFF");
    AEGfxPrint(modFont, textBuffer, col1, startY, textSize, 1.0f, 1.0f, 1.0f, 1.0f);

    sprintf_s(textBuffer, "[2] Shadow Hamster: %s", activeMods.shadowHamster ? "ON" : "OFF");
    AEGfxPrint(modFont, textBuffer, col1, startY - spacing, textSize, 1.0f, 1.0f, 1.0f, 1.0f);

    sprintf_s(textBuffer, "[3] Fragile (1 Life): %s", activeMods.fragile ? "ON" : "OFF");
    AEGfxPrint(modFont, textBuffer, col1, startY - (spacing * 2), textSize, 1.0f, 1.0f, 1.0f, 1.0f);

    sprintf_s(textBuffer, "[4] Slow Mode: %s", activeMods.slowMode ? "ON" : "OFF");
    AEGfxPrint(modFont, textBuffer, col1, startY - (spacing * 3), textSize, 1.0f, 1.0f, 1.0f, 1.0f);

    sprintf_s(textBuffer, "[5] No Dash: %s", activeMods.noDash ? "ON" : "OFF");
    AEGfxPrint(modFont, textBuffer, col1, startY - (spacing * 4), textSize, 1.0f, 1.0f, 1.0f, 1.0f);

    // --- COLUMN 2 ---
    sprintf_s(textBuffer, "[6] Chonk Mode: %s", activeMods.chonkMode ? "ON" : "OFF");
    AEGfxPrint(modFont, textBuffer, col2, startY, textSize, 1.0f, 1.0f, 1.0f, 1.0f);

    sprintf_s(textBuffer, "[7] Armageddon: %s", activeMods.armageddon ? "ON" : "OFF");
    AEGfxPrint(modFont, textBuffer, col2, startY - spacing, textSize, 1.0f, 1.0f, 1.0f, 1.0f);

    sprintf_s(textBuffer, "[8] Item Drought: %s", activeMods.itemDrought ? "ON" : "OFF");
    AEGfxPrint(modFont, textBuffer, col2, startY - (spacing * 2), textSize, 1.0f, 1.0f, 1.0f, 1.0f);

    sprintf_s(textBuffer, "[9] Heavyweight: %s", activeMods.heavyweight ? "ON" : "OFF");
    AEGfxPrint(modFont, textBuffer, col2, startY - (spacing * 3), textSize, 1.0f, 1.0f, 1.0f, 1.0f);

    // --- FOOTER ---
    AEGfxSetColorToMultiply(0.0f, 1.0f, 0.0f, 1.0f);
    sprintf_s(textBuffer, "Total Score Multiplier: %.1fx", activeMods.scoreMultiplier);
    AEGfxPrint(modFont, textBuffer, -0.4f, -0.50f, 0.9f, 1.0f, 1.0f, 1.0f, 1.0f);

    AEGfxPrint(modFont, "Press [ENTER] to Start  |  [ESC] to Cancel", -0.75f, -0.7f, 0.85f, 0.8f, 0.8f, 0.8f, 1.0f);
}

void Modifiers_Free() {
    if (modFont >= 0) AEGfxDestroyFont(modFont);
}