#include <crtdbg.h>
#include "AEEngine.h"
#include "AEInput.h"
#include "AEGraphics.h"
#include "AEMath.h"
#include "Utils.hpp"
#include "Main.hpp"
#include "Mainmenu.hpp"
#include "Settings.hpp"

extern GameState nextState;
extern GameState currentState;
extern GameState prevState;

extern AEAudioGroup bgm;

// fonts
static s8 gFont = -1;
static s8 titleFont = -1;

// meshes
static AEGfxVertexList* normalButton = 0;
static AEGfxVertexList* hoverButton = 0;

// button positions
static AEVec2 backButtonPos = { 0, -250.f };

// slider
static float volume = 1.0f;
static float sliderWidth = 400.f;
static float sliderHeight = 20.f;
static AEVec2 sliderPos = { 0, 120.f };

// colours
static unsigned int normalCol = 0xFFBD4AA8;
static unsigned int hoverCol = 0xFFF272DF;

static float buttonWidth = 250.f;
static float buttonHeight = 70.f;

//bool isHover(AEVec2 p, AEVec2 c)
//{
//    return PointInRect(p, c, buttonWidth, buttonHeight);
//}
//
//void drawButton(AEVec2 pos, bool hover)
//{
//    if (hover)
//        DrawMesh(hoverButton, pos, buttonWidth, buttonHeight);
//    else
//        DrawMesh(normalButton, pos, buttonWidth, buttonHeight);
//}

void printText(const char* text, float x, float y)
{
    AEGfxPrint(gFont, text, x, y, 1, 1, 1, 1, 1);
}

void Settings_Load()
{
    normalButton = sqrMesh(normalCol);
    hoverButton = sqrMesh(hoverCol);

    gFont = AEGfxCreateFont("Assets/buggy-font.ttf", 25);
    titleFont = AEGfxCreateFont("Assets/buggy-font.ttf", 60);
}

void Settings_Init()
{

}

void Settings_Update()
{
    outOfSettings(); // your ESC logic

    // cursor position
    s32 mx, my;
    AEInputGetCursorPosition(&mx, &my);

    AEVec2 cursor;
    cursor.x = (float)(mx - 800);
    cursor.y = (float)(450 - my);

    bool click = AEInputCheckTriggered(AEVK_LBUTTON);

    float left = sliderPos.x - sliderWidth * 0.5f;
    float right = sliderPos.x + sliderWidth * 0.5f;
    float top = sliderPos.y + sliderHeight;
    float bottom = sliderPos.y - sliderHeight;

    bool sliderHover =
        cursor.x > left &&
        cursor.x < right &&
        cursor.y > bottom &&
        cursor.y < top;

    if (sliderHover && click)
    {
        float t = (cursor.x - left) / sliderWidth;

        if (t < 0) t = 0;
        if (t > 1) t = 1;

        volume = t;

        AEAudioSetGroupVolume(bgm, volume);
    }

    bool backHover = isHover(cursor, backButtonPos);

    if (backHover && click)
    {
        if(prevState == GS_MENU) AEAudioPlay(audio, bgm, gMasterVolume, 1.f, -1);
        nextState = prevState;
    }
}


void Settings_Draw()
{
    AEGfxSetBackgroundColor(0.1f, 0.1f, 0.15f);

    // title
    if (titleFont >= 0)
    {
        AEGfxPrint(titleFont, "SETTINGS",
            -0.25f, 0.45f,
            1, 1, 1, 1, 1);
    }

    s32 mx, my;
    AEInputGetCursorPosition(&mx, &my);

    AEVec2 cursor;
    cursor.x = (float)(mx - 800);
    cursor.y = (float)(450 - my);

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);

    DrawMesh(normalButton, sliderPos, sliderWidth, sliderHeight);

    AEVec2 knob;
    knob.x = sliderPos.x - sliderWidth / 2 + volume * sliderWidth;
    knob.y = sliderPos.y;

    DrawMesh(hoverButton, knob, 20, 40);

    drawButton(backButtonPos, isHover(cursor, backButtonPos));

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);

    printText("Volume", -0.08f, sliderPos.y / 400 + 0.1f);

    printText("Controls:", -0.15f, 0.05f);
    printText("Move Left  : A", -0.15f, -0.02f);
    printText("Move Right : D", -0.15f, -0.09f);
    printText("Jump       : SPACE", -0.15f, -0.16f);

    printText("Back", -0.05f, backButtonPos.y/430);
}

void Settings_Unload()
{
    if (normalButton) AEGfxMeshFree(normalButton);
    if (hoverButton) AEGfxMeshFree(hoverButton);

    if (gFont >= 0) AEGfxDestroyFont(gFont);
    if (titleFont >= 0) AEGfxDestroyFont(titleFont);
}