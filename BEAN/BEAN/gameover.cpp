#include "Gameover.hpp"
#include "AEEngine.h"
#include "Main.hpp"   
#include "Utils.hpp"  
#include "Player.hpp"
#include "SFX.hpp"
#include <stdio.h>

extern Player hamster;
static char scoreBuffer[50];

// ========================================================
//                 GLOBAL UI CONSTANTS
// ========================================================

// --- Screen & Math ---
const float SCREEN_HALF_W = 800.0f;
const float SCREEN_HALF_H = 450.0f;

// --- Colors (Cyan Background matched to Main Menu) ---
const float BG_R = 0.18f, BG_G = 0.97f, BG_B = 1.0f;

// --- Fonts ---
const int FONT_SIZE_BODY = 23;
const int FONT_SIZE_TITLE = 70;
const float TEXT_Y_ADJUST = -0.025f;

// --- Layout Offsets ---
const float TITLE_X = -0.35f;
const float TITLE_Y = 0.45f;
const float SCORE_X = -0.32f; // Adjusted for perfect centering
const float SCORE_Y = 0.25f;

// --- Button Settings ---
const float RESTART_BTN_Y = -50.0f;
const float MENU_BTN_Y = -150.0f;
const float RESTART_TEXT_X = -0.09f;
const float MENU_TEXT_X = -0.06f;

// ========================================================
//                 INTERNAL VARIABLES
// ========================================================

static AEGfxVertexList* normalButton = nullptr;
static AEGfxVertexList* hoverButton = nullptr;

static s8 fontTitle = -1;
static s8 fontButton = -1;

static AEVec2 restartBtnPos;
static AEVec2 menuBtnPos;

static bool prevHoverRestart = false;
static bool prevHoverMenu = false;

// ---------------------------------------------------------------------------
// Function: Gameover_Load
// ---------------------------------------------------------------------------
void Gameover_Load()
{
    normalButton = sqrMesh(normalCol);
    hoverButton = sqrMesh(hoverCol);

    fontTitle = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_TITLE);
    fontButton = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_BODY);
}

// ---------------------------------------------------------------------------
// Function: Gameover_Init
// ---------------------------------------------------------------------------
void Gameover_Init()
{
    restartBtnPos = { 0.0f, RESTART_BTN_Y };
    menuBtnPos = { 0.0f, MENU_BTN_Y };

    prevHoverRestart = false;
    prevHoverMenu = false;
}

// ---------------------------------------------------------------------------
// Function: Gameover_Update
// ---------------------------------------------------------------------------
void Gameover_Update()
{
    AEVec2 cursor = GetCursorPosition();

    bool hoverRestart = IsHover(cursor, restartBtnPos);
    bool hoverMenu = IsHover(cursor, menuBtnPos);

    if (hoverRestart && !prevHoverRestart) SFX_Play(SFX_HOVER);
    if (hoverMenu && !prevHoverMenu) SFX_Play(SFX_HOVER);

    prevHoverRestart = hoverRestart;
    prevHoverMenu = hoverMenu;

    if (AEInputCheckTriggered(AEVK_LBUTTON))
    {
        if (hoverRestart) {
            SFX_Play(SFX_HOVER);
            nextState = GS_RESTART;
        }
        else if (hoverMenu) {
            SFX_Play(SFX_HOVER);
            nextState = GS_MENU;
        }
    }
}

// ---------------------------------------------------------------------------
// Function: Gameover_Draw
// ---------------------------------------------------------------------------
void Gameover_Draw()
{
    // 1. Clear Background
    AEGfxSetBackgroundColor(BG_R, BG_G, BG_B);

    // 2. Forced State Reset
    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    AEGfxTextureSet(nullptr, 0, 0);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    AEVec2 cursor = GetCursorPosition();
    bool hoverRestart = IsHover(cursor, restartBtnPos);
    bool hoverMenu = IsHover(cursor, menuBtnPos);

    // 3. Draw Shapes First
    DrawButton(normalButton, hoverButton, restartBtnPos, hoverRestart);
    DrawButton(normalButton, hoverButton, menuBtnPos, hoverMenu);

    // 4. Switch to Text Mode
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);

    if (fontTitle >= 0) {
        PrintText(fontTitle, "GAME OVER", TITLE_X, TITLE_Y);
    }

    if (fontButton >= 0) {
        sprintf_s(scoreBuffer, "Final Score: %d", (int)hamster.score);
        PrintText(fontButton, scoreBuffer, SCORE_X, SCORE_Y);
    }

    // 5. Draw Labels
    float restartTextY = (restartBtnPos.y / SCREEN_HALF_H) + TEXT_Y_ADJUST;
    float menuTextY = (menuBtnPos.y / SCREEN_HALF_H) + TEXT_Y_ADJUST;

    PrintText(fontButton, "Restart", RESTART_TEXT_X, restartTextY);
    PrintText(fontButton, "Menu", MENU_TEXT_X, menuTextY);

    // Cleanup
    AEGfxTextureSet(nullptr, 0, 0);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
}

void Gameover_Free() {}

void Gameover_Unload()
{
    if (normalButton) AEGfxMeshFree(normalButton);
    if (hoverButton) AEGfxMeshFree(hoverButton);

    if (fontTitle >= 0)  AEGfxDestroyFont(fontTitle);
    if (fontButton >= 0) AEGfxDestroyFont(fontButton);
}