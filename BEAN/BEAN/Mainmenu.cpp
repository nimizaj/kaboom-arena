#include <crtdbg.h> 
#include "AEEngine.h"
#include "AEInput.h"
#include "AEGraphics.h"
#include "Utils.hpp"
#include "Main.hpp"
#include "SFX.hpp"
#include "Mainmenu.hpp"
#include <math.h> 

// ========================================================
//                 GLOBAL UI CONSTANTS
// ========================================================

// Safety check for PI definition to prevent C2059 error
#ifndef PI
#define PI 3.1415926535f
#endif

// --- Colors ---
const float BG_R = 0.1f, BG_G = 0.1f, BG_B = 0.2f;

// Astro-Hamster Colors
const unsigned int MENU_BTN_NORMAL = 0xFF9BD9F6; // Light Sky Blue
const unsigned int MENU_BTN_HOVER = 0xFF7AC8E9; // Slightly darker Blue
const unsigned int MENU_BTN_BORDER = 0xFF000000; // Black Border

// --- Button Dimensions ---
const float BTN_WIDTH = 340.0f;
const float BTN_HEIGHT = 70.0f;
const float BTN_RADIUS = 30.0f;
const float BORDER_SIZE = 5.0f;

// --- Fonts ---
const int FONT_SIZE_BODY = 20;
const int FONT_SIZE_TITLE = 70;

// TEXT ALIGNMENT TWEAKS 
const float TEXT_Y_ADJUST = -0.020f; // Nudged up from -0.035f
const float TEXT_X_START = -0.12f;
const float TEXT_X_HTP = -0.13f;
const float TEXT_X_OPT = -0.09f;

const float TITLE_TEXT_X = -0.53f;
const float TITLE_TEXT_Y = 0.45f;

// --- Positions ---
const float START_BTN_Y = 100.0f;
const float HTP_BTN_Y = 0.0f;
const float SETTINGS_BTN_Y = -100.0f;
const float EXIT_BTN_Y = -200.0f;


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

// Meshes
static AEGfxVertexList* pMeshNormal = nullptr;
static AEGfxVertexList* pMeshHover = nullptr;
static AEGfxVertexList* pMeshBorder = nullptr;

// Background
static AEGfxTexture* pTexBackground = nullptr;
static AEGfxVertexList* pMeshBackground = nullptr;
static float bgAnimTime = 0.0f;

static AEVec2 startButtonPos;
static AEVec2 howToPlayButtonPos;
static AEVec2 settingsButtonPos;
static AEVec2 exitButtonPos;

// ========================================================
//                 MESH HELPER FUNCTIONS
// ========================================================

AEGfxVertexList* CreateRoundedRectMesh(float width, float height, float radius, unsigned int color) {
    AEGfxMeshStart();
    const int segments = 12;
    float halfW = width / 2.0f;
    float halfH = height / 2.0f;

    AEVec2 centers[4] = {
        {  halfW - radius,  halfH - radius }, // Top Right
        { -halfW + radius,  halfH - radius }, // Top Left
        { -halfW + radius, -halfH + radius }, // Bottom Left
        {  halfW - radius, -halfH + radius }  // Bottom Right
    };

    // Fill the cross (middle rectangles)
    AEGfxTriAdd(centers[1].x, halfH, color, 0, 0, centers[0].x, halfH, color, 0, 0, centers[1].x, -halfH, color, 0, 0);
    AEGfxTriAdd(centers[0].x, halfH, color, 0, 0, centers[0].x, -halfH, color, 0, 0, centers[1].x, -halfH, color, 0, 0);
    AEGfxTriAdd(-halfW, centers[0].y, color, 0, 0, centers[1].x, centers[0].y, color, 0, 0, -halfW, centers[3].y, color, 0, 0);
    AEGfxTriAdd(centers[1].x, centers[0].y, color, 0, 0, centers[1].x, centers[3].y, color, 0, 0, -halfW, centers[3].y, color, 0, 0);
    AEGfxTriAdd(centers[0].x, centers[0].y, color, 0, 0, halfW, centers[0].y, color, 0, 0, centers[0].x, centers[3].y, color, 0, 0);
    AEGfxTriAdd(halfW, centers[0].y, color, 0, 0, halfW, centers[3].y, color, 0, 0, centers[0].x, centers[3].y, color, 0, 0);

    // Rounded Corners
    for (int i = 0; i < 4; ++i) {
        float startAngle = (float)i * (PI / 2.0f);
        for (int j = 0; j < segments; ++j) {
            float t1 = startAngle + ((float)j * (PI / 2.0f) / (float)segments);
            float t2 = startAngle + (((float)j + 1.0f) * (PI / 2.0f) / (float)segments);
            AEGfxTriAdd(centers[i].x, centers[i].y, color, 0, 0,
                centers[i].x + cosf(t1) * radius, centers[i].y + sinf(t1) * radius, color, 0, 0,
                centers[i].x + cosf(t2) * radius, centers[i].y + sinf(t2) * radius, color, 0, 0);
        }
    }
    return AEGfxMeshEnd();
}

// ========================================================
//                 LIFECYCLE FUNCTIONS
// ========================================================

void MainMenu_Load() {
    pMeshNormal = CreateRoundedRectMesh(BTN_WIDTH, BTN_HEIGHT, BTN_RADIUS, MENU_BTN_NORMAL);
    pMeshHover = CreateRoundedRectMesh(BTN_WIDTH, BTN_HEIGHT, BTN_RADIUS, MENU_BTN_HOVER);

    // Border is slightly thicker
    pMeshBorder = CreateRoundedRectMesh(BTN_WIDTH + BORDER_SIZE, BTN_HEIGHT + BORDER_SIZE, BTN_RADIUS, MENU_BTN_BORDER);

    gFont = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_BODY);
    titleFont = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_TITLE);

    pTexBackground = AEGfxTextureLoad("Assets/background.png");
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f, 0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f, 0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pMeshBackground = AEGfxMeshEnd();

    startButtonPos = { 0, START_BTN_Y };
    howToPlayButtonPos = { 0, HTP_BTN_Y };
    settingsButtonPos = { 0, SETTINGS_BTN_Y };
}

void MainMenu_Update() {
    bgAnimTime += (float)AEFrameRateControllerGetFrameTime();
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
        if (startHover) nextState = GS_MODIFIERS;
        else if (howToPlayHover) nextState = GS_HOWTOPLAY;
        else if (settingsHover) nextState = GS_SETTINGS;
    }
}

void DrawMenuButton(AEVec2 pos, bool isHovered) {
    float bobOffset = 0.0f;

    // --- BOBBING ANIMATION ---
    if (isHovered) {
        bobOffset = sinf(bgAnimTime * 8.0f) * 5.0f;
    }

    AEMtx33 scale, trans, res;
    AEMtx33Scale(&scale, 1.0f, 1.0f);
    AEMtx33Trans(&trans, pos.x, pos.y + bobOffset);
    AEMtx33Concat(&res, &trans, &scale);
    AEGfxSetTransform(res.m);

    // Pass 1: Border
    AEGfxMeshDraw(pMeshBorder, AE_GFX_MDM_TRIANGLES);

    // Pass 2: Main Button
    if (isHovered) AEGfxMeshDraw(pMeshHover, AE_GFX_MDM_TRIANGLES);
    else AEGfxMeshDraw(pMeshNormal, AE_GFX_MDM_TRIANGLES);
}

void MainMenu_Draw() {
    AEGfxSetBackgroundColor(BG_R, BG_G, BG_B);

    if (pTexBackground && pMeshBackground) {
        AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
        AEGfxSetBlendMode(AE_GFX_BM_BLEND);
        AEGfxTextureSet(pTexBackground, 0, 0);
        float pulse = 1.0f + 0.02f * sinf(bgAnimTime * 0.5f);
        AEMtx33 s, t, r;
        AEMtx33Scale(&s, 1760.0f * pulse, 990.0f * pulse);
        AEMtx33Trans(&t, 30.0f * sinf(bgAnimTime * 0.4f), 15.0f * cosf(bgAnimTime * 0.3f));
        AEMtx33Concat(&r, &t, &s);
        AEGfxSetTransform(r.m);
        AEGfxMeshDraw(pMeshBackground, AE_GFX_MDM_TRIANGLES);
    }

    if (titleFont >= 0) {
        AEGfxPrint(titleFont, "KABOOM ARENA", TITLE_TEXT_X, TITLE_TEXT_Y, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
    }

    AEVec2 cursor = GetCursorPosition();
    bool startH = IsHover(cursor, startButtonPos);
    bool loadH = IsHover(cursor, howToPlayButtonPos);
    bool optH = IsHover(cursor, settingsButtonPos);
    bool exitH = IsHover(cursor, exitButtonPos);

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    DrawMenuButton(startButtonPos, startH);
    DrawMenuButton(howToPlayButtonPos, loadH);
    DrawMenuButton(settingsButtonPos, optH);

    // --- Centered Button Text ---
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);

    // Ensure text color is pure white
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);

    // Synchronize text bobbing with the button mesh
    float startBob = startH ? sinf(bgAnimTime * 8.0f) * (5.0f / 450.0f) : 0.0f;
    float loadBob = loadH ? sinf(bgAnimTime * 8.0f) * (5.0f / 450.0f) : 0.0f;
    float optBob = optH ? sinf(bgAnimTime * 8.0f) * (5.0f / 450.0f) : 0.0f;
    float exitBob = exitH ? sinf(bgAnimTime * 8.0f) * (5.0f / 450.0f) : 0.0f;

    // Print text with the dialed-in offsets
    PrintText(gFont, "START GAME", TEXT_X_START, (startButtonPos.y / 450.0f) + TEXT_Y_ADJUST + startBob);
    PrintText(gFont, "HOW TO PLAY", TEXT_X_HTP, (howToPlayButtonPos.y / 450.0f) + TEXT_Y_ADJUST + loadBob);
    PrintText(gFont, "SETTINGS", TEXT_X_OPT, (settingsButtonPos.y / 450.0f) + TEXT_Y_ADJUST + optBob);
    PrintText(gFont, "EXIT", TEXT_X_OPT, (settingsButtonPos.y / 450.0f) + TEXT_Y_ADJUST + optBob);
}

void MainMenu_Free() {
    AEGfxMeshFree(pMeshNormal);
    AEGfxMeshFree(pMeshHover);
    AEGfxMeshFree(pMeshBorder);
    AEGfxDestroyFont(gFont);
    AEGfxDestroyFont(titleFont);
    AEGfxTextureUnload(pTexBackground);
    AEGfxMeshFree(pMeshBackground);
}