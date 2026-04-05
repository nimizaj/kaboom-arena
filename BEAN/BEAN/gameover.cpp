#include "Gameover.hpp"
#include "AEEngine.h"
#include "Main.hpp"
#include "Utils.hpp"
#include "Player.hpp"
#include "SFX.hpp"
#include "Leaderboard.hpp"
#include "Camera.hpp"
#include "Environment.hpp"
#include <stdio.h>
#include <string>
#include <vector>
#include <math.h>

extern Player hamster;
static char scoreBuffer[50];

// ========================================================
//                 ADJUSTED UI CONSTANTS
// ========================================================
const float SCREEN_HALF_W = 800.0f;
const float SCREEN_HALF_H = 450.0f;

// Back to the Original Purple/Pink Theme
const unsigned int MENU_BTN_NORMAL = 0xFFB250A4; // Original Purple/Pink
const unsigned int MENU_BTN_HOVER = 0xFFD16ABF; // Lighter Pink for Hover
const unsigned int MENU_BTN_BORDER = 0xFF000000; // Black Border

const float BTN_WIDTH = 340.0f;
const float BTN_HEIGHT = 70.0f;
const float BTN_RADIUS = 30.0f;
const float BORDER_SIZE = 5.0f;

const float BOB_SPEED = 8.0f;
const float BOB_AMPLITUDE = 5.0f;

const int FONT_SIZE_BODY = 23;
const int FONT_SIZE_TITLE = 70;

const float TEXT_Y_ADJUST = -0.035f; // Tweak this if text isn't centered in box

// --- Spacing ---
const float TITLE_Y = 0.60f;
const float CONSOLIDATED_START_Y = 0.35f;
const float TEXT_GAP = 0.12f;

// Moved UPWARDS as requested
const float RESTART_BTN_Y = -120.0f;
const float MENU_BTN_Y = -220.0f;

// ========================================================
//                 INTERNAL VARIABLES
// ========================================================
static AEGfxVertexList* pMeshNormal = nullptr;
static AEGfxVertexList* pMeshHover = nullptr;
static AEGfxVertexList* pMeshBorder = nullptr;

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

static float blinkTimer = 0.0f;
static float animationTime = 0.0f;

// ---------------------------------------------------------------------------

AEGfxVertexList* CreateGameOverRoundedMesh(float width, float height, float radius, unsigned int color) {
    AEGfxMeshStart();
    float halfW = width / 2.0f;
    float halfH = height / 2.0f;
    const int segments = 12;

    AEVec2 centers[4] = {
        {  halfW - radius,  halfH - radius },
        { -halfW + radius,  halfH - radius },
        { -halfW + radius, -halfH + radius },
        {  halfW - radius, -halfH + radius }
    };

    AEGfxTriAdd(centers[1].x, halfH, color, 0, 0, centers[0].x, halfH, color, 0, 0, centers[1].x, -halfH, color, 0, 0);
    AEGfxTriAdd(centers[0].x, halfH, color, 0, 0, centers[0].x, -halfH, color, 0, 0, centers[1].x, -halfH, color, 0, 0);
    AEGfxTriAdd(-halfW, centers[0].y, color, 0, 0, centers[1].x, centers[0].y, color, 0, 0, -halfW, centers[3].y, color, 0, 0);
    AEGfxTriAdd(centers[1].x, centers[0].y, color, 0, 0, centers[1].x, centers[3].y, color, 0, 0, -halfW, centers[3].y, color, 0, 0);
    AEGfxTriAdd(centers[0].x, centers[0].y, color, 0, 0, halfW, centers[0].y, color, 0, 0, centers[0].x, centers[3].y, color, 0, 0);
    AEGfxTriAdd(halfW, centers[0].y, color, 0, 0, halfW, centers[3].y, color, 0, 0, centers[0].x, centers[3].y, color, 0, 0);

    for (int i = 0; i < 4; ++i) {
        float startAngle = (float)i * (3.14159f / 2.0f);
        for (int j = 0; j < segments; ++j) {
            float t1 = startAngle + ((float)j * (3.14159f / 2.0f) / (float)segments);
            float t2 = startAngle + (((float)j + 1.0f) * (3.14159f / 2.0f) / (float)segments);
            AEGfxTriAdd(centers[i].x, centers[i].y, color, 0, 0,
                centers[i].x + cosf(t1) * radius, centers[i].y + sinf(t1) * radius, color, 0, 0,
                centers[i].x + cosf(t2) * radius, centers[i].y + sinf(t2) * radius, color, 0, 0);
        }
    }
    return AEGfxMeshEnd();
}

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
        SFX_Play(SFX_WIN);
    }
}

void Gameover_Load() {
    pMeshNormal = CreateGameOverRoundedMesh(BTN_WIDTH, BTN_HEIGHT, BTN_RADIUS, MENU_BTN_NORMAL);
    pMeshHover = CreateGameOverRoundedMesh(BTN_WIDTH, BTN_HEIGHT, BTN_RADIUS, MENU_BTN_HOVER);
    pMeshBorder = CreateGameOverRoundedMesh(BTN_WIDTH + BORDER_SIZE, BTN_HEIGHT + BORDER_SIZE, BTN_RADIUS, MENU_BTN_BORDER);

    fontTitle = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_TITLE);
    fontButton = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_BODY);
    fontSub = AEGfxCreateFont("Assets/buggy-font.ttf", 13);
}

void Gameover_Init() {
    Camera_SetPosition(0.0f, 0.0f);
    playerName = "";
    scoreSaved = false;
    blinkTimer = 0.0f;
    animationTime = 0.0f;
    cachedScores.clear();
    restartBtnPos = { 0.0f, RESTART_BTN_Y };
    menuBtnPos = { 0.0f, MENU_BTN_Y };
    prevHoverRestart = false;
    prevHoverMenu = false;
    SFX_Play(SFX_DEATH);
}

void Gameover_Update() {
    extern float g_dt;
    blinkTimer += g_dt;
    animationTime += g_dt;
    if (blinkTimer > 1.0f) blinkTimer -= 1.0f;

    if (!scoreSaved) HandleNameInput();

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

void DrawStyledGameOverButton(AEVec2 pos, bool isHovered) {
    float bobOffset = isHovered ? sinf(animationTime * BOB_SPEED) * BOB_AMPLITUDE : 0.0f;

    AEMtx33 scale, trans, res;
    AEMtx33Scale(&scale, 1.0f, 1.0f);
    AEMtx33Trans(&trans, pos.x, pos.y + bobOffset);
    AEMtx33Concat(&res, &trans, &scale);
    AEGfxSetTransform(res.m);

    AEGfxMeshDraw(pMeshBorder, AE_GFX_MDM_TRIANGLES);
    if (isHovered) AEGfxMeshDraw(pMeshHover, AE_GFX_MDM_TRIANGLES);
    else AEGfxMeshDraw(pMeshNormal, AE_GFX_MDM_TRIANGLES);
}

void Gameover_Draw() {
    // 1. Background (Moody Tint)
    AEGfxSetColorToMultiply(0.15f, 0.1f, 0.25f, 1.0f);
    Environment_Draw();
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);

    // 2. Draw Rounded Buttons
    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    AEVec2 cursor = GetCursorPosition();
    bool hRestart = IsHover(cursor, restartBtnPos);
    bool hMenu = IsHover(cursor, menuBtnPos);

    DrawStyledGameOverButton(restartBtnPos, hRestart);
    DrawStyledGameOverButton(menuBtnPos, hMenu);

    // 3. Draw Text
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);

    // Breathing Title
    float alphaPulse = 0.8f + (0.2f * sinf(animationTime * 2.5f));
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, alphaPulse);
    PrintText(fontTitle, "GAME OVER", -0.38f, TITLE_Y);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);

    float currentY = CONSOLIDATED_START_Y;

    // Final Score
    sprintf_s(scoreBuffer, "Final Score: %d", (int)hamster.score);
    PrintText(fontButton, scoreBuffer, -0.22f, currentY, 0.8f, 0.1f, 0.1f);

    currentY -= TEXT_GAP;

    if (!scoreSaved) {
        PrintText(fontButton, "PLAYER NAME:", -0.20f, currentY, 1, 1, 1);
        std::string nameDisp = playerName + (blinkTimer < 0.5f ? "_" : "");
        PrintText(fontButton, nameDisp.c_str(), -0.08f, currentY - 0.08f, 0.2f, 0.8f, 1.0f);
        PrintText(fontSub, "Press Enter to Submit!", -0.18f, currentY - 0.16f, 0.7f, 0.7f, 0.7f, 0.8f);
    }
    else {
        PrintText(fontButton, "ARENA LEGENDS:", -0.22f, currentY, 1, 1, 1);
        float rowY = currentY - 0.08f;
        for (size_t i = 0; i < cachedScores.size() && i < 5; ++i) {
            char row[64];
            sprintf_s(row, "%d. %s ... %d", (int)(i + 1), cachedScores[i].name.c_str(), (int)cachedScores[i].score);
            PrintText(fontButton, row, -0.25f, rowY, 1, 1, 1);
            rowY -= 0.07f;
        }
    }

    // Button Labels (White text on Purple boxes)
    float rBob = hRestart ? (sinf(animationTime * BOB_SPEED) * BOB_AMPLITUDE / SCREEN_HALF_H) : 0.0f;
    float mBob = hMenu ? (sinf(animationTime * BOB_SPEED) * BOB_AMPLITUDE / SCREEN_HALF_H) : 0.0f;

    PrintText(fontButton, "Restart", -0.095f, (restartBtnPos.y / SCREEN_HALF_H) + TEXT_Y_ADJUST + rBob, 1, 1, 1);
    PrintText(fontButton, "Menu", -0.05f, (menuBtnPos.y / SCREEN_HALF_H) + TEXT_Y_ADJUST + mBob, 1, 1, 1);
}

void Gameover_Free() {}

void Gameover_Unload() {
    if (pMeshNormal) AEGfxMeshFree(pMeshNormal);
    if (pMeshHover) AEGfxMeshFree(pMeshHover);
    if (pMeshBorder) AEGfxMeshFree(pMeshBorder);
    if (fontTitle >= 0) AEGfxDestroyFont(fontTitle);
    if (fontButton >= 0) AEGfxDestroyFont(fontButton);
    if (fontSub >= 0) AEGfxDestroyFont(fontSub);
}