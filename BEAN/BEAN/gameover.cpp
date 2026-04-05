#include "Gameover.hpp"
#include "AEEngine.h"
#include "Main.hpp"
#include "Utils.hpp"
#include "Player.hpp"
#include "SFX.hpp"
#include "Leaderboard.hpp"
#include "Camera.hpp"
#include <stdio.h>
#include <string>
#include <vector>

extern Player hamster;
static char scoreBuffer[50];

// ========================================================
//                 GLOBAL UI CONSTANTS
// ========================================================
const float SCREEN_HALF_W = 800.0f;
const float SCREEN_HALF_H = 450.0f;
const float BG_R = 0.1f, BG_G = 0.1f, BG_B = 0.2f;

const int FONT_SIZE_BODY = 23;
static int FONT_SIZE_SUB = 13;
const int FONT_SIZE_TITLE = 70;
const float TEXT_Y_ADJUST = -0.025f;

const float TITLE_X = -0.38f;
const float TITLE_Y = 0.45f;
const float SCORE_X = -0.20f;
const float SCORE_Y = 0.25f;

const float ENTRY_PROMPT_Y = 0.12f;
const float NAME_DISPLAY_Y = 0.05f;
const float SUB_DISPLAY_Y = -0.02f;
const float LEADERBOARD_TITLE_Y = 0.16f;
const float LEADERBOARD_START_Y = 0.08f;
const float ROW_SPACING = 0.06f;

const float ENTRY_PROMPT_X = -0.18f;
const float NAME_DISPLAY_X = -0.08f;
const float SUB_DISPLAY_X = -0.32f;
const float LEADERBOARD_TITLE_X = -0.20f;
const float LEADERBOARD_ROW_X = -0.25f;

const float RESTART_BTN_Y = -230.0f;
const float MENU_BTN_Y = -330.0f;
const float RESTART_TEXT_X = -0.095f;
const float MENU_TEXT_X = -0.05f;

const float GOLD_R = 1.0f;
const float GOLD_G = 0.85f;
const float GOLD_B = 0.0f;

// ========================================================
//                 INTERNAL VARIABLES
// ========================================================
static AEGfxVertexList* normalButton = nullptr;
static AEGfxVertexList* hoverButton = nullptr;

static s8 fontTitle = -1;
static s8 fontButton = -1;
static s8 fontSub = -1;

static AEVec2 restartBtnPos;
static AEVec2 menuBtnPos;

static bool prevHoverRestart = false;
static bool prevHoverMenu = false;

static std::string playerName = "";
static const int MAX_NAME_LENGTH = 10;
static bool scoreSaved = false;
static std::vector<LeaderboardEntry> cachedScores;

// The ONLY blink timer for the whole file
static float blinkTimer = 0.0f;

// ---------------------------------------------------------------------------
void HandleNameInput() {
    for (int i = AEVK_A; i <= AEVK_Z; ++i) {
        if (AEInputCheckTriggered(static_cast<u8>(i)) && playerName.length() < MAX_NAME_LENGTH) {
            playerName += (char)('A' + (i - AEVK_A));
        }
    }
    if (AEInputCheckTriggered(AEVK_BACK) && !playerName.empty()) {
        playerName.pop_back();
    }
    if (AEInputCheckTriggered(AEVK_RETURN) && !playerName.empty() && !scoreSaved) {
        SaveScore(playerName, (int)hamster.score);
        cachedScores = LoadLeaderboard();
        scoreSaved = true;

        bool madeIt = false;
        for (int i = 0; i < (int)cachedScores.size() && i < 5; ++i) {
            if (cachedScores[i].name == playerName && (int)cachedScores[i].score == (int)hamster.score) {
                madeIt = true;
                break;
            }
        }
        if (madeIt) SFX_Play(SFX_WIN);
        else SFX_Play(SFX_DEATH);
    }
}

void Gameover_Load() {
    normalButton = sqrMesh(normalCol);
    hoverButton = sqrMesh(hoverCol);
    fontTitle = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_TITLE);
    fontButton = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_BODY);
    fontSub = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_SUB);
}

void Gameover_Init() {
    Camera_SetPosition(0.0f, 0.0f);

    playerName = "";
    scoreSaved = false;
    blinkTimer = 0.0f;
    cachedScores.clear();
    restartBtnPos = { 0.0f, RESTART_BTN_Y };
    menuBtnPos = { 0.0f, MENU_BTN_Y };
    prevHoverRestart = false;
    prevHoverMenu = false;
    SFX_Play(SFX_DEATH);
}

void Gameover_Update() {
    // 1. Update the blink timer based on real time
    extern float g_dt;
    blinkTimer += g_dt;
    if (blinkTimer > 1.0f) blinkTimer -= 1.0f;

    if (!scoreSaved) {
        HandleNameInput();
    }

    AEVec2 cursor = GetCursorPosition();
    bool hoverRestart = IsHover(cursor, restartBtnPos);
    bool hoverMenu = IsHover(cursor, menuBtnPos);

    if (hoverRestart && !prevHoverRestart) SFX_Play(SFX_HOVER);
    if (hoverMenu && !prevHoverMenu) SFX_Play(SFX_HOVER);

    prevHoverRestart = hoverRestart;
    prevHoverMenu = hoverMenu;

    if (AEInputCheckTriggered(AEVK_LBUTTON)) {
        if (hoverRestart) nextState = GS_RESTART;
        else if (hoverMenu) nextState = GS_MENU;
    }
}

void Gameover_Draw() {
    // Draw UI Shapes
    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    AEGfxTextureSet(nullptr, 0, 0);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    AEVec2 cursor = GetCursorPosition();
    DrawButton(normalButton, hoverButton, restartBtnPos, IsHover(cursor, restartBtnPos));
    DrawButton(normalButton, hoverButton, menuBtnPos, IsHover(cursor, menuBtnPos));

    // Draw Text
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);

    if (fontTitle >= 0) PrintText(fontTitle, "GAME OVER", TITLE_X, TITLE_Y);

    if (fontButton >= 0) {
        sprintf_s(scoreBuffer, "Final Score: %d", (int)hamster.score);
        PrintText(fontButton, scoreBuffer, SCORE_X, SCORE_Y, 0.7f, 0.0f, 0.0f);
    }

    if (!scoreSaved) {
        // --- Name Entry Phase ---
        PrintText(fontButton, "PLAYER NAME:", ENTRY_PROMPT_X, ENTRY_PROMPT_Y, 0, 0, 0);
        std::string displayString = playerName;
        if (blinkTimer < 0.5f) displayString += "_";
        PrintText(fontButton, displayString.c_str(), NAME_DISPLAY_X, NAME_DISPLAY_Y, 0, 0, 0);
        PrintText(fontSub, "Key in your name and Press Enter to Submit!", SUB_DISPLAY_X, SUB_DISPLAY_Y, 0, 0, 0, 0.5f);
    }
    else {
        // --- Leaderboard Phase ---
        PrintText(fontButton, "ARENA LEGENDS:", LEADERBOARD_TITLE_X, LEADERBOARD_TITLE_Y, 0, 0, 0);

        bool playerInTop5 = false;
        int playerActualIndex = -1;

        // 1. First, find where the player actually ranked in the whole list
        for (int i = 0; i < (int)cachedScores.size(); ++i) {
            if (cachedScores[i].name == playerName && (int)cachedScores[i].score == (int)hamster.score) {
                playerActualIndex = i;
                break;
            }
        }

        // 2. Draw the Top 5
        for (size_t i = 0; i < cachedScores.size() && i < 5; ++i) {
            char row[64];
            sprintf_s(row, "%d. %s ... %d", (int)(i + 1), cachedScores[i].name.c_str(), (int)cachedScores[i].score);

            bool isNewEntry = ((int)i == playerActualIndex);
            if (isNewEntry) playerInTop5 = true;

            if (isNewEntry) {
                // BLINK GOLD if they made the Top 5
                if (blinkTimer < 0.5f) {
                    PrintText(fontButton, row, LEADERBOARD_ROW_X, LEADERBOARD_START_Y - (i * ROW_SPACING), GOLD_R, GOLD_G, GOLD_B);
                }
                else {
                    PrintText(fontButton, row, LEADERBOARD_ROW_X, LEADERBOARD_START_Y - (i * ROW_SPACING), 0, 0, 0);
                }
            }
            else {
                PrintText(fontButton, row, LEADERBOARD_ROW_X, LEADERBOARD_START_Y - (i * ROW_SPACING), 0, 0, 0);
            }
        }

        // If the player is NOT in the Top 5, show their rank at the bottom
        if (!playerInTop5 && playerActualIndex != -1) {
            PrintText(fontButton, "  -----------------", LEADERBOARD_ROW_X, LEADERBOARD_START_Y - (5.2f * ROW_SPACING), 0, 0, 0);

            // Draw player's actual rank (Blinking)
            char row[64];
            sprintf_s(row, "%d. %s ... %d", playerActualIndex + 1, cachedScores[playerActualIndex].name.c_str(), (int)cachedScores[playerActualIndex].score);

            if (blinkTimer < 0.5f) {
                PrintText(fontButton, row, LEADERBOARD_ROW_X, LEADERBOARD_START_Y - (6.2f * ROW_SPACING));
            }
            else {
                PrintText(fontButton, row, LEADERBOARD_ROW_X, LEADERBOARD_START_Y - (6.2f * ROW_SPACING), 0, 0, 0);
            }
        }
    }

    // Draw Buttons in Black
    AEGfxSetColorToMultiply(0.0f, 0.0f, 0.0f, 1.0f);
    float restartTextY = (restartBtnPos.y / SCREEN_HALF_H) + TEXT_Y_ADJUST;
    float menuTextY = (menuBtnPos.y / SCREEN_HALF_H) + TEXT_Y_ADJUST;
    PrintText(fontButton, "Restart", RESTART_TEXT_X, restartTextY, 1.0f, 1.0f, 1.0f);
    PrintText(fontButton, "Menu", MENU_TEXT_X, menuTextY, 1.0f, 1.0f, 1.0f);

    // Final Cleanup
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
}

void Gameover_Free() {}
void Gameover_Unload() {
    if (normalButton) AEGfxMeshFree(normalButton);
    if (hoverButton) AEGfxMeshFree(hoverButton);
    if (fontTitle >= 0)  AEGfxDestroyFont(fontTitle);
    if (fontButton >= 0) AEGfxDestroyFont(fontButton);
}