#include <crtdbg.h>
#include "AEEngine.h"
#include "AEInput.h"
#include "AEGraphics.h"
#include "Utils.hpp"
#include "Main.hpp"
#include "SFX.hpp"          
#include "HowToPlay.hpp"

// ========================================================
//                  GLOBAL UI CONSTANTS
// ========================================================

// --- Screen & Math ---
const float SCREEN_HALF_W = 800.0f;
const float SCREEN_HALF_H = 450.0f;

// --- Colors & Alpha Values ---
const float BG_R = 0.1f, BG_G = 0.1f, BG_B = 0.2f;
const float TRACK_COLOR[4] = { 0.15f, 0.15f, 0.20f, 0.8f };
const float THUMB_COLOR[4] = { 0.95f, 0.45f, 0.87f, 1.0f };
const float COLOR_WHITE = 1.0f;
const float COLOR_BLACK = 0.0f;
const float COLOR_RED_DARK = 0.7f;

// --- Fonts ---
const int FONT_SIZE_BODY = 23;
const int FONT_SIZE_WARNING = 18;
const int FONT_SIZE_TITLE = 70;
const float TEXT_Y_ADJUST = -0.025f;

// --- Scrolling ---
const float SCROLL_SPEED = 0.1f;
const float MAX_SCROLL = 1.0f;

// --- Section Anchors (Y-Axis) ---
const float TITLE_Y = 0.70f;
const float GOAL_START_Y = 0.5f;
const float CONTROLS_START_Y = 0.07f;
const float CONTROLS_BASE_Y = -110.0f;
const float ESC_Y = -300.0f;
const float ITEMS_TITLE_OFFSET = 230.0f;
const float WARNING_TITLE_Y = -680.0f;
const float BACK_BTN_BASE_Y = -830.0f;

// --- Layout Offsets (X-Axis) ---
const float TITLE_X = -0.45f;
const float GOAL_X = -0.4f;
const float CONTROLS_X = -0.12f;
const float CONTROLS_SUB_X = -0.6f;
const float ESC_X = -0.77f;
const float ITEMS_X = -0.21f;
const float WARNING_TITLE_X = -0.8f;
const float BACK_TEXT_X = -0.05f;
const float SPRINT_HINT_X = -0.55f;
const float HINT_PROMPT_Y_OFFSET = -0.05f;

// --- Instructional Text ---
const char* ESC_INSTRUCTION = "Press 'Esc' to access Settings in-game or return to the previous page.";
const char* SPRINT_HINT = "Double press in-game to sprint in this direction!";
const char* SLAM_HINT = "Double press in-game slam into the ground!";
const char* JUMP_HINT = "Press once to Jump and twice to Double Jump!";
const char* HINT_PROMPT = "(Press keys on your keyboard to reveal special moves!)";

// --- Interactive Keys Visuals ---
const float KEY_SIZE = 60.0f;
const float KEY_GAP = 70.0f;
const float SPACEBAR_W = 450.0f;
const float SPACEBAR_H = 50.0f;
const float WASD_CLUSTER_X = -120.0f;
const float ARROW_CLUSTER_X = 120.0f;
const float SPRINT_HINT_Y_OFFSET = -135.0f;

const float CHAR_OFFSET_X = -0.015f;
const float SPACE_OFFSET_X = -0.075f;

// --- Item Grid System ---
const float ITEM_ICON_SIZE = 60.0f;
const float GRID_ROW_1_OFFSET = 80.0f;
const float GRID_ROW_2_OFFSET = 160.0f;

const float GRID_COL_1_X = -420.0f;
const float GRID_COL_1_TEXT = -0.43f;
const float GRID_COL_2_X = 100.0f;
const float GRID_COL_2_TEXT = 0.18f;

// --- Scrollbar UI ---
const float SCROLLBAR_X = 770.0f;
const float SCROLLBAR_WIDTH = 12.0f;
const float TRACK_HEIGHT = 600.0f;
const float THUMB_HEIGHT = 100.0f;
const float THUMB_MAX_Y = 250.0f;
const float THUMB_TRAVEL_DIST = 500.0f;

// --- Animation Settings ---
const float ANIM_FRAME_TIME = 0.1f;
const float ANIM_MESH_COLS = 2.0f;
const float ANIM_MESH_ROWS = 1.0f;
const int HAZARD_FRAME_SPEED = 10;

// ========================================================
//                  VARIABLES & ARRAYS
// ========================================================

static const int textCountGoal = 5;
static const char* goalTexts[textCountGoal] = {
    "Goal:",
    "Survive as long as you can!",
    "Avoid hazards and enemies,",
    "Collect powerups to help you!",
    "Be quick and don't fall..."
};

static s8 gFont = -1;
static s8 warningFont = -1;
static s8 titleFont = -1;

static AEGfxVertexList* normalButton = nullptr;
static AEGfxVertexList* hoverButton = nullptr;
static AEGfxVertexList* whiteMesh = nullptr;

static float scrollAmount = 0.0f;
static bool prevHoverBack = false;

static AEGfxTexture* pTexShieldIcon = nullptr;
static AEGfxTexture* pTexShieldAnim = nullptr;
static AEGfxTexture* pTexSneaker = nullptr;
static AEGfxTexture* pTexHourglass = nullptr;
static AEGfxTexture* pTexHazardCycle = nullptr;
static AEGfxVertexList* pMeshAnim = nullptr;

static float globalAnimTimer = 0.0f;
static int globalAnimFrame = 0;

// ========================================================
//                  HELPER FUNCTIONS
// ========================================================

static void DrawInteractiveKey(const char* label, AEVec2 worldPos, float width, float height, bool isPressed, float textOffsetX) {
    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    AEGfxTextureSet(nullptr, 0, 0);
    AEGfxSetColorToMultiply(COLOR_WHITE, COLOR_WHITE, COLOR_WHITE, COLOR_WHITE);

    DrawButton(normalButton, hoverButton, worldPos, isPressed, width, height);

    float ndcX = (worldPos.x / SCREEN_HALF_W) + textOffsetX;
    float ndcY = (worldPos.y / SCREEN_HALF_H) + TEXT_Y_ADJUST;

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    PrintText(gFont, label, ndcX, ndcY, COLOR_WHITE, COLOR_WHITE, COLOR_WHITE);
}

static void DrawHoverSpriteSheet(AEVec2 worldPos, float width, float height, AEGfxTexture* staticIcon, AEGfxTexture* spriteSheet, int columns, int totalFrames)
{
    AEVec2 cursor = GetCursorPosition();

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    AEGfxTextureSet(nullptr, 0, 0);
    AEGfxSetColorToMultiply(COLOR_BLACK, COLOR_BLACK, COLOR_BLACK, COLOR_BLACK);
    DrawMesh(whiteMesh, worldPos, COLOR_BLACK, COLOR_BLACK);

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);
    AEGfxSetColorToMultiply(COLOR_WHITE, COLOR_WHITE, COLOR_WHITE, COLOR_WHITE);
    AEGfxSetColorToAdd(COLOR_BLACK, COLOR_BLACK, COLOR_BLACK, COLOR_BLACK);

    if (spriteSheet != nullptr && pMeshAnim != nullptr)
    {
        int safeFrame = globalAnimFrame % totalFrames;
        int column = safeFrame % columns;
        int row = safeFrame / columns;
        int rowCount = totalFrames / columns;
        if (rowCount == 0) rowCount = 1;

        AEGfxTextureSet(spriteSheet, (float)column * (1.0f / (float)columns), (float)row * (1.0f / (float)rowCount));
        DrawMesh(pMeshAnim, worldPos, width, height);
    }
    else if (staticIcon != nullptr && whiteMesh != nullptr)
    {
        AEGfxTextureSet(staticIcon, 0, 0);
        DrawMesh(whiteMesh, worldPos, width, height);
    }

    AEGfxTextureSet(nullptr, 0, 0);
}

static void DrawCyclingHazard(AEVec2 worldPos, float width, float height, AEGfxTexture* hazardSpriteSheet, int totalHazards)
{
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);
    AEGfxSetColorToMultiply(COLOR_WHITE, COLOR_WHITE, COLOR_WHITE, COLOR_WHITE);

    if (hazardSpriteSheet != nullptr && pMeshAnim != nullptr)
    {
        int currentHazard = (globalAnimFrame / HAZARD_FRAME_SPEED) % totalHazards;
        float uStep = 1.0f / (float)totalHazards;

        AEGfxTextureSet(hazardSpriteSheet, (float)currentHazard * uStep, 1.0f);
        DrawMesh(pMeshAnim, worldPos, width, height);
    }

    AEGfxTextureSet(nullptr, 0, 0);
}

// ========================================================
//                  CORE SYSTEM LOGIC
// ========================================================

void HowToPlay_Load()
{
    normalButton = sqrMesh(normalCol);
    hoverButton = sqrMesh(hoverCol);

    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f, 0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f, 0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    whiteMesh = AEGfxMeshEnd();

    gFont = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_BODY);
    warningFont = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_WARNING);
    titleFont = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_TITLE);

    scrollAmount = 0.0f;
    prevHoverBack = false;

    pTexShieldIcon = AEGfxTextureLoad("Assets/shieldicon.png");
    pTexShieldAnim = AEGfxTextureLoad("Assets/helmetrun.png");
    pTexSneaker = AEGfxTextureLoad("Assets/speed.png");
    pTexHourglass = AEGfxTextureLoad("Assets/PNG/Items/hourglass.png");
    pTexHazardCycle = AEGfxTextureLoad("Assets/hazards.png");

    float u = 1.0f / ANIM_MESH_COLS;
    float v = 1.0f / ANIM_MESH_ROWS;

    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, v, 0.5f, -0.5f, 0xFFFFFFFF, u, v, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, u, v, 0.5f, 0.5f, 0xFFFFFFFF, u, 0.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pMeshAnim = AEGfxMeshEnd();
}

void HowToPlay_Update()
{
    AEVec2 cursor = GetCursorPosition();
    bool click = AEInputCheckTriggered(AEVK_LBUTTON);

    float scrollWorld = scrollAmount * SCREEN_HALF_H;
    AEVec2 scrolledBackBtn = { 0.f, BACK_BTN_BASE_Y + scrollWorld };

    bool hoverBack = IsHover(cursor, scrolledBackBtn);

    if (hoverBack && !prevHoverBack) {
        SFX_Play(SFX_HOVER);
    }
    prevHoverBack = hoverBack;

    if (hoverBack && click) {
        SFX_Play(SFX_HOVER);
        nextState = GS_MENU;
    }

    if (AEInputCheckTriggered(AEVK_ESCAPE)) nextState = prevState;

    s32 scrollDelta = 0;
    AEInputMouseWheelDelta(&scrollDelta);

    if (scrollDelta != 0) {
        scrollAmount -= (float)scrollDelta * SCROLL_SPEED;
    }

    if (scrollAmount < 0.f) scrollAmount = 0.f;
    if (scrollAmount > MAX_SCROLL) scrollAmount = MAX_SCROLL;

    extern float g_dt;
    globalAnimTimer += g_dt;
    if (globalAnimTimer >= ANIM_FRAME_TIME) {
        globalAnimTimer = 0.0f;
        globalAnimFrame++;
    }
}

void HowToPlay_Draw()
{
    if (prevState != GS_PLAYING && prevState != GS_MENU) {
        AEGfxSetBackgroundColor(BG_R, BG_G, BG_B);
    }
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetColorToMultiply(COLOR_WHITE, COLOR_WHITE, COLOR_WHITE, COLOR_WHITE);

    if (titleFont >= 0)
    {
        PrintText(titleFont, "CONTROLS", TITLE_X, TITLE_Y + scrollAmount);
    }

    float scrollWorld = scrollAmount * SCREEN_HALF_H;

    float currentGoalY = GOAL_START_Y + scrollAmount;
    PrintTextGroup(gFont, goalTexts, textCountGoal, GOAL_X, currentGoalY, UILineSpacing);

    float controlsTitleY = CONTROLS_START_Y + scrollAmount;
    PrintText(gFont, "Controls", CONTROLS_X, controlsTitleY);

    PrintText(warningFont, HINT_PROMPT, CONTROLS_SUB_X, controlsTitleY + HINT_PROMPT_Y_OFFSET);

    float keysBaseY = CONTROLS_BASE_Y + scrollWorld;

    // WASD visual keys
    DrawInteractiveKey("W", { WASD_CLUSTER_X, keysBaseY + KEY_GAP }, KEY_SIZE, KEY_SIZE, AEInputCheckCurr(AEVK_W), CHAR_OFFSET_X);
    DrawInteractiveKey("A", { WASD_CLUSTER_X - KEY_GAP, keysBaseY }, KEY_SIZE, KEY_SIZE, AEInputCheckCurr(AEVK_A), CHAR_OFFSET_X);
    DrawInteractiveKey("S", { WASD_CLUSTER_X, keysBaseY }, KEY_SIZE, KEY_SIZE, AEInputCheckCurr(AEVK_S), CHAR_OFFSET_X);
    DrawInteractiveKey("D", { WASD_CLUSTER_X + KEY_GAP, keysBaseY }, KEY_SIZE, KEY_SIZE, AEInputCheckCurr(AEVK_D), CHAR_OFFSET_X);

    // Arrows visual keys
    DrawInteractiveKey("^", { ARROW_CLUSTER_X, keysBaseY + KEY_GAP }, KEY_SIZE, KEY_SIZE, AEInputCheckCurr(AEVK_UP), CHAR_OFFSET_X);
    DrawInteractiveKey("<", { ARROW_CLUSTER_X - KEY_GAP, keysBaseY }, KEY_SIZE, KEY_SIZE, AEInputCheckCurr(AEVK_LEFT), CHAR_OFFSET_X);
    DrawInteractiveKey("v", { ARROW_CLUSTER_X, keysBaseY }, KEY_SIZE, KEY_SIZE, AEInputCheckCurr(AEVK_DOWN), CHAR_OFFSET_X);
    DrawInteractiveKey(">", { ARROW_CLUSTER_X + KEY_GAP, keysBaseY }, KEY_SIZE, KEY_SIZE, AEInputCheckCurr(AEVK_RIGHT), CHAR_OFFSET_X);

    // Spacebar visual keys
    DrawInteractiveKey("SPACE", { 0.f, keysBaseY - KEY_GAP }, SPACEBAR_W, SPACEBAR_H, AEInputCheckCurr(AEVK_SPACE), SPACE_OFFSET_X);

    // Pop up hints
    if (AEInputCheckCurr(AEVK_W) || AEInputCheckCurr(AEVK_UP) || AEInputCheckCurr(AEVK_SPACE))
    {
        float hintNDC_Y = (keysBaseY + SPRINT_HINT_Y_OFFSET) / SCREEN_HALF_H;
        PrintText(warningFont, JUMP_HINT, SPRINT_HINT_X, hintNDC_Y, COLOR_BLACK, COLOR_BLACK, COLOR_BLACK);
    }
    else if (AEInputCheckCurr(AEVK_A) || AEInputCheckCurr(AEVK_D) ||
        AEInputCheckCurr(AEVK_LEFT) || AEInputCheckCurr(AEVK_RIGHT))
    {
        float hintNDC_Y = (keysBaseY + SPRINT_HINT_Y_OFFSET) / SCREEN_HALF_H;
        PrintText(warningFont, SPRINT_HINT, SPRINT_HINT_X, hintNDC_Y, COLOR_BLACK, COLOR_BLACK, COLOR_BLACK);
    }
    else if (AEInputCheckCurr(AEVK_S) || AEInputCheckCurr(AEVK_DOWN))
    {
        float hintNDC_Y = (keysBaseY + SPRINT_HINT_Y_OFFSET) / SCREEN_HALF_H;
        PrintText(warningFont, SLAM_HINT, SPRINT_HINT_X, hintNDC_Y, COLOR_BLACK, COLOR_BLACK, COLOR_BLACK);
    }

    // ESC Instruction
    float escY = (ESC_Y + scrollWorld) / SCREEN_HALF_H;
    PrintText(warningFont, ESC_INSTRUCTION, ESC_X, escY);

    float itemsTitleY = keysBaseY - ITEMS_TITLE_OFFSET;

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    PrintText(gFont, "Items & Hazards:", ITEMS_X, itemsTitleY / SCREEN_HALF_H);

    float row1Y = itemsTitleY - GRID_ROW_1_OFFSET;
    float row2Y = itemsTitleY - GRID_ROW_2_OFFSET;

    DrawHoverSpriteSheet({ GRID_COL_1_X, row1Y }, ITEM_ICON_SIZE, ITEM_ICON_SIZE, pTexSneaker, nullptr, 1, 1);
    DrawHoverSpriteSheet({ GRID_COL_1_X, row2Y }, ITEM_ICON_SIZE, ITEM_ICON_SIZE, pTexShieldIcon, nullptr, 1, 1);
    DrawHoverSpriteSheet({ GRID_COL_2_X, row1Y }, ITEM_ICON_SIZE, ITEM_ICON_SIZE, pTexHourglass, nullptr, 1, 1);
    DrawCyclingHazard({ GRID_COL_2_X, row2Y }, ITEM_ICON_SIZE, ITEM_ICON_SIZE, pTexHazardCycle, 2);

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    PrintText(gFont, "Triple Jump", GRID_COL_1_TEXT, (row1Y / SCREEN_HALF_H) + TEXT_Y_ADJUST);
    PrintText(gFont, "Extra Hit", GRID_COL_1_TEXT, (row2Y / SCREEN_HALF_H) + TEXT_Y_ADJUST);
    PrintText(gFont, "Reset Difficulty", GRID_COL_2_TEXT, (row1Y / SCREEN_HALF_H) + TEXT_Y_ADJUST);
    PrintText(gFont, "Hazards (Avoid!)", GRID_COL_2_TEXT, (row2Y / SCREEN_HALF_H) + TEXT_Y_ADJUST);

    float warningY = (WARNING_TITLE_Y + scrollWorld) / SCREEN_HALF_H;
    PrintText(warningFont, "Danger: Platforms turn red and vanish if you stand on them for too long!", WARNING_TITLE_X, warningY, COLOR_RED_DARK, COLOR_BLACK, COLOR_BLACK);

    AEVec2 scrolledBackBtn = { 0.f, BACK_BTN_BASE_Y + scrollWorld };
    AEVec2 cursor = GetCursorPosition();
    bool hoverBack = IsHover(cursor, scrolledBackBtn);

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    AEGfxTextureSet(nullptr, 0, 0);
    AEGfxSetColorToMultiply(COLOR_WHITE, COLOR_WHITE, COLOR_WHITE, COLOR_WHITE);
    DrawButton(normalButton, hoverButton, scrolledBackBtn, hoverBack);

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    float backTextY = (scrolledBackBtn.y / SCREEN_HALF_H) + TEXT_Y_ADJUST;
    PrintText(gFont, "Back", BACK_TEXT_X, backTextY, COLOR_WHITE, COLOR_WHITE, COLOR_WHITE);

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    AEGfxSetColorToMultiply(TRACK_COLOR[0], TRACK_COLOR[1], TRACK_COLOR[2], TRACK_COLOR[3]);
    DrawMesh(whiteMesh, { SCROLLBAR_X, COLOR_BLACK }, SCROLLBAR_WIDTH, TRACK_HEIGHT);

    float scrollPercent = scrollAmount / MAX_SCROLL;
    float thumbY = THUMB_MAX_Y - (scrollPercent * THUMB_TRAVEL_DIST);

    AEGfxSetColorToMultiply(THUMB_COLOR[0], THUMB_COLOR[1], THUMB_COLOR[2], THUMB_COLOR[3]);
    DrawMesh(whiteMesh, { SCROLLBAR_X, thumbY }, SCROLLBAR_WIDTH, THUMB_HEIGHT);

    AEGfxSetColorToMultiply(COLOR_WHITE, COLOR_WHITE, COLOR_WHITE, COLOR_WHITE);
}

void HowToPlay_Unload()
{
    if (normalButton) AEGfxMeshFree(normalButton);
    if (hoverButton) AEGfxMeshFree(hoverButton);
    if (whiteMesh) AEGfxMeshFree(whiteMesh);

    if (gFont >= 0) AEGfxDestroyFont(gFont);
    if (titleFont >= 0) AEGfxDestroyFont(titleFont);

    if (pMeshAnim) AEGfxMeshFree(pMeshAnim);
    if (pTexShieldIcon) AEGfxTextureUnload(pTexShieldIcon);
    if (pTexShieldAnim) AEGfxTextureUnload(pTexShieldAnim);
    if (pTexSneaker) AEGfxTextureUnload(pTexSneaker);
    if (pTexHourglass) AEGfxTextureUnload(pTexHourglass);
}