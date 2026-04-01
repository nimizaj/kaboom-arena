// ============================================================
// path: BEAN/BEAN/Modifiers.cpp
// ============================================================
#include "Modifiers.hpp"
#include "Main.hpp"
#include "AEEngine.h"
#include "SFX.hpp"
#include "Utils.hpp"
#include <stdio.h>

// --- Scrolling Constants (Matched to your HowToPlay style) ---
const float SCROLL_SPEED = 0.05f;
const float MAX_SCROLL_VAL = 1.0f;
const float ROW_SPACING_WORLD = 120.0f;
const float LIST_START_Y_WORLD = 250.0f;

// --- Scrollbar Visuals ---
const float SCROLLBAR_X = 770.0f;
const float TRACK_HEIGHT = 600.0f;
const float THUMB_HEIGHT = 80.0f;
const float THUMB_TRAVEL = 500.0f;

struct ModifierUI {
    const char* name;
    const char* desc;
    bool* flag;
    float multiplier;
};

static s8 modFont = -1;
static s8 descFont = -1;
static AEGfxVertexList* whiteMesh = nullptr;
static float scrollAmount = 0.0f; // 0.0 to 1.0

static ModifierUI modList[] = {
    { "Moon Gravity", "Lowers gravity for slower and higher jumps.", &activeMods.moonGravity, 0.5f },
    { "Invisibility", "Hammy is invisible.", &activeMods.shadowHamster, 0.5f },
    { "Fragile", "You only have 1 Life.", &activeMods.fragile, 1.0f },
    { "Slow Mode", "Movement speed is reduced.", &activeMods.slowMode, 0.5f },
    { "No Dash", "Dashing ability is disabled.", &activeMods.noDash, 0.5f },
    { "Chonk Mode", "Larger Hammy and harder to move.", &activeMods.chonkMode, 0.5f },
    { "Armageddon", "Hazards ramp faster and spawn more aggressively.", &activeMods.armageddon, 1.0f },
    { "Item Drought", "Power-ups disabled.", &activeMods.itemDrought, 1.0f },
    { "Heavyweight", "Hammy falls faster, higher gravity.", &activeMods.heavyweight, 0.5f }
};
static const int numMods = sizeof(modList) / sizeof(ModifierUI);

void Modifiers_Load()
{
    modFont = AEGfxCreateFont("Assets/buggy-font.ttf", 30);
    descFont = AEGfxCreateFont("Assets/buggy-font.ttf", 18);

    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f,
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    whiteMesh = AEGfxMeshEnd();

    scrollAmount = 0.0f;
}

void Modifiers_Update()
{
    // Derive score multiplier directly from the modifier table so UI and gameplay stay in sync.
    activeMods.scoreMultiplier = 1.0f;
    for (int i = 0; i < numMods; ++i) {
        if (*modList[i].flag) {
            activeMods.scoreMultiplier += modList[i].multiplier;
        }
    }

    // 1. SCROLLING LOGIC
    s32 scrollDelta = 0;
    AEInputMouseWheelDelta(&scrollDelta);
    if (scrollDelta != 0) {
        scrollAmount -= (float)scrollDelta * SCROLL_SPEED;
    }

    if (scrollAmount < 0.0f) scrollAmount = 0.0f;
    if (scrollAmount > MAX_SCROLL_VAL) scrollAmount = MAX_SCROLL_VAL;

    // 2. MOUSE CLICK LOGIC
    if (AEInputCheckTriggered(AEVK_LBUTTON)) {
        AEVec2 mouse = GetCursorPosition();
        float scrollWorldOffset = scrollAmount * 400.0f;

        for (int i = 0; i < numMods; i++) {
            float currentY = LIST_START_Y_WORLD - (i * ROW_SPACING_WORLD) + scrollWorldOffset;

            // ON Box
            if (mouse.x > 275.0f && mouse.x < 425.0f &&
                mouse.y > currentY - 20.0f && mouse.y < currentY + 60.0f) {
                *modList[i].flag = true;
                SFX_Play(SFX_HOVER);
            }

            // OFF Box
            if (mouse.x > 425.0f && mouse.x < 575.0f &&
                mouse.y > currentY - 20.0f && mouse.y < currentY + 60.0f) {
                *modList[i].flag = false;
                SFX_Play(SFX_HOVER);
            }
        }
    }

    if (AEInputCheckTriggered(AEVK_RETURN)) nextState = GS_PLAYING;
    if (AEInputCheckTriggered(AEVK_ESCAPE)) nextState = GS_MENU;
}

void Modifiers_Draw()
{
    AEGfxSetBackgroundColor(0.1f, 0.1f, 0.2f);
    PrintText(modFont, "CHALLENGE MODIFIERS", -0.4f, 0.85f, 0.4f, 0.4f, 0.4f);

    float scrollOffset = scrollAmount * 400.0f;

    for (int i = 0; i < numMods; i++) {
        float currentY = LIST_START_Y_WORLD - (i * ROW_SPACING_WORLD) + scrollOffset;
        float currentYnew = currentY / 450.0f;

        if (currentYnew > 0.6f || currentYnew < -0.6f) continue;

        bool active = *(modList[i].flag);

        PrintText(modFont, modList[i].name, -0.8f, currentYnew + 0.05f, 0.4f, 0.4f, 0.4f);
        PrintText(descFont, modList[i].desc, -0.8f, currentYnew - 0.04f, 0.4f, 0.4f, 0.4f);

        AEGfxSetRenderMode(AE_GFX_RM_COLOR);

        // ON box
        if (active) AEGfxSetColorToMultiply(0.0f, 0.8f, 0.0f, 1.0f);
        else        AEGfxSetColorToMultiply(0.8f, 0.0f, 0.0f, 1.0f);
        DrawMesh(whiteMesh, { 350.0f, currentY + 20.0f }, 150.0f, 80.0f);

        // OFF box
        if (!active) AEGfxSetColorToMultiply(0.0f, 0.8f, 0.0f, 1.0f);
        else         AEGfxSetColorToMultiply(0.8f, 0.0f, 0.0f, 1.0f);
        DrawMesh(whiteMesh, { 500.0f, currentY + 20.0f }, 150.0f, 80.0f);

        AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
        AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
        PrintText(modFont, "ON", 0.4f, currentYnew);
        PrintText(modFont, "OFF", 0.58f, currentYnew);
    }

    // --- Scrollbar ---
    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    AEGfxSetColorToMultiply(0.15f, 0.15f, 0.2f, 0.8f);
    DrawMesh(whiteMesh, { SCROLLBAR_X, 0.0f }, 12.0f, TRACK_HEIGHT);

    float thumbY = 250.0f - (scrollAmount * THUMB_TRAVEL);
    AEGfxSetColorToMultiply(0.95f, 0.45f, 0.87f, 1.0f);
    DrawMesh(whiteMesh, { SCROLLBAR_X, thumbY }, 12.0f, THUMB_HEIGHT);

    // --- Centered Multiplier Footer ---
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);

    char buf[64];
    sprintf_s(buf, "Total Multiplier: %.1fx", activeMods.scoreMultiplier);
    PrintText(modFont, buf, -0.43f, -0.85f, 0.4f, 0.4f, 0.4f);
}

void Modifiers_Free()
{
    if (whiteMesh) {
        AEGfxMeshFree(whiteMesh);
        whiteMesh = nullptr;
    }
    if (modFont >= 0) AEGfxDestroyFont(modFont);
    if (descFont >= 0) AEGfxDestroyFont(descFont);
}