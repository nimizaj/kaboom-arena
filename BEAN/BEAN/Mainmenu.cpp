#include <crtdbg.h> 
#include "AEEngine.h"
#include "AEInput.h"
#include "AEGraphics.h"
#include "Utils.hpp"
#include "Main.hpp"
#include "SFX.hpp"
#include "Mainmenu.hpp"

// ========================================================
//                 GLOBAL UI CONSTANTS
// ========================================================

// --- Colors (Dark Blue) ---
const float BG_R = 0.1f, BG_G = 0.1f, BG_B = 0.2f;

// --- Fonts ---
const int FONT_SIZE_BODY = 20;       // --- CHANGED: Was 23, now 20 for better fit ---
const int FONT_SIZE_TITLE = 70;
const float TEXT_Y_ADJUST = -0.025f;

// --- Button Positions (Y-Axis) ---
const float START_BTN_Y = 100.0f;
const float HTP_BTN_Y = 0.0f;
const float SETTINGS_BTN_Y = -100.0f;

// --- Text Layout (X/Y Offsets) ---
const float TITLE_TEXT_X = -0.53f;
const float TITLE_TEXT_Y = 0.45f;

// --- ADJUSTED: X-offsets shifted slightly for the smaller font size ---
const float PLAY_TEXT_X = -0.045f;
const float HTP_TEXT_X = -0.135f;
const float SETTINGS_TEXT_X = -0.095f;

// --- Global Variables ---
extern GameState currentState;
extern GameState nextState;
extern GameState prevState;
extern int gGameRunning;

static s8 gFont = -1;
static s8 titleFont = -1;

static bool prevStartHover = false;
static bool prevHowToPlayHover = false;
static bool prevSettingsHover = false;

static AEGfxVertexList* normalButton = nullptr;
static AEGfxVertexList* hoverButton = nullptr;

static AEVec2 startButtonPos;
static AEVec2 howToPlayButtonPos;
static AEVec2 settingsButtonPos;

void MainMenu_Load() {
    normalButton = sqrMesh(normalCol);
    hoverButton = sqrMesh(hoverCol);

    gFont = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_BODY);
    titleFont = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_TITLE);

    if (!normalButton || !hoverButton || gFont < 0) {
        gGameRunning = 0;
    }

    startButtonPos = { 0, START_BTN_Y };
    howToPlayButtonPos = { 0, HTP_BTN_Y };
    settingsButtonPos = { 0, SETTINGS_BTN_Y };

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

    if (AEInputCheckTriggered(AEVK_LBUTTON)) {
        prevState = GS_MENU;
        if (startHover) {
            nextState = GS_MODIFIERS;
            SFX_Play(SFX_HOVER);
        }
        else if (howToPlayHover) nextState = GS_HOWTOPLAY;
        else if (settingsHover) nextState = GS_SETTINGS;
    }
}

void MainMenu_Draw() {
    AEGfxSetBackgroundColor(BG_R, BG_G, BG_B);

    if (titleFont >= 0) {
        AEGfxPrint(titleFont, "KABOOM ARENA", TITLE_TEXT_X, TITLE_TEXT_Y, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
        AEGfxTextureSet(nullptr, 0, 0);
    }

    AEVec2 cursor = GetCursorPosition();

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    DrawButton(normalButton, hoverButton, startButtonPos, IsHover(cursor, startButtonPos));
    DrawButton(normalButton, hoverButton, howToPlayButtonPos, IsHover(cursor, howToPlayButtonPos));
    DrawButton(normalButton, hoverButton, settingsButtonPos, IsHover(cursor, settingsButtonPos));

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    PrintText(gFont, "Play", PLAY_TEXT_X, (startButtonPos.y / 450.0f) + TEXT_Y_ADJUST);
    PrintText(gFont, "How To Play", HTP_TEXT_X, (howToPlayButtonPos.y / 450.0f) + TEXT_Y_ADJUST);
    PrintText(gFont, "Settings", SETTINGS_TEXT_X, (settingsButtonPos.y / 450.0f) + TEXT_Y_ADJUST);

    AEGfxTextureSet(nullptr, 0, 0);
}

void MainMenu_Free() {
    if (normalButton) AEGfxMeshFree(normalButton);
    if (hoverButton) AEGfxMeshFree(hoverButton);
    if (gFont >= 0) AEGfxDestroyFont(gFont);
    if (titleFont >= 0) AEGfxDestroyFont(titleFont);
}