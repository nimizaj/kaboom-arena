#include <crtdbg.h> 
#include "AEEngine.h"
#include "AEInput.h"
#include "AEGraphics.h"
#include "Utils.hpp"
#include "Main.hpp"
#include "SFX.hpp"
#include "Mainmenu.hpp"
#include <math.h> 
#include "Environment.hpp"
#include <stdlib.h>

// ========================================================
//                 GLOBAL UI CONSTANTS
// ========================================================
#ifndef PI
#define PI 3.1415926535f
#endif

const float FULL_SCREEN_W = 1600.0f;
const float FULL_SCREEN_H = 900.0f;
const float SCREEN_HALF_W = 800.0f;
const float SCREEN_HALF_H = 450.0f;

const float BG_R = 0.1f, BG_G = 0.1f, BG_B = 0.2f;

const unsigned int MENU_BTN_NORMAL = 0xFF9BD9F6;
const unsigned int MENU_BTN_HOVER = 0xFF7AC8E9;
const unsigned int MENU_BTN_BORDER = 0xFF000000;

const float BTN_WIDTH = 340.0f;
const float BTN_HEIGHT = 70.0f;
const float BTN_RADIUS = 30.0f;
const float BORDER_SIZE = 5.0f;

const int FONT_SIZE_BODY = 20;
const int FONT_SIZE_TITLE = 70;
const int FONT_SIZE_SUB = 19;
const int FONT_SIZE_CFM = 23;

const float TEXT_Y_ADJUST = -0.020f;
const float TEXT_X_PLAY = -0.04f;
const float TEXT_X_CONTROLS = -0.10f;
const float TEXT_X_CREDITS = -0.08f;
const float TEXT_X_SETTINGS = -0.09f;
const float TEXT_X_QUIT = -0.035f;

const float TITLE_TEXT_X = -0.53f;
const float TITLE_TEXT_Y = 0.45f;

const float PLAY_BTN_Y = 140.0f;
const float CONTROLS_BTN_Y = 50.0f;
const float CREDITS_BTN_Y = -40.0f;
const float SETTINGS_BTN_Y = -130.0f;
const float QUIT_BTN_Y = -220.0f;

const int   ROUNDED_RECT_SEGMENTS = 12;
const float BOB_SPEED = 8.0f;
const float BOB_AMPLITUDE = 5.0f;
const float HALF_SCREEN_H = 450.0f;

const float CONFIRM_BOX_W = 600.0f;
const float CONFIRM_BOX_H = 300.0f;
const float YES_BTN_X = -150.0f;
const float NO_BTN_X = 150.0f;
const float CONFIRM_BTNS_Y = -50.0f;
const float CONFIRM_TITLE_X = -0.15f;
const float CONFIRM_TITLE_Y = 0.10f;
const float YES_LABEL_OFFSET_X = -0.04f;
const float YES_LABEL_OFFSET_Y = -0.03f;
const float NO_LABEL_OFFSET_X = -0.03f;
const float NO_LABEL_OFFSET_Y = -0.03f;

const int MAX_FALLING_ITEMS = 15;

struct FallingItem {
    float x, y;
    float speed;
    float rot;
    float rotSpeed;
    float size;
    int type;
    float colorR, colorG, colorB;
};

// ========================================================
//                 GLOBAL VARIABLES
// ========================================================
extern GameState currentState;
extern GameState nextState;
extern GameState prevState;
extern int gGameRunning;

static s8 gFont = -1;
static s8 titleFont = -1;
static s8 subFont = -1;
static s8 cfmFont = -1;

static bool prevPlayHover = false;
static bool prevControlsHover = false;
static bool prevCreditsHover = false;
static bool prevSettingsHover = false;
static bool prevQuitHover = false;

static AEGfxVertexList* pMeshNormal = nullptr;
static AEGfxVertexList* pMeshHover = nullptr;
static AEGfxVertexList* pMeshBorder = nullptr;
static AEGfxVertexList* normalButton = nullptr;
static AEGfxVertexList* hoverButton = nullptr;

static float bgAnimTime = 0.0f;
static AEVec2 playButtonPos;
static AEVec2 controlsButtonPos;
static AEVec2 creditsButtonPos;
static AEVec2 settingsButtonPos;
static AEVec2 quitButtonPos;

static bool showConfirm = false;
static AEVec2 yesBtnPos = { YES_BTN_X, CONFIRM_BTNS_Y };
static AEVec2 noBtnPos = { NO_BTN_X, CONFIRM_BTNS_Y };

const unsigned int COLOR_CONFIRM_BOX = 0xFF333344;
const unsigned int COLOR_OVERLAY = 0xAA000000;

static AEGfxVertexList* confirmBoxMesh = nullptr;
static AEGfxVertexList* overlayMesh = nullptr;

static FallingItem fallingItems[MAX_FALLING_ITEMS];
static AEGfxTexture* pTexBall = nullptr;
static AEGfxTexture* pTexToiletPaper = nullptr;
static AEGfxTexture* pTexIron = nullptr;
static AEGfxVertexList* pMeshFallingItem = nullptr;

// ========================================================
//                 MESH HELPER FUNCTIONS
// ========================================================
AEGfxVertexList* CreateRoundedRectMesh(float width, float height, float radius, unsigned int color) {
    AEGfxMeshStart();
    float halfW = width / 2.0f;
    float halfH = height / 2.0f;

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
        float startAngle = (float)i * (PI / 2.0f);
        for (int j = 0; j < ROUNDED_RECT_SEGMENTS; ++j) {
            float t1 = startAngle + ((float)j * (PI / 2.0f) / (float)ROUNDED_RECT_SEGMENTS);
            float t2 = startAngle + (((float)j + 1.0f) * (PI / 2.0f) / (float)ROUNDED_RECT_SEGMENTS);
            AEGfxTriAdd(centers[i].x, centers[i].y, color, 0, 0,
                centers[i].x + cosf(t1) * radius, centers[i].y + sinf(t1) * radius, color, 0, 0,
                centers[i].x + cosf(t2) * radius, centers[i].y + sinf(t2) * radius, color, 0, 0);
        }
    }
    return AEGfxMeshEnd();
}

void AssignFallingItemType(int itemIndex, int type) {
    fallingItems[itemIndex].type = type;
    if (type == 0) { fallingItems[itemIndex].colorR = 0.9f; fallingItems[itemIndex].colorG = 0.9f; fallingItems[itemIndex].colorB = 1.0f; } // Ball
    else if (type == 1) { fallingItems[itemIndex].colorR = 1.0f; fallingItems[itemIndex].colorG = 1.0f; fallingItems[itemIndex].colorB = 1.0f; } // Toilet Paper
    else if (type == 2) { fallingItems[itemIndex].colorR = 1.0f; fallingItems[itemIndex].colorG = 1.0f; fallingItems[itemIndex].colorB = 1.0f; } // Iron
}

// ========================================================
//                 LIFECYCLE FUNCTIONS
// ========================================================
void MainMenu_Load() {
    pMeshNormal = CreateRoundedRectMesh(BTN_WIDTH, BTN_HEIGHT, BTN_RADIUS, MENU_BTN_NORMAL);
    pMeshHover = CreateRoundedRectMesh(BTN_WIDTH, BTN_HEIGHT, BTN_RADIUS, MENU_BTN_HOVER);
    pMeshBorder = CreateRoundedRectMesh(BTN_WIDTH + BORDER_SIZE, BTN_HEIGHT + BORDER_SIZE, BTN_RADIUS, MENU_BTN_BORDER);

    gFont = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_BODY);
    titleFont = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_TITLE);
    subFont = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_SUB);
    cfmFont = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_CFM);

    confirmBoxMesh = sqrMesh(COLOR_CONFIRM_BOX);
    overlayMesh = sqrMesh(COLOR_OVERLAY);
    normalButton = sqrMesh(normalCol);
    hoverButton = sqrMesh(hoverCol);

    playButtonPos = { 0, PLAY_BTN_Y };
    controlsButtonPos = { 0, CONTROLS_BTN_Y };
    creditsButtonPos = { 0, CREDITS_BTN_Y };
    settingsButtonPos = { 0, SETTINGS_BTN_Y };
    quitButtonPos = { 0, QUIT_BTN_Y };

    // Load Falling Items
    pTexBall = AEGfxTextureLoad("Assets/ball.png");
    pTexToiletPaper = AEGfxTextureLoad("Assets/toiletpaper.png");
    pTexIron = AEGfxTextureLoad("Assets/iron.png");

    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f, 0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f, 0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pMeshFallingItem = AEGfxMeshEnd();

    for (int i = 0; i < MAX_FALLING_ITEMS; i++) {
        fallingItems[i].x = (float)((rand() % 1600) - 800);
        fallingItems[i].y = 500.0f + (float)(rand() % 600);
        fallingItems[i].speed = 100.0f + (float)(rand() % 250);
        fallingItems[i].rot = (float)(rand() % 360) * (PI / 180.0f);
        fallingItems[i].rotSpeed = ((rand() % 100) / 100.0f) * 4.0f - 2.0f;
        fallingItems[i].size = 100.0f + (float)(rand() % 60);
        AssignFallingItemType(i, rand() % 3);
    }
}

void MainMenu_Init() {
}

void MainMenu_Update() {
    float dt = (float)AEFrameRateControllerGetFrameTime();
    bgAnimTime += dt;
    AEVec2 cursor = GetCursorPosition();
    bool mouseTriggered = AEInputCheckTriggered(AEVK_LBUTTON);

    // --- Update Falling Items ---
    for (int i = 0; i < MAX_FALLING_ITEMS; i++) {
        fallingItems[i].y -= fallingItems[i].speed * dt;
        fallingItems[i].rot += fallingItems[i].rotSpeed * dt;

        if (fallingItems[i].y < -600.0f) {
            fallingItems[i].y = 500.0f + (float)(rand() % 300);
            fallingItems[i].x = (float)((rand() % 1600) - 800);
            AssignFallingItemType(i, rand() % 3);
        }
    }

    // --- Hover Logic ---
    bool playHover = IsHover(cursor, playButtonPos);
    bool controlsHover = IsHover(cursor, controlsButtonPos);
    bool creditsHover = IsHover(cursor, creditsButtonPos);
    bool settingsHover = IsHover(cursor, settingsButtonPos);
    bool quitHover = IsHover(cursor, quitButtonPos);

    if ((playHover && !prevPlayHover) ||
        (controlsHover && !prevControlsHover) ||
        (creditsHover && !prevCreditsHover) ||
        (settingsHover && !prevSettingsHover) ||
        (quitHover && !prevQuitHover)) {
        SFX_Play(SFX_HOVER);
    }

    prevPlayHover = playHover;
    prevControlsHover = controlsHover;
    prevCreditsHover = creditsHover;
    prevSettingsHover = settingsHover;
    prevQuitHover = quitHover;

    // --- Click Logic ---
    if (!showConfirm) {
        if (mouseTriggered) {
            if (playHover) nextState = GS_MODIFIERS;
            else if (controlsHover) nextState = GS_HOWTOPLAY;
            else if (creditsHover) nextState = GS_CREDITS;
            else if (settingsHover) nextState = GS_SETTINGS;
            else if (quitHover) {
                SFX_Play(SFX_HOVER);
                showConfirm = true;
            }
        }
    }
    else {
        AEVec2 confirmCursor = GetCursorPosition();
        if (IsHover(confirmCursor, yesBtnPos) && mouseTriggered) {
            SFX_Play(SFX_HOVER);
            showConfirm = false;
            nextState = GS_QUIT;
        }
        if (IsHover(confirmCursor, noBtnPos) && mouseTriggered) {
            SFX_Play(SFX_HOVER);
            showConfirm = false;
        }
        if (AEInputCheckTriggered(AEVK_ESCAPE)) {
            showConfirm = false;
        }
    }
}

void DrawMenuButton(AEVec2 pos, bool isHovered) {
    float bobOffset = 0.0f;
    if (isHovered) {
        bobOffset = sinf(bgAnimTime * BOB_SPEED) * BOB_AMPLITUDE;
    }

    AEMtx33 scale, trans, res;
    AEMtx33Scale(&scale, 1.0f, 1.0f);
    AEMtx33Trans(&trans, pos.x, pos.y + bobOffset);
    AEMtx33Concat(&res, &trans, &scale);
    AEGfxSetTransform(res.m);

    AEGfxMeshDraw(pMeshBorder, AE_GFX_MDM_TRIANGLES);

    if (isHovered) AEGfxMeshDraw(pMeshHover, AE_GFX_MDM_TRIANGLES);
    else AEGfxMeshDraw(pMeshNormal, AE_GFX_MDM_TRIANGLES);
}

void MainMenu_Draw() {
    AEGfxSetBackgroundColor(BG_R, BG_G, BG_B);

    Environment_Draw();

    if (pMeshFallingItem) {
        AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
        AEGfxSetBlendMode(AE_GFX_BM_BLEND);
        AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);

        for (int i = 0; i < MAX_FALLING_ITEMS; i++) {
            AEGfxSetColorToMultiply(fallingItems[i].colorR, fallingItems[i].colorG, fallingItems[i].colorB, 1.0f);

            if (fallingItems[i].type == 0 && pTexBall) AEGfxTextureSet(pTexBall, 0, 0);
            else if (fallingItems[i].type == 1 && pTexToiletPaper) AEGfxTextureSet(pTexToiletPaper, 0, 0);
            else if (fallingItems[i].type == 2 && pTexIron) AEGfxTextureSet(pTexIron, 0, 0);
            else AEGfxTextureSet(nullptr, 0, 0);

            AEMtx33 scale, rot, trans, result;
            AEMtx33Scale(&scale, fallingItems[i].size, fallingItems[i].size);
            AEMtx33Rot(&rot, fallingItems[i].rot);
            AEMtx33Trans(&trans, fallingItems[i].x, fallingItems[i].y);

            AEMtx33Concat(&result, &rot, &scale);
            AEMtx33Concat(&result, &trans, &result);

            AEGfxSetTransform(result.m);
            AEGfxMeshDraw(pMeshFallingItem, AE_GFX_MDM_TRIANGLES);
        }
        AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    }

    if (titleFont >= 0) {
        AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
        AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
        PrintText(titleFont, "KABOOM ARENA", TITLE_TEXT_X, TITLE_TEXT_Y);
    }

    AEVec2 cursor = GetCursorPosition();
    bool playH = IsHover(cursor, playButtonPos);
    bool controlsH = IsHover(cursor, controlsButtonPos);
    bool creditsH = IsHover(cursor, creditsButtonPos);
    bool settingsH = IsHover(cursor, settingsButtonPos);
    bool quitH = IsHover(cursor, quitButtonPos);

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    DrawMenuButton(playButtonPos, playH);
    DrawMenuButton(controlsButtonPos, controlsH);
    DrawMenuButton(creditsButtonPos, creditsH);
    DrawMenuButton(settingsButtonPos, settingsH);
    DrawMenuButton(quitButtonPos, quitH);

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);

    float normalizedBob = BOB_AMPLITUDE / HALF_SCREEN_H;
    float playBob = playH ? sinf(bgAnimTime * BOB_SPEED) * normalizedBob : 0.0f;
    float controlsBob = controlsH ? sinf(bgAnimTime * BOB_SPEED) * normalizedBob : 0.0f;
    float creditsBob = creditsH ? sinf(bgAnimTime * BOB_SPEED) * normalizedBob : 0.0f;
    float settingsBob = settingsH ? sinf(bgAnimTime * BOB_SPEED) * normalizedBob : 0.0f;
    float quitBob = quitH ? sinf(bgAnimTime * BOB_SPEED) * normalizedBob : 0.0f;

    PrintText(gFont, "PLAY", TEXT_X_PLAY, (playButtonPos.y / HALF_SCREEN_H) + TEXT_Y_ADJUST + playBob);
    PrintText(gFont, "CONTROLS", TEXT_X_CONTROLS, (controlsButtonPos.y / HALF_SCREEN_H) + TEXT_Y_ADJUST + controlsBob);
    PrintText(gFont, "CREDITS", TEXT_X_CREDITS, (creditsButtonPos.y / HALF_SCREEN_H) + TEXT_Y_ADJUST + creditsBob);
    PrintText(gFont, "SETTINGS", TEXT_X_SETTINGS, (settingsButtonPos.y / HALF_SCREEN_H) + TEXT_Y_ADJUST + settingsBob);
    PrintText(gFont, "QUIT", TEXT_X_QUIT, (quitButtonPos.y / HALF_SCREEN_H) + TEXT_Y_ADJUST + quitBob);

    if (showConfirm) {
        AEGfxSetRenderMode(AE_GFX_RM_COLOR);
        AEGfxSetBlendMode(AE_GFX_BM_BLEND);
        DrawMesh(overlayMesh, { 0, 0 }, FULL_SCREEN_W, FULL_SCREEN_H);
        DrawMesh(confirmBoxMesh, { 0, 0 }, CONFIRM_BOX_W, CONFIRM_BOX_H);

        AEVec2 confirmCursor = GetCursorPosition();
        DrawButton(normalButton, hoverButton, yesBtnPos, IsHover(confirmCursor, yesBtnPos));
        DrawButton(normalButton, hoverButton, noBtnPos, IsHover(confirmCursor, noBtnPos));

        AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
        PrintText(cfmFont, "CLOSE GAME?", CONFIRM_TITLE_X, CONFIRM_TITLE_Y, 1, 1, 1);
        PrintText(cfmFont, "YES", (yesBtnPos.x / SCREEN_HALF_W) + YES_LABEL_OFFSET_X, (yesBtnPos.y / SCREEN_HALF_H) + YES_LABEL_OFFSET_Y, 0, 0, 0);
        PrintText(cfmFont, "NO", (noBtnPos.x / SCREEN_HALF_W) + NO_LABEL_OFFSET_X, (noBtnPos.y / SCREEN_HALF_H) + NO_LABEL_OFFSET_Y, 0, 0, 0);
    }
}

void MainMenu_Free() {
    AEGfxMeshFree(pMeshNormal);
    AEGfxMeshFree(pMeshHover);
    AEGfxMeshFree(pMeshBorder);
    AEGfxDestroyFont(gFont);
    AEGfxDestroyFont(titleFont);
    AEGfxDestroyFont(subFont);
    AEGfxDestroyFont(cfmFont);

    if (pTexBall) AEGfxTextureUnload(pTexBall);
    if (pTexToiletPaper) AEGfxTextureUnload(pTexToiletPaper);
    if (pTexIron) AEGfxTextureUnload(pTexIron);
    if (pMeshFallingItem) AEGfxMeshFree(pMeshFallingItem);
}

void MainMenu_Unload() {
}