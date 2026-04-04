#include <crtdbg.h>
#include "AEEngine.h"
#include "AEInput.h"
#include "AEGraphics.h"
#include "AEMath.h"
#include "Utils.hpp"
#include "Main.hpp"
#include "SFX.hpp"
#include "Settings.hpp"

// ========================================================
//                  GLOBAL UI CONSTANTS
// ========================================================

// --- Screen & Math ---
const float SCREEN_HALF_W = 800.0f;
const float SCREEN_HALF_H = 450.0f;
const float FULL_SCREEN_W = 1600.0f;
const float FULL_SCREEN_H = 900.0f;

// --- Colors (Dark Blue Background) ---
const float BG_R = 0.1f, BG_G = 0.1f, BG_B = 0.2f;
const unsigned int COLOR_CONFIRM_BOX = 0xFF333344;
const unsigned int COLOR_OVERLAY = 0xAA000000;

// --- Fonts ---
const int FONT_SIZE_BODY = 23;
const int FONT_SIZE_TITLE = 70;
const int FONT_SIZE_SUB = 19;
const float TEXT_Y_ADJUST = -0.025f;
const float LABEL_OFFSET_Y = 0.15f;  // Space between slider and its label

// --- Layout Offsets ---
const float TITLE_X = -0.34f;
const float TITLE_Y = 0.60f;

const float BGM_TEXT_X = -0.23f;
const float EFFECTS_TEXT_X = -0.19f;
const float BACK_TEXT_X = -0.05f;
const float HTP_TEXT_X = -0.13f;
const float MENU_TEXT_X = -0.05f;

// --- Sliders & Buttons ---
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

// --- Confirmation Window ---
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

// --- Dynamic Text Positioning ---
const float BGM_LABEL_Y = (BGM_SLIDER_Y / SCREEN_HALF_H) + LABEL_OFFSET_Y;
const float EFFECTS_LABEL_Y = (EFFECTS_SLIDER_Y / SCREEN_HALF_H) + LABEL_OFFSET_Y;

// ========================================================
//                  INTERNAL VARIABLES
// ========================================================

extern GameState nextState, currentState, prevState;
static s8 fontBody = -1, fontTitle = -1, fontSub = -1;
static AEGfxVertexList* normalButton = nullptr;
static AEGfxVertexList* hoverButton = nullptr;

static AEVec2 sliderPosBGM = { 0.0f, BGM_SLIDER_Y };
static AEVec2 sliderPosEffects = { 0.0f, EFFECTS_SLIDER_Y };
static AEVec2 backButtonPos = { 0.0f, BACK_BTN_Y };
static AEVec2 menuButtonPos = { 0.0f, MENU_BTN_Y };
static bool prevHoverBack = false;
static bool prevHoverMenu = false;

static bool showConfirm = false; // Controls if the window is visible
static AEVec2 yesBtnPos = { YES_BTN_X, CONFIRM_BTNS_Y };
static AEVec2 noBtnPos = { NO_BTN_X, CONFIRM_BTNS_Y };

// For the dimming effect
static AEGfxVertexList* confirmBoxMesh = nullptr;
static AEGfxVertexList* overlayMesh = nullptr;

// ---------------------------------------------------------------------------

void Settings_Load() {
    normalButton = sqrMesh(normalCol);
    hoverButton = sqrMesh(hoverCol);
    fontBody = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_BODY);
    fontTitle = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_TITLE);
    fontSub = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_SUB);
    confirmBoxMesh = sqrMesh(COLOR_CONFIRM_BOX);
    overlayMesh = sqrMesh(COLOR_OVERLAY);
}

void Settings_Update() {
    outOfSettings();
    AEVec2 cursor = GetCursorPosition();
    bool click = AEInputCheckCurr(AEVK_LBUTTON);

    if (!showConfirm) {
        if (UpdateSlider(cursor, click, sliderPosBGM, SLIDER_WIDTH, SLIDER_HEIGHT, gBGMVolume)) {
            AEAudioSetGroupVolume(bgmGroup, gBGMVolume);
        }
        UpdateSlider(cursor, click, sliderPosEffects, SLIDER_WIDTH, SLIDER_HEIGHT, gEffectsVolume);

        if (AEInputCheckReleased(AEVK_LBUTTON) && IsHover(cursor, sliderPosEffects, SLIDER_WIDTH, SLIDER_HEIGHT)) {
            SFX_Play(SFX_HOVER);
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
            showConfirm = true;
        }
    }
    else {
        if (IsHover(cursor, yesBtnPos) && click) {
            SFX_Play(SFX_HOVER);
            showConfirm = false;
            nextState = GS_MENU; // Go to menu (Progress lost)
        }

        if (IsHover(cursor, noBtnPos) && click) {
            SFX_Play(SFX_HOVER);
            showConfirm = false; // Stay in settings
        }

        // Close prompt if ESC is pressed
        if (AEInputCheckTriggered(AEVK_ESCAPE)) {
            showConfirm = false;
        }
    }
}

void Settings_Draw() {
    AEGfxSetBackgroundColor(BG_R, BG_G, BG_B);

    // Ensure transparency works even on first launch
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    // Draw Title
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    if (fontTitle >= 0) PrintText(fontTitle, "SETTINGS", TITLE_X, TITLE_Y);

    AEVec2 cursor = GetCursorPosition();

    if (prevState != GS_MENU) {
        // Draw Sliders and Buttons (Shapes)
        AEGfxSetRenderMode(AE_GFX_RM_COLOR);
        DrawMesh(normalButton, sliderPosBGM, SLIDER_WIDTH, SLIDER_HEIGHT);
        DrawMesh(normalButton, sliderPosEffects, SLIDER_WIDTH, SLIDER_HEIGHT);

        // BGM Knob
        AEVec2 knobBGM = { sliderPosBGM.x - SLIDER_WIDTH / HALF_DIVISOR + gBGMVolume * SLIDER_WIDTH, sliderPosBGM.y };
        DrawMesh(hoverButton, knobBGM, KNOB_WIDTH, KNOB_HEIGHT);

        // Effects Knob
        AEVec2 knobEffects = { sliderPosEffects.x - SLIDER_WIDTH / HALF_DIVISOR + gEffectsVolume * SLIDER_WIDTH, sliderPosEffects.y };
        DrawMesh(hoverButton, knobEffects, KNOB_WIDTH, KNOB_HEIGHT);

        DrawButton(normalButton, hoverButton, backButtonPos, IsHover(cursor, backButtonPos));
        DrawButton(normalButton, hoverButton, menuButtonPos, IsHover(cursor, menuButtonPos));

        // Draw Text Overlay
        AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
        PrintText(fontBody, "Background Music:", BGM_TEXT_X, BGM_LABEL_Y);
        PrintText(fontBody, "Sound Effects:", EFFECTS_TEXT_X, EFFECTS_LABEL_Y);

        float backTextY = (backButtonPos.y / SCREEN_HALF_H) + TEXT_Y_ADJUST;
        PrintText(fontBody, "Back", BACK_TEXT_X, backTextY);

        float menuTextY = (menuButtonPos.y / SCREEN_HALF_H + TEXT_Y_ADJUST);
        PrintText(fontBody, "Menu", MENU_TEXT_X, menuTextY);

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
            PrintText(fontBody, "EXIT TO MENU?", CONFIRM_TITLE_X, CONFIRM_TITLE_Y, 1, 1, 1);
            PrintText(fontSub, "Current progress will be lost!", CONFIRM_SUB_X, CONFIRM_SUB_Y, 1, 0, 0); // Red warning

            // Button Labels (Using black text for readability on buttons)
            PrintText(fontBody, "YES", (yesBtnPos.x / SCREEN_HALF_W) + YES_LABEL_OFFSET_X, (yesBtnPos.y / SCREEN_HALF_H) + YES_LABEL_OFFSET_Y, 0, 0, 0);
            PrintText(fontBody, "NO", (noBtnPos.x / SCREEN_HALF_W) + NO_LABEL_OFFSET_X, (noBtnPos.y / SCREEN_HALF_H) + NO_LABEL_OFFSET_Y, 0, 0, 0);
        }
    }
    else {
        // Draw Sliders and Buttons (Shapes)
        AEGfxSetRenderMode(AE_GFX_RM_COLOR);
        DrawMesh(normalButton, sliderPosBGM, SLIDER_WIDTH, SLIDER_HEIGHT);
        DrawMesh(normalButton, sliderPosEffects, SLIDER_WIDTH, SLIDER_HEIGHT);

        // BGM Knob
        AEVec2 knobBGM = { sliderPosBGM.x - SLIDER_WIDTH / HALF_DIVISOR + gBGMVolume * SLIDER_WIDTH, sliderPosBGM.y };
        DrawMesh(hoverButton, knobBGM, KNOB_WIDTH, KNOB_HEIGHT);

        // Effects Knob
        AEVec2 knobEffects = { sliderPosEffects.x - SLIDER_WIDTH / HALF_DIVISOR + gEffectsVolume * SLIDER_WIDTH, sliderPosEffects.y };
        DrawMesh(hoverButton, knobEffects, KNOB_WIDTH, KNOB_HEIGHT);

        DrawButton(normalButton, hoverButton, backButtonPos, IsHover(cursor, backButtonPos));

        // Draw Text Overlay
        AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
        PrintText(fontBody, "Background Music:", BGM_TEXT_X, BGM_LABEL_Y);
        PrintText(fontBody, "Sound Effects:", EFFECTS_TEXT_X, EFFECTS_LABEL_Y);

        float backTextY = (backButtonPos.y / SCREEN_HALF_H) + TEXT_Y_ADJUST;
        PrintText(fontBody, "Back", BACK_TEXT_X, backTextY, 1.0f, 1.0f, 1.0f);
    }

    AEGfxTextureSet(nullptr, 0, 0);
}

void Settings_Unload() {
    if (normalButton) AEGfxMeshFree(normalButton);
    if (hoverButton) AEGfxMeshFree(hoverButton);
    if (fontBody >= 0) AEGfxDestroyFont(fontBody);
    if (fontTitle >= 0) AEGfxDestroyFont(fontTitle);
}