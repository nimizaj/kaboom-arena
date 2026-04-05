#include <crtdbg.h>
#include <cstring>
#include "AEEngine.h"
#include "AEInput.h"
#include "AEGraphics.h"
#include "Utils.hpp"
#include "Main.hpp"
#include "SFX.hpp"
#include "Credits.hpp"

// ========================================================
//                 GLOBAL UI CONSTANTS
// ========================================================
namespace {
    const float BG_R = 0.1f;
    const float BG_G = 0.1f;
    const float BG_B = 0.2f;

    const float SCREEN_HALF_W = 800.0f;
    const float SCREEN_HALF_H = 450.0f;

    const int FONT_SIZE_HEADER = 28;
    const int FONT_SIZE_BODY = 24;

    const float LOGO_WIDTH = 760.0f;
    const float LOGO_HEIGHT = 220.0f;

    const AEVec2 BACK_BUTTON_POS = { 0.0f, -340.0f };
    const float TEXT_Y_ADJUST = -0.025f;

    const float SCROLL_SPEED = 0.16f;
    const float SCROLL_RESET_Y = 2.20f;

    const float LOGO_Y = 0.82f;
    const float TEAM_HEADER_Y = 0.18f;
    const float TEAM_BODY_Y = 0.06f;
    const float INSTRUCTOR_HEADER_Y = -0.34f;
    const float INSTRUCTOR_BODY_Y = -0.46f;
    const float PRESIDENT_HEADER_Y = -0.82f;
    const float PRESIDENT_BODY_Y = -0.94f;

    const float HEADER_CHAR_WIDTH = (FONT_SIZE_HEADER / SCREEN_HALF_W) * 0.85f;
    const float BODY_CHAR_WIDTH = (FONT_SIZE_BODY / SCREEN_HALF_W) * 0.85f;

    const float TEXT_R = 0.15f;
    const float TEXT_G = 0.10f;
    const float TEXT_B = 0.28f;

    const char* TEAM_MEMBERS[] = {
        "Yun Xi",
        "Nichelle",
        "Yuan Ning",
        "Afif"
    };

    const char* INSTRUCTORS[] = {
        "Gerald",
        "Tommy",
        "Soroor"
    };

    float CreditsTextCenterX()
    {
        return BACK_BUTTON_POS.x / SCREEN_HALF_W;
    }

    float CenteredTextX(const char* text, float centerX, float charWidth)
    {
        if (!text) {
            return centerX;
        }

        return centerX - (0.5f * static_cast<float>(std::strlen(text)) * charWidth);
    }

    float NormalizedYToPixels(float y)
    {
        return y * SCREEN_HALF_H;
    }

    void DrawCenteredText(s8 font, const char* text, float centerX, float y, float charWidth, float r, float g, float b, float a = 1.0f)
    {
        PrintText(font, text, CenteredTextX(text, centerX, charWidth), y, r, g, b, a);
    }

    void DrawCenteredTextGroup(s8 font, const char** textArray, int textCount, float centerX, float startY, float lineSpacing, float charWidth, float r, float g, float b, float a = 1.0f)
    {
        if (font < 0 || !textArray) {
            return;
        }

        for (int i = 0; i < textCount; ++i) {
            DrawCenteredText(font, textArray[i], centerX, startY + (i * lineSpacing), charWidth, r, g, b, a);
        }
    }
}

// ========================================================
//                 GLOBAL VARIABLES
// ========================================================
static s8 headerFont = -1;
static s8 bodyFont = -1;

static AEGfxVertexList* normalButton = nullptr;
static AEGfxVertexList* hoverButton = nullptr;
static AEGfxVertexList* texturedQuad = nullptr;
static AEGfxTexture* pTexDigiPen = nullptr;

static bool prevHoverBack = false;
static float creditsScrollY = 0.0f;

// ========================================================
//                 LIFECYCLE FUNCTIONS
// ========================================================
void Credits_Load()
{
    normalButton = sqrMesh(normalCol);
    hoverButton = sqrMesh(hoverCol);

    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f, 0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f, 0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    texturedQuad = AEGfxMeshEnd();

    headerFont = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_HEADER);
    bodyFont = AEGfxCreateFont("Assets/buggy-font.ttf", FONT_SIZE_BODY);

    pTexDigiPen = AEGfxTextureLoad("Assets/DigiPen_Singapore_WEB_BLACK.png");
    prevHoverBack = false;
    creditsScrollY = 0.0f;
}

void Credits_Init()
{
    creditsScrollY = 0.0f;
}

void Credits_Update()
{
    AEVec2 cursor = GetCursorPosition();
    bool click = AEInputCheckTriggered(AEVK_LBUTTON);
    bool hoverBack = IsHover(cursor, BACK_BUTTON_POS);

    creditsScrollY += SCROLL_SPEED * g_dt;
    if (creditsScrollY > SCROLL_RESET_Y) {
        creditsScrollY = 0.0f;
    }

    if (hoverBack && !prevHoverBack) {
        SFX_Play(SFX_HOVER);
    }
    prevHoverBack = hoverBack;

    if (hoverBack && click) {
        SFX_Play(SFX_HOVER);
        nextState = GS_MENU;
    }

    if (AEInputCheckTriggered(AEVK_ESCAPE)) {
        nextState = prevState;
    }
}

void Credits_Draw()
{
    const float logoDrawY = LOGO_Y + creditsScrollY;
    const float teamHeaderDrawY = TEAM_HEADER_Y + creditsScrollY;
    const float teamBodyDrawY = TEAM_BODY_Y + creditsScrollY;
    const float instructorHeaderDrawY = INSTRUCTOR_HEADER_Y + creditsScrollY;
    const float instructorBodyDrawY = INSTRUCTOR_BODY_Y + creditsScrollY;
    const float presidentHeaderDrawY = PRESIDENT_HEADER_Y + creditsScrollY;
    const float presidentBodyDrawY = PRESIDENT_BODY_Y + creditsScrollY;

    AEGfxSetBackgroundColor(BG_R, BG_G, BG_B);

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);

    if (pTexDigiPen && texturedQuad) {
        AEGfxTextureSet(pTexDigiPen, 0, 0);
        DrawMesh(texturedQuad, { 0.0f, NormalizedYToPixels(logoDrawY) }, LOGO_WIDTH, LOGO_HEIGHT);
    }

    AEGfxTextureSet(nullptr, 0, 0);

    if (headerFont >= 0) {
        const float textCenterX = CreditsTextCenterX();
        DrawCenteredText(headerFont, "Team Members", textCenterX, teamHeaderDrawY, HEADER_CHAR_WIDTH, TEXT_R, TEXT_G, TEXT_B);
        DrawCenteredText(headerFont, "Instructors", textCenterX, instructorHeaderDrawY, HEADER_CHAR_WIDTH, TEXT_R, TEXT_G, TEXT_B);
        DrawCenteredText(headerFont, "President", textCenterX, presidentHeaderDrawY, HEADER_CHAR_WIDTH, TEXT_R, TEXT_G, TEXT_B);
    }

    if (bodyFont >= 0) {
        const float textCenterX = CreditsTextCenterX();
        DrawCenteredTextGroup(bodyFont, TEAM_MEMBERS, static_cast<int>(sizeof(TEAM_MEMBERS) / sizeof(TEAM_MEMBERS[0])), textCenterX, teamBodyDrawY, UILineSpacing, BODY_CHAR_WIDTH, TEXT_R, TEXT_G, TEXT_B);
        DrawCenteredTextGroup(bodyFont, INSTRUCTORS, static_cast<int>(sizeof(INSTRUCTORS) / sizeof(INSTRUCTORS[0])), textCenterX, instructorBodyDrawY, UILineSpacing, BODY_CHAR_WIDTH, TEXT_R, TEXT_G, TEXT_B);
        DrawCenteredText(bodyFont, "Claude Comair", textCenterX, presidentBodyDrawY, BODY_CHAR_WIDTH, TEXT_R, TEXT_G, TEXT_B);
    }

    AEVec2 cursor = GetCursorPosition();
    bool hoverBack = IsHover(cursor, BACK_BUTTON_POS);

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    AEGfxTextureSet(nullptr, 0, 0);
    DrawButton(normalButton, hoverButton, BACK_BUTTON_POS, hoverBack);

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    DrawCenteredText(bodyFont, "Back", CreditsTextCenterX(), (BACK_BUTTON_POS.y / SCREEN_HALF_H) + TEXT_Y_ADJUST, BODY_CHAR_WIDTH, 1.0f, 1.0f, 1.0f);
}

void Credits_Unload()
{
    if (normalButton) AEGfxMeshFree(normalButton);
    if (hoverButton) AEGfxMeshFree(hoverButton);
    if (texturedQuad) AEGfxMeshFree(texturedQuad);

    if (headerFont >= 0) AEGfxDestroyFont(headerFont);
    if (bodyFont >= 0) AEGfxDestroyFont(bodyFont);

    if (pTexDigiPen) AEGfxTextureUnload(pTexDigiPen);
}
