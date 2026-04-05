//Nichelle
#include <crtdbg.h>
#include "AEEngine.h"
#include "AEInput.h"
#include "AEGraphics.h"
#include "AEMath.h"
#include "Utils.hpp"
#include "Main.hpp"
#include "SFX.hpp"
#include "Settings.hpp"
#include <math.h>

// Global UI Constants

// Screen & Math
const float SCREEN_HALF_W = 800.0f;
const float SCREEN_HALF_H = 450.0f;
const float FULL_SCREEN_W = 1600.0f;
const float FULL_SCREEN_H = 900.0f;

// Colors
const float BG_R = 0.1f, BG_G = 0.1f, BG_B = 0.2f;
const unsigned int COLOR_CONFIRM_BOX = 0xFF333344;
const unsigned int COLOR_OVERLAY = 0xAA000000;

// Matching Menu Style Constants
const unsigned int MENU_BTN_NORMAL = 0xFFB250A4;
const unsigned int MENU_BTN_HOVER = 0xFFD16ABF;
const unsigned int MENU_BTN_BORDER = 0xFF000000;

const float BTN_WIDTH = 340.0f;
const float BTN_HEIGHT = 70.0f;
const float BTN_RADIUS = 30.0f;
const float BORDER_SIZE = 5.0f;

const float BOB_SPEED = 8.0f;
const float BOB_AMPLITUDE = 5.0f;

// Fonts
const int FONT_SIZE_BODY = 23;
const int FONT_SIZE_TITLE = 70;
const int FONT_SIZE_SUB = 19;
const int FONT_SIZE_CFM = 23;
const float TEXT_Y_ADJUST = -0.035f;
const float LABEL_OFFSET_Y = 0.15f;

// Layout Offsets
const float TITLE_X = -0.34f;
const float TITLE_Y = 0.60f;

const float BGM_TEXT_X = -0.23f;
const float EFFECTS_TEXT_X = -0.19f;
const float BACK_TEXT_X = -0.05f;
const float HTP_TEXT_X = -0.13f;
const float MENU_TEXT_X = -0.05f;

// Sliders 
const float SLIDER_WIDTH = 400.0f;
const float SLIDER_HEIGHT = 20.0f;
const float KNOB_WIDTH = 20.0f;
const float KNOB_HEIGHT = 40.0f;
const float HALF_DIVISOR = 2.0f;

const float BGM_SLIDER_Y = 50.0f;
const float EFFECTS_SLIDER_Y = -100.0f;
const float BACK_BTN_Y = -220.0f;
const float HTP_BTN_Y = -320.0f;
const float MENU_BTN_Y = -320.0f;

// Confirmation Window
const float CONFIRM_BOX_W = 600.0f;
const float CONFIRM_BOX_H = 300.0f;
const float YES_BTN_X = -150.0f;
const float NO_BTN_X = 150.0f;
const float CONFIRM_BTNS_Y = -50.0f;

const float CONFIRM_TITLE_X = -0.17f;
const float CONFIRM_TITLE_Y = 0.15f;
const float CONFIRM_SUB_X = -0.35f;
const float CONFIRM_SUB_Y = 0.05f;
const float YES_LABEL_OFFSET_X = -0.04f;
const float YES_LABEL_OFFSET_Y = -0.03f;
const float NO_LABEL_OFFSET_X = -0.03f;
const float NO_LABEL_OFFSET_Y = -0.03f; 

// Dynamic Text Positioning
const float BGM_LABEL_Y = (BGM_SLIDER_Y / SCREEN_HALF_H) + LABEL_OFFSET_Y;
const float EFFECTS_LABEL_Y = (EFFECTS_SLIDER_Y / SCREEN_HALF_H) + LABEL_OFFSET_Y;

// Internal Variables

extern GameState nextState, currentState, prevState;
static s8 fontBody = -1, fontTitle = -1, fontSub = -1, cfmFont = -1; 

// Specific meshes for the sliders so they don't stretch the rounded button corners
static AEGfxVertexList* pMeshSliderTrack = nullptr;
static AEGfxVertexList* pMeshSliderKnob = nullptr;

// Rounded meshes for interactive buttons
static AEGfxVertexList* pMeshBtnNormal = nullptr;
static AEGfxVertexList* pMeshBtnHover = nullptr;
static AEGfxVertexList* pMeshBtnBorder = nullptr;

// Standard meshes for confirmation prompt buttons
static AEGfxVertexList* normalButton = nullptr;
static AEGfxVertexList* hoverButton = nullptr; 

static AEVec2 sliderPosBGM = { 0.0f, BGM_SLIDER_Y };
static AEVec2 sliderPosEffects = { 0.0f, EFFECTS_SLIDER_Y };
static AEVec2 backButtonPos = { 0.0f, BACK_BTN_Y };
static AEVec2 menuButtonPos = { 0.0f, MENU_BTN_Y };

static bool prevHoverBack = false;
static bool prevHoverMenu = false;

static bool showConfirm = false;
static AEVec2 yesBtnPos = { YES_BTN_X, CONFIRM_BTNS_Y };
static AEVec2 noBtnPos = { NO_BTN_X, CONFIRM_BTNS_Y };

// For the dimming effect and pop-up
static AEGfxVertexList* confirmBoxMesh = nullptr;
static AEGfxVertexList* overlayMesh = nullptr;

static float animationTime = 0.0f;

// Helper Functions

AEGfxVertexList* CreateSettingsRoundedMesh(float width, float height, float radius, unsigned int color)
{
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

static void DrawSettingsStyledButton(AEVec2 pos, bool isHovered) {
    float bobOffset = isHovered ? sinf(animationTime * BOB_SPEED) * BOB_AMPLITUDE : 0.0f;
    AEMtx33 scale, trans, res;
    AEMtx33Scale(&scale, 1.0f, 1.0f);
    AEMtx33Trans(&trans, pos.x, pos.y + bobOffset);
    AEMtx33Concat(&res, &trans, &scale);
    AEGfxSetTransform(res.m);

    AEGfxMeshDraw(pMeshBtnBorder, AE_GFX_MDM_TRIANGLES);
    if (isHovered) AEGfxMeshDraw(pMeshBtnHover, AE_GFX_MDM_TRIANGLES);
    else AEGfxMeshDraw(pMeshBtnNormal, AE_GFX_MDM_TRIANGLES);
}

// System Functions

void Settings_Load() {
    // Sliders
    pMeshSliderTrack = sqrMesh(MENU_BTN_HOVER);
    pMeshSliderKnob = sqrMesh(MENU_BTN_NORMAL);

    // Rounded Buttons
    pMeshBtnNormal = CreateSettingsRoundedMesh(BTN_WIDTH, BTN_HEIGHT, BTN_RADIUS, MENU_BTN_NORMAL);
    pMeshBtnHover = CreateSettingsRoundedMesh(BTN_WIDTH, BTN_HEIGHT, BTN_RADIUS, MENU_BTN_HOVER);
    pMeshBtnBorder = CreateSettingsRoundedMesh(BTN_WIDTH + BORDER_SIZE, BTN_HEIGHT + BORDER_SIZE, BTN_RADIUS, MENU_BTN_BORDER);

    // Confirmation pop-up
    confirmBoxMesh = sqrMesh(COLOR_CONFIRM_BOX);
    overlayMesh = sqrMesh(COLOR_OVERLAY);
    normalButton = sqrMesh(normalCol);
    hoverButton = sqrMesh(hoverCol);

    fontBody = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_BODY);
    fontTitle = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_TITLE);
    fontSub = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_SUB);
    cfmFont = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_CFM);

    animationTime = 0.0f;
}

void Settings_Update() {
    outOfSettings(); // Global hotkey check

    extern float g_dt;
    animationTime += g_dt;

    AEVec2 cursor = GetCursorPosition();
    bool click = AEInputCheckCurr(AEVK_LBUTTON);

    if (!showConfirm) {
        if (UpdateSlider(cursor, click, sliderPosBGM, SLIDER_WIDTH, SLIDER_HEIGHT, gBGMVolume)) {
            AEAudioSetGroupVolume(bgmGroup, gBGMVolume);
        }
        UpdateSlider(cursor, click, sliderPosEffects, SLIDER_WIDTH, SLIDER_HEIGHT, gEffectsVolume);

        if (AEInputCheckReleased(AEVK_LBUTTON) && IsHover(cursor, sliderPosEffects, SLIDER_WIDTH, SLIDER_HEIGHT)) {
            SFX_Play(SFX_HOVER); // Play a test sound when letting go of the effects slider
        }

        bool hoverBack = IsHover(cursor, backButtonPos);
        if (hoverBack && !prevHoverBack) SFX_Play(SFX_HOVER);
        prevHoverBack = hoverBack;

        bool hoverMenu = IsHover(cursor, menuButtonPos);
        if (hoverMenu && !prevHoverMenu) SFX_Play(SFX_HOVER);
        prevHoverMenu = hoverMenu;

        if (hoverBack && AEInputCheckTriggered(AEVK_LBUTTON)) {
            SFX_Play(SFX_HOVER);
            nextState = prevState;
        }
        else if (hoverMenu && AEInputCheckTriggered(AEVK_LBUTTON)) {
            SFX_Play(SFX_HOVER);
            showConfirm = true; // Open the warning window
        }
    }
    else {
        // Confirmation Window Interactions
        if (IsHover(cursor, yesBtnPos) && click) {
            SFX_Play(SFX_HOVER);
            showConfirm = false;
            nextState = GS_MENU; // Go to menu (Progress lost)
        }

        if (IsHover(cursor, noBtnPos) && click) {
            SFX_Play(SFX_HOVER);
            showConfirm = false; // Stay in settings
        }

        if (AEInputCheckTriggered(AEVK_ESCAPE)) {
            showConfirm = false;
        }
    }
}

void Settings_Draw() {
    AEGfxSetBackgroundColor(BG_R, BG_G, BG_B);

    // Ensure transparency works even on first launch
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    // Title
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    if (fontTitle >= 0) PrintText(fontTitle, "SETTINGS", TITLE_X, TITLE_Y);

    AEVec2 cursor = GetCursorPosition();

    // Standard Layout (Accessed from Main Menu or Game Over)
    if (prevState != GS_MENU) {

        // Draw Sliders 
        AEGfxSetRenderMode(AE_GFX_RM_COLOR);
        AEGfxTextureSet(nullptr, 0, 0);
        DrawMesh(pMeshSliderTrack, sliderPosBGM, SLIDER_WIDTH, SLIDER_HEIGHT);
        DrawMesh(pMeshSliderTrack, sliderPosEffects, SLIDER_WIDTH, SLIDER_HEIGHT);

        // BGM Knob
        AEVec2 knobBGM = { sliderPosBGM.x - SLIDER_WIDTH / HALF_DIVISOR + gBGMVolume * SLIDER_WIDTH, sliderPosBGM.y };
        DrawMesh(pMeshSliderKnob, knobBGM, KNOB_WIDTH, KNOB_HEIGHT);

        // Effects Knob
        AEVec2 knobEffects = { sliderPosEffects.x - SLIDER_WIDTH / HALF_DIVISOR + gEffectsVolume * SLIDER_WIDTH, sliderPosEffects.y };
        DrawMesh(pMeshSliderKnob, knobEffects, KNOB_WIDTH, KNOB_HEIGHT);

        // Draw Interactive Styled Buttons
        AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f); // Reset tint for vertex colors
        bool hoverBack = IsHover(cursor, backButtonPos);
        bool hoverMenu = IsHover(cursor, menuButtonPos);

        DrawSettingsStyledButton(backButtonPos, hoverBack);
        DrawSettingsStyledButton(menuButtonPos, hoverMenu);

        // Text Overlays
        AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
        PrintText(fontBody, "Background Music:", BGM_TEXT_X, BGM_LABEL_Y);
        PrintText(fontBody, "Sound Effects:", EFFECTS_TEXT_X, EFFECTS_LABEL_Y);

        // Sync text bobbing with the button visual bobbing
        float backBob = hoverBack ? (sinf(animationTime * BOB_SPEED) * BOB_AMPLITUDE / SCREEN_HALF_H) : 0.0f;
        float menuBob = hoverMenu ? (sinf(animationTime * BOB_SPEED) * BOB_AMPLITUDE / SCREEN_HALF_H) : 0.0f;

        float backTextY = (backButtonPos.y / SCREEN_HALF_H) + TEXT_Y_ADJUST + backBob;
        PrintText(fontBody, "Back", BACK_TEXT_X, backTextY, 1.0f, 1.0f, 1.0f);

        float menuTextY = (menuButtonPos.y / SCREEN_HALF_H) + TEXT_Y_ADJUST + menuBob;
        PrintText(fontBody, "Menu", MENU_TEXT_X, menuTextY, 1.0f, 1.0f, 1.0f);

        // Pop-Up Overlay (Only draws if triggered)
        if (showConfirm) {
            AEGfxSetRenderMode(AE_GFX_RM_COLOR);
            AEGfxSetBlendMode(AE_GFX_BM_BLEND);

            // Dim background
            DrawMesh(overlayMesh, { 0, 0 }, FULL_SCREEN_W, FULL_SCREEN_H);

            // Window Box
            DrawMesh(confirmBoxMesh, { 0, 0 }, CONFIRM_BOX_W, CONFIRM_BOX_H);

            // Pop-Up Buttons (Matching MainMenu standard)
            AEVec2 confirmCursor = GetCursorPosition();
            DrawButton(normalButton, hoverButton, yesBtnPos, IsHover(confirmCursor, yesBtnPos));
            DrawButton(normalButton, hoverButton, noBtnPos, IsHover(confirmCursor, noBtnPos));

            // Pop-up Text (Matching MainMenu logic)
            AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);

            PrintText(cfmFont, "EXIT TO MENU?", CONFIRM_TITLE_X, CONFIRM_TITLE_Y, 1, 1, 1);
            PrintText(fontSub, "Current progress will be lost!", CONFIRM_SUB_X, CONFIRM_SUB_Y, 1, 0, 0);

            // Print Labels in Black (0,0,0) as per MainMenu logic
            PrintText(cfmFont, "YES", (yesBtnPos.x / SCREEN_HALF_W) + YES_LABEL_OFFSET_X, (yesBtnPos.y / SCREEN_HALF_H) + YES_LABEL_OFFSET_Y, 0, 0, 0);
            PrintText(cfmFont, "NO", (noBtnPos.x / SCREEN_HALF_W) + NO_LABEL_OFFSET_X, (noBtnPos.y / SCREEN_HALF_H) + NO_LABEL_OFFSET_Y, 0, 0, 0);
        }
    }

    else {

        // Draw Sliders 
        AEGfxSetRenderMode(AE_GFX_RM_COLOR);
        AEGfxTextureSet(nullptr, 0, 0);
        DrawMesh(pMeshSliderTrack, sliderPosBGM, SLIDER_WIDTH, SLIDER_HEIGHT);
        DrawMesh(pMeshSliderTrack, sliderPosEffects, SLIDER_WIDTH, SLIDER_HEIGHT);

        AEVec2 knobBGM = { sliderPosBGM.x - SLIDER_WIDTH / HALF_DIVISOR + gBGMVolume * SLIDER_WIDTH, sliderPosBGM.y };
        DrawMesh(pMeshSliderKnob, knobBGM, KNOB_WIDTH, KNOB_HEIGHT);

        AEVec2 knobEffects = { sliderPosEffects.x - SLIDER_WIDTH / HALF_DIVISOR + gEffectsVolume * SLIDER_WIDTH, sliderPosEffects.y };
        DrawMesh(pMeshSliderKnob, knobEffects, KNOB_WIDTH, KNOB_HEIGHT);

        // Draw Interactive Back Button
        AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
        bool hoverBack = IsHover(cursor, backButtonPos);
        DrawSettingsStyledButton(backButtonPos, hoverBack);

        // Text Overlays
        AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
        PrintText(fontBody, "Background Music:", BGM_TEXT_X, BGM_LABEL_Y);
        PrintText(fontBody, "Sound Effects:", EFFECTS_TEXT_X, EFFECTS_LABEL_Y);

        float backBob = hoverBack ? (sinf(animationTime * BOB_SPEED) * BOB_AMPLITUDE / SCREEN_HALF_H) : 0.0f;
        float backTextY = (backButtonPos.y / SCREEN_HALF_H) + TEXT_Y_ADJUST + backBob;

        PrintText(fontBody, "Back", BACK_TEXT_X, backTextY, 1.0f, 1.0f, 1.0f);
    }

    AEGfxTextureSet(nullptr, 0, 0);
}

void Settings_Unload() {
    if (pMeshSliderTrack) AEGfxMeshFree(pMeshSliderTrack);
    if (pMeshSliderKnob) AEGfxMeshFree(pMeshSliderKnob);

    if (pMeshBtnNormal) AEGfxMeshFree(pMeshBtnNormal);
    if (pMeshBtnHover) AEGfxMeshFree(pMeshBtnHover);
    if (pMeshBtnBorder) AEGfxMeshFree(pMeshBtnBorder);

    if (normalButton) AEGfxMeshFree(normalButton);
    if (hoverButton) AEGfxMeshFree(hoverButton);

    if (confirmBoxMesh) AEGfxMeshFree(confirmBoxMesh);
    if (overlayMesh) AEGfxMeshFree(overlayMesh);

    if (fontBody >= 0) AEGfxDestroyFont(fontBody);
    if (fontTitle >= 0) AEGfxDestroyFont(fontTitle);
    if (fontSub >= 0) AEGfxDestroyFont(fontSub);
    if (cfmFont >= 0) AEGfxDestroyFont(cfmFont);
}