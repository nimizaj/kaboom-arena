#include <crtdbg.h> // To check for memory leaks
#include "AEEngine.h"
#include "AEInput.h"
#include "AEGraphics.h"
#include "Utils.hpp"
#include "Main.hpp"
#include "SFX.hpp"
#include "Mainmenu.hpp"

// UI layout constants
const float titleTextY = 0.45f;
const float playTextY = 0.20f;  
const float htpTextY = -0.025f;
const float settingsTextY = -0.25f;

// --- Global Variables ---
extern GameState currentState;
extern GameState nextState;
extern GameState prevState;
extern int gGameRunning;

static s8 gFont = -1;
static s8 titleFont = -1;

// Hover state tracking
static bool prevStartHover = false;
static bool prevHowToPlayHover = false;
static bool prevSettingsHover = false;

// Meshes (pointers to shapes drawn)
static AEGfxVertexList* normalButton = nullptr;
static AEGfxVertexList* hoverButton = nullptr;

// Size and positionings for buttons
static AEVec2 startButtonPos;
static AEVec2 howToPlayButtonPos;
static AEVec2 settingsButtonPos;

// --- Lifecycle Functions ---
void MainMenu_Load() {
    normalButton = sqrMesh(normalCol);
    hoverButton = sqrMesh(hoverCol);

    gFont = AEGfxCreateFont("Assets/buggy-font.ttf", 23);
    titleFont = AEGfxCreateFont("Assets/buggy-font.ttf", 70);

    if (!normalButton || !hoverButton || gFont < 0) {
        printf("Failed to create mesh");
        gGameRunning = 0;
    }

    startButtonPos = { 0, 100.f };
    howToPlayButtonPos = { 0, 0.f };
    settingsButtonPos = { 0, -100.f };

    prevStartHover = false;
    prevHowToPlayHover = false;
    prevSettingsHover = false;
}

void MainMenu_Update() {
    AEVec2 cursor = GetCursorPosition();

    bool startHover = IsHover(cursor, startButtonPos);
    bool howToPlayHover = IsHover(cursor, howToPlayButtonPos);
    bool settingsHover = IsHover(cursor, settingsButtonPos);

    if (startHover && !prevStartHover) SFX_Play(SFX_HOVER);
    
    if (howToPlayHover && !prevHowToPlayHover) SFX_Play(SFX_HOVER);

    if (settingsHover && !prevSettingsHover) SFX_Play(SFX_HOVER);

    prevStartHover = startHover;
    prevHowToPlayHover = howToPlayHover;
    prevSettingsHover = settingsHover;

    bool leftClick = AEInputCheckTriggered(AEVK_LBUTTON);
    if (leftClick) {
        prevState = GS_MENU;
        if (startHover) {
            // --- CHANGED: Go to Modifiers screen first! ---
            nextState = GS_MODIFIERS;
            SFX_Play(SFX_HOVER); // Play a click sound if you have one
        }
        else if (howToPlayHover) nextState = GS_HOWTOPLAY;
        else if (settingsHover) nextState = GS_SETTINGS;
    }
}

void MainMenu_Draw() {
    AEGfxSetBackgroundColor(0.18f, 0.97f, 1.f);

    if (titleFont >= 0) {
        const char* title = "KABOOM ARENA";
        AEGfxPrint(titleFont, title, -0.53f, 0.45f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
    }

    AEVec2 cursor = GetCursorPosition();

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    DrawButton(normalButton, hoverButton, startButtonPos, IsHover(cursor, startButtonPos));
    DrawButton(normalButton, hoverButton, howToPlayButtonPos, IsHover(cursor, howToPlayButtonPos));
    DrawButton(normalButton, hoverButton, settingsButtonPos, IsHover(cursor, settingsButtonPos));

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    PrintText(gFont, "Play", -0.05f, playTextY);
    PrintText(gFont, "How To Play", -0.155f, htpTextY);
    PrintText(gFont, "Settings", -0.114f, settingsTextY);
}

void MainMenu_Free() {
    if (normalButton) AEGfxMeshFree(normalButton);
    if (hoverButton) AEGfxMeshFree(hoverButton);

    if (gFont >= 0) AEGfxDestroyFont(gFont);
    if (titleFont >= 0) AEGfxDestroyFont(titleFont);
}