#include <crtdbg.h>
#include "AEEngine.h"
#include "AEInput.h"
#include "AEGraphics.h"
#include "AEMath.h"
#include "Utils.hpp"
#include "Main.hpp"
#include "Mainmenu.hpp"
#include "SFX.hpp"
#include "Settings.hpp"

extern GameState nextState;
extern GameState currentState;
extern GameState prevState;
extern AEAudioGroup bgmGroup;
extern AEAudioGroup sfxGroup;

// fonts
static s8 gFont = -1;
static s8 titleFont = -1;

// meshes
static AEGfxVertexList* normalButton = 0;
static AEGfxVertexList* hoverButton = 0;

// button positions
static AEVec2 backButtonPos = { 0, -250.f };

// slider
extern float gBGMVolume;
extern float gEffectsVolume;
static float sliderWidth = 400.f;
static float sliderHeight = 20.f;
static AEVec2 sliderPosBGM = { 0, 200.f };
static AEVec2 sliderPosEffects = { 0, 100.f };

// colours
static unsigned int normalCol = 0xFFBD4AA8;
static unsigned int hoverCol = 0xFFF272DF;

static float buttonWidth = 250.f;
static float buttonHeight = 70.f;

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

    bool click = AEInputCheckCurr(AEVK_LBUTTON);

    //BGM volume slider
    float leftBGM = sliderPosBGM.x - sliderWidth * 0.5f;
    float rightBGM = sliderPosBGM.x + sliderWidth * 0.5f;
    float topBGM = sliderPosBGM.y + sliderHeight;
    float bottomBGM = sliderPosBGM.y - sliderHeight;

    bool sliderHoverBGM =
        cursor.x > leftBGM &&
        cursor.x < rightBGM &&
        cursor.y > bottomBGM &&
        cursor.y < topBGM;

    if (sliderHoverBGM && click)
    {
        float t = (cursor.x - leftBGM) / sliderWidth;

        if (t < 0) t = 0;
        if (t > 1) t = 1;

        gBGMVolume = t;
        AEAudioSetGroupVolume(bgmGroup, gBGMVolume);
    }

    //effects volume slider
    float leftEffects = sliderPosEffects.x - sliderWidth * 0.5f;
    float rightEffects = sliderPosEffects.x + sliderWidth * 0.5f;
    float topEffects = sliderPosEffects.y + sliderHeight;
    float bottomEffects = sliderPosEffects.y - sliderHeight;

    bool sliderHoverEffects =
        cursor.x > leftEffects &&
        cursor.x < rightEffects &&
        cursor.y > bottomEffects &&
        cursor.y < topEffects;

    if (sliderHoverEffects && click)
    {
        float t = (cursor.x - leftBGM) / sliderWidth;

        if (t < 0) t = 0;
        if (t > 1) t = 1;

        gEffectsVolume = t;
        AEAudioSetGroupVolume(sfxGroup, gEffectsVolume);
    }

    bool backHover = isHover(cursor, backButtonPos);

    if (backHover && click)
    {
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
            -0.3f, 0.7f,
            1, 1, 1, 1, 1);
    }

    s32 mx, my;
    AEInputGetCursorPosition(&mx, &my);

    AEVec2 cursor;
    cursor.x = (float)(mx - 800);
    cursor.y = (float)(450 - my);

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);

    DrawMesh(normalButton, sliderPosBGM, sliderWidth, sliderHeight);

    DrawMesh(normalButton, sliderPosEffects, sliderWidth, sliderHeight);


    AEVec2 knobBGM;
    knobBGM.x = sliderPosBGM.x - sliderWidth / 2 + gBGMVolume * sliderWidth;
    knobBGM.y = sliderPosBGM.y;

    DrawMesh(hoverButton, knobBGM, 20, 40);

    AEVec2 knobEffects;
    knobEffects.x = sliderPosEffects.x - sliderWidth / 2 + gEffectsVolume * sliderWidth;
    knobEffects.y = sliderPosEffects.y;

    DrawMesh(hoverButton, knobEffects, 20, 40);

    drawButton(backButtonPos, isHover(cursor, backButtonPos));

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);

    printText("Background Music:", -0.26f, sliderPosBGM.y / 375 - 0.01f);
    printText("Sound Effects:", -0.2f, (sliderPosBGM.y / 375 + 0.02f) - 0.25f);

    //KIV might change it so that players can change the key bindings
    printText("Controls", -0.15f, 0.05f);
    printText("Move Left  : A", -0.25f, -0.02f);
    printText("Move Right : D", -0.25f, -0.09f);
    printText("Jump       : SPACE", -0.25f, -0.16f);

    printText("Back", -0.05f, backButtonPos.y/430);
}

void Settings_Unload()
{
    if (normalButton) AEGfxMeshFree(normalButton);
    if (hoverButton) AEGfxMeshFree(hoverButton);

    if (gFont >= 0) AEGfxDestroyFont(gFont);
    if (titleFont >= 0) AEGfxDestroyFont(titleFont);
}