#include <crtdbg.h>
#include "AEEngine.h"
#include "AEInput.h"
#include "AEGraphics.h"
#include "AEMath.h"
#include "Utils.hpp"
#include "Main.hpp"
#include "SFX.hpp"
#include "Settings.hpp"

// screen-specific UI constants
static float sliderWidth = 400.f;
static float sliderHeight = 20.f;

const float bgmTextY = 0.52f;
const float effectsTextY = 0.30f;
const float controlsStartY = 0.05f;

// text data arrays
static const int textCountControls = 4;
static const char* controlTexts[textCountControls] = {
    "Controls",
    "  Move Left  : A",
    "  Move Right : D",
    "  Jump       : SPACE"
};

extern GameState nextState;
extern GameState currentState;
extern GameState prevState;

// fonts
static s8 gFont = -1;
static s8 titleFont = -1;

// meshes
static AEGfxVertexList* normalButton = nullptr;
static AEGfxVertexList* hoverButton = nullptr;

// button positions
static AEVec2 backButtonPos = { 0, -250.f };

// slider positions
static AEVec2 sliderPosBGM = { 0, 200.f };
static AEVec2 sliderPosEffects = { 0, 100.f };

void Settings_Load()
{
    normalButton = sqrMesh(normalCol);
    hoverButton = sqrMesh(hoverCol);

    gFont = AEGfxCreateFont("Assets/buggy-font.ttf", 25);
    titleFont = AEGfxCreateFont("Assets/buggy-font.ttf", 60);
}

void Settings_Update()
{
    outOfSettings();

    AEVec2 cursor = GetCursorPosition();
    bool click = AEInputCheckCurr(AEVK_LBUTTON);

    ////BGM volume slider
    //float leftBGM = sliderPosBGM.x - sliderWidth * 0.5f;
    //float rightBGM = sliderPosBGM.x + sliderWidth * 0.5f;
    //float topBGM = sliderPosBGM.y + sliderHeight;
    //float bottomBGM = sliderPosBGM.y - sliderHeight;

    //bool sliderHoverBGM =
    //    cursor.x > leftBGM &&
    //    cursor.x < rightBGM &&
    //    cursor.y > bottomBGM &&
    //    cursor.y < topBGM;

    //if (sliderHoverBGM && click)
    //{
    //    float t = (cursor.x - leftBGM) / sliderWidth;

    //    if (t < 0) t = 0;
    //    if (t > 1) t = 1;

    //    gBGMVolume = t;
    //    AEAudioSetGroupVolume(bgmGroup, gBGMVolume);
    //}

    ////effects volume slider
    //float leftEffects = sliderPosEffects.x - sliderWidth * 0.5f;
    //float rightEffects = sliderPosEffects.x + sliderWidth * 0.5f;
    //float topEffects = sliderPosEffects.y + sliderHeight;
    //float bottomEffects = sliderPosEffects.y - sliderHeight;

    //bool sliderHoverEffects =
    //    cursor.x > leftEffects &&
    //    cursor.x < rightEffects &&
    //    cursor.y > bottomEffects &&
    //    cursor.y < topEffects;

    //if (sliderHoverEffects && click)
    //{
    //    float t = (cursor.x - leftEffects) / sliderWidth;

    //    if (t < 0) t = 0;
    //    if (t > 1) t = 1;

    //    gEffectsVolume = t;

    //    SFX_Play(SFX_HOVER);
    //}

    // BGM slider
    if (UpdateSlider(cursor, click, sliderPosBGM, sliderWidth, sliderHeight, gBGMVolume))
    {
        AEAudioSetGroupVolume(bgmGroup, gBGMVolume);
    }

    // effects slider

    UpdateSlider(cursor, click, sliderPosEffects, sliderWidth, sliderHeight, gEffectsVolume);

    if (AEInputCheckReleased(AEVK_LBUTTON))
    {
        if (IsHover(cursor, sliderPosEffects, sliderWidth, sliderHeight))
        {
            SFX_Play(SFX_HOVER);
        }
    }

    bool backHover = IsHover(cursor, backButtonPos);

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
        PrintText(titleFont, "SETTINGS", -0.3f, UITitleY);
    }

    AEVec2 cursor = GetCursorPosition();;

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

    DrawButton(normalButton, hoverButton, backButtonPos, IsHover(cursor, backButtonPos, buttonWidth, buttonHeight), buttonWidth, buttonHeight);

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);

    PrintText(gFont, "Background Music:", -0.26f, bgmTextY);
    PrintText(gFont, "Sound Effects:", -0.2f, effectsTextY);

    //KIV might change it so that players can change the key bindings
    PrintTextGroup(gFont, controlTexts, textCountControls, -0.15f, controlsStartY, UILineSpacing);

    PrintText(gFont, "Back", -0.05f, UIBackTextY);
}

void Settings_Unload()
{
    if (normalButton) AEGfxMeshFree(normalButton);
    if (hoverButton) AEGfxMeshFree(hoverButton);

    if (gFont >= 0) AEGfxDestroyFont(gFont);
    if (titleFont >= 0) AEGfxDestroyFont(titleFont);
}