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

// ========================================================
//                  GLOBAL UI CONSTANTS
// ========================================================
#ifndef PI
#define PI 3.1415926535f
#endif

// --- Screen Size ---
const float FULL_SCREEN_W = 1600.0f;
const float FULL_SCREEN_H = 900.0f;
const float SCREEN_HALF_W = 800.0f;
const float SCREEN_HALF_H = 450.0f;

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
const int FONT_SIZE_SUB = 19;
const int FONT_SIZE_CFM = 23;

// TEXT ALIGNMENT TWEAKS 
const float TEXT_Y_ADJUST = -0.020f;
const float TEXT_X_START = -0.12f;
const float TEXT_X_HTP = -0.13f;
const float TEXT_X_OPT = -0.09f;
<<<<<<< Updated upstream
const float TEXT_X_EXIT = -0.04;

=======
>>>>>>> Stashed changes
const float TITLE_TEXT_X = -0.53f;
const float TITLE_TEXT_Y = 0.45f;

// --- Positions ---
const float START_BTN_Y = 100.0f;
const float HTP_BTN_Y = 0.0f;
const float SETTINGS_BTN_Y = -100.0f;
const float EXIT_BTN_Y = -200.0f;

<<<<<<< Updated upstream
// --- Centralized Animation & Mesh Constants ---
const int   ROUNDED_RECT_SEGMENTS = 12; 
const float BOB_SPEED = 8.0f;
const float BOB_AMPLITUDE = 5.0f;
const float BG_PULSE_SPEED = 0.5f;
const float BG_PULSE_AMOUNT = 0.02f;
const float BG_DRIFT_X_SPEED = 0.4f;
const float BG_DRIFT_Y_SPEED = 0.3f;
const float BG_DRIFT_X_AMP = 30.0f;
const float BG_DRIFT_Y_AMP = 15.0f;
const float BG_WIDTH_BASE = 1760.0f;
const float BG_HEIGHT_BASE = 990.0f;
const float HALF_SCREEN_H = 450.0f;

// --- Confirmation Window ---
const float CONFIRM_BOX_W = 600.0f;
const float CONFIRM_BOX_H = 300.0f;
const float YES_BTN_X = -150.0f;
const float NO_BTN_X = 150.0f;
const float CONFIRM_BTNS_Y = -50.0f;

const float CONFIRM_TITLE_X = -0.15f;
const float CONFIRM_TITLE_Y = 0.10f;
const float CONFIRM_SUB_X = -0.35f;
const float CONFIRM_SUB_Y = 0.05f;
const float YES_LABEL_OFFSET_X = -0.04f;
const float YES_LABEL_OFFSET_Y = -0.03f;
const float NO_LABEL_OFFSET_X = -0.03f;
const float NO_LABEL_OFFSET_Y = -0.03f;

static AEGfxVertexList* normalButton = nullptr;
static AEGfxVertexList* hoverButton = nullptr;

// ========================================================
//                  GLOBAL VARIABLES
// ========================================================
=======
// --- Global Variables ---
>>>>>>> Stashed changes
extern GameState currentState;
extern GameState nextState;
extern GameState prevState;
extern int gGameRunning;

static s8 gFont = -1;
static s8 titleFont = -1;
<<<<<<< Updated upstream
static s8 subFont = -1;
static s8 cfmFont = -1;
=======

>>>>>>> Stashed changes
static bool prevStartHover = false;
static bool prevHowToPlayHover = false;
static bool prevSettingsHover = false;
static bool prevExitHover = false;

// Meshes
static AEGfxVertexList* pMeshNormal = nullptr;
static AEGfxVertexList* pMeshHover = nullptr;
static AEGfxVertexList* pMeshBorder = nullptr;

static float bgAnimTime = 0.0f;
static AEVec2 startButtonPos;
static AEVec2 howToPlayButtonPos;
static AEVec2 settingsButtonPos;
static AEVec2 exitButtonPos;

// Confirmation Window
static bool showConfirm = false; // Controls if the window is visible
static AEVec2 yesBtnPos = { YES_BTN_X, CONFIRM_BTNS_Y };
static AEVec2 noBtnPos = { NO_BTN_X, CONFIRM_BTNS_Y };

const unsigned int COLOR_CONFIRM_BOX = 0xFF333344;
const unsigned int COLOR_OVERLAY = 0xAA000000;

// For the dimming effect
static AEGfxVertexList* confirmBoxMesh = nullptr;
static AEGfxVertexList* overlayMesh = nullptr;

// ========================================================
//                  MESH HELPER FUNCTIONS
// ========================================================
AEGfxVertexList* CreateRoundedRectMesh(float width, float height, float radius, unsigned int color) {
    AEGfxMeshStart();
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

// ========================================================
//                  LIFECYCLE FUNCTIONS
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

    startButtonPos = { 0, START_BTN_Y };
    howToPlayButtonPos = { 0, HTP_BTN_Y };
    settingsButtonPos = { 0, SETTINGS_BTN_Y };
<<<<<<< Updated upstream
    exitButtonPos = { 0, EXIT_BTN_Y };
=======
    exitButtonPos = { 0, EXIT_BTN_Y }; // Initialized the Exit Button position
>>>>>>> Stashed changes
}

void MainMenu_Update() {
    bgAnimTime += (float)AEFrameRateControllerGetFrameTime();
    AEVec2 cursor = GetCursorPosition();

    bool click = AEInputCheckCurr(AEVK_LBUTTON);
    bool startHover = IsHover(cursor, startButtonPos);
    bool howToPlayHover = IsHover(cursor, howToPlayButtonPos);
    bool settingsHover = IsHover(cursor, settingsButtonPos);
<<<<<<< Updated upstream
    bool exitHover = IsHover(cursor, exitButtonPos);

    if (startHover && !prevStartHover ||
        howToPlayHover && !prevHowToPlayHover ||
        settingsHover && !prevSettingsHover ||
        exitHover && !prevExitHover) SFX_Play(SFX_HOVER);
=======
    bool exitHover = IsHover(cursor, exitButtonPos); // Added Exit hover logic

    if (startHover && !prevStartHover) SFX_Play(SFX_HOVER);
    if (howToPlayHover && !prevHowToPlayHover) SFX_Play(SFX_HOVER);
    if (settingsHover && !prevSettingsHover) SFX_Play(SFX_HOVER);
    if (exitHover && !prevExitHover) SFX_Play(SFX_HOVER);
>>>>>>> Stashed changes

    prevStartHover = startHover;
    prevHowToPlayHover = howToPlayHover;
    prevSettingsHover = settingsHover;
    prevExitHover = exitHover;

<<<<<<< Updated upstream
    if (!showConfirm) {
        if (AEInputCheckTriggered(AEVK_LBUTTON)) {
            if (startHover) nextState = GS_MODIFIERS;
            else if (howToPlayHover) nextState = GS_HOWTOPLAY;
            else if (settingsHover) nextState = GS_SETTINGS;
            else if (exitHover) {
                SFX_Play(SFX_HOVER);
                showConfirm = true;
            }
        }
    }
    else {
        if (IsHover(cursor, yesBtnPos) && click) {
            SFX_Play(SFX_HOVER);
            showConfirm = false;
            nextState = GS_QUIT; // Exit game
        }

        if (IsHover(cursor, noBtnPos) && click) {
            SFX_Play(SFX_HOVER);
            showConfirm = false; // Stay in game
        }

        // Close prompt if ESC is pressed
        if (AEInputCheckTriggered(AEVK_ESCAPE)) {
            showConfirm = false;
        }
=======
    if (AEInputCheckTriggered(AEVK_LBUTTON)) {
        if (startHover) nextState = GS_MODIFIERS;
        else if (howToPlayHover) nextState = GS_HOWTOPLAY;
        else if (settingsHover) nextState = GS_SETTINGS;
        else if (exitHover) gGameRunning = 0; // Added Exit button trigger
>>>>>>> Stashed changes
    }
}

void DrawMenuButton(AEVec2 pos, bool isHovered) {
    float bobOffset = 0.0f;

    // --- BOBBING ANIMATION ---
    if (isHovered) {
        bobOffset = sinf(bgAnimTime * BOB_SPEED) * BOB_AMPLITUDE;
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

<<<<<<< Updated upstream
    if (pTexBackground && pMeshBackground) {
        AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
        AEGfxSetBlendMode(AE_GFX_BM_BLEND);
        AEGfxTextureSet(pTexBackground, 0, 0);

        float pulse = 1.0f + BG_PULSE_AMOUNT * sinf(bgAnimTime * BG_PULSE_SPEED);

        AEMtx33 s, t, r;
        AEMtx33Scale(&s, BG_WIDTH_BASE * pulse, BG_HEIGHT_BASE * pulse);

        AEMtx33Trans(&t, BG_DRIFT_X_AMP * sinf(bgAnimTime * BG_DRIFT_X_SPEED), BG_DRIFT_Y_AMP * cosf(bgAnimTime * BG_DRIFT_Y_SPEED));

        AEMtx33Concat(&r, &t, &s);
        AEGfxSetTransform(r.m);
        AEGfxMeshDraw(pMeshBackground, AE_GFX_MDM_TRIANGLES);
    }

    if (titleFont >= 0) {
        PrintText(titleFont, "KABOOM ARENA", TITLE_TEXT_X, TITLE_TEXT_Y);
=======
    // ---> THE FIX: Draw the dynamic live game background! <---
    Environment_Draw();

    if (titleFont >= 0) {
        AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
        AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
        AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
        AEGfxPrint(titleFont, "KABOOM ARENA", TITLE_TEXT_X, TITLE_TEXT_Y, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
>>>>>>> Stashed changes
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
<<<<<<< Updated upstream
    DrawMenuButton(exitButtonPos, exitH);
=======
    DrawMenuButton(exitButtonPos, exitH); // Make sure the actual Exit button draws
>>>>>>> Stashed changes

    // --- Centered Button Text ---
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);

    float normalizedBob = BOB_AMPLITUDE / HALF_SCREEN_H;
    float startBob = startH ? sinf(bgAnimTime * BOB_SPEED) * normalizedBob : 0.0f;
    float loadBob = loadH ? sinf(bgAnimTime * BOB_SPEED) * normalizedBob : 0.0f;
    float optBob = optH ? sinf(bgAnimTime * BOB_SPEED) * normalizedBob : 0.0f;
    float exitBob = exitH ? sinf(bgAnimTime * BOB_SPEED) * normalizedBob : 0.0f;

    // Print text with the dialed-in offsets
<<<<<<< Updated upstream
    PrintText(gFont, "START GAME", TEXT_X_START, (startButtonPos.y / HALF_SCREEN_H) + TEXT_Y_ADJUST + startBob);
    PrintText(gFont, "HOW TO PLAY", TEXT_X_HTP, (howToPlayButtonPos.y / HALF_SCREEN_H) + TEXT_Y_ADJUST + loadBob);
    PrintText(gFont, "SETTINGS", TEXT_X_OPT, (settingsButtonPos.y / HALF_SCREEN_H) + TEXT_Y_ADJUST + optBob);
    PrintText(gFont, "EXIT", TEXT_X_EXIT, (exitButtonPos.y / HALF_SCREEN_H) + TEXT_Y_ADJUST + exitBob);

    if (showConfirm) {
        // --- DRAW OVERLAY (Dim the background) ---
        AEGfxSetRenderMode(AE_GFX_RM_COLOR);
        AEGfxSetBlendMode(AE_GFX_BM_BLEND);
        DrawMesh(overlayMesh, { 0, 0 }, FULL_SCREEN_W, FULL_SCREEN_H);

        // --- DRAW CONFIRMATION BOX ---
        DrawMesh(confirmBoxMesh, { 0, 0 }, CONFIRM_BOX_W, CONFIRM_BOX_H);

        // --- DRAW BUTTONS ---
        AEVec2 cursor = GetCursorPosition();
        DrawButton(normalButton, hoverButton, yesBtnPos, IsHover(cursor, yesBtnPos));
        DrawButton(normalButton, hoverButton, noBtnPos, IsHover(cursor, noBtnPos));

        // --- DRAW TEXT ---
        AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);

        // Warning Text
        PrintText(cfmFont, "CLOSE GAME?", CONFIRM_TITLE_X, CONFIRM_TITLE_Y, 1, 1, 1);

        // Button Labels (Using black text for readability on buttons)
        PrintText(cfmFont, "YES", (yesBtnPos.x / SCREEN_HALF_W) + YES_LABEL_OFFSET_X, (yesBtnPos.y / SCREEN_HALF_H) + YES_LABEL_OFFSET_Y, 0, 0, 0);
        PrintText(cfmFont, "NO", (noBtnPos.x / SCREEN_HALF_W) + NO_LABEL_OFFSET_X, (noBtnPos.y / SCREEN_HALF_H) + NO_LABEL_OFFSET_Y, 0, 0, 0);
    }
=======
    PrintText(gFont, "START GAME", TEXT_X_START, (startButtonPos.y / 450.0f) + TEXT_Y_ADJUST + startBob);
    PrintText(gFont, "HOW TO PLAY", TEXT_X_HTP, (howToPlayButtonPos.y / 450.0f) + TEXT_Y_ADJUST + loadBob);
    PrintText(gFont, "SETTINGS", TEXT_X_OPT, (settingsButtonPos.y / 450.0f) + TEXT_Y_ADJUST + optBob);

    // Fixed the text Y-position mapping for the EXIT button!
    PrintText(gFont, "EXIT", TEXT_X_OPT, (exitButtonPos.y / 450.0f) + TEXT_Y_ADJUST + exitBob);
>>>>>>> Stashed changes
}

void MainMenu_Free() {
    AEGfxMeshFree(pMeshNormal);
    AEGfxMeshFree(pMeshHover);
    AEGfxMeshFree(pMeshBorder);
    AEGfxDestroyFont(gFont);
    AEGfxDestroyFont(titleFont);
}