#include <crtdbg.h> // To check for memory leaks
#include "AEEngine.h"
#include "AEInput.h"
#include "AEGraphics.h"
#include "Utils.hpp"
#include "Main.hpp"
#include "HowToPlay.hpp"

// anchors
const float goalStartY = 0.4f;
const float controlsStartY = 0.1f;

// text data arrays
static const int textCountGoal = 3;
static const char* goalTexts[textCountGoal] = {
    "Goal:",
    "Reach the end of the level!",
    "Avoid hazards and enemies."
};

static const int textCountControls = 4;
static const char* controlTexts[textCountControls] = {
    "Controls",
    "Move Left  : A",
    "Move Right : D",
    "Jump       : SPACE"
};

// fonts
static s8 gFont = -1;
static s8 titleFont = -1;

// meshes
static AEGfxVertexList* normalButton = nullptr;
static AEGfxVertexList* hoverButton = nullptr;

// button settings
static AEVec2 backButtonPos { 0, -260.f };

void HowToPlay_Load()
{
    normalButton = sqrMesh(normalCol);
    hoverButton = sqrMesh(hoverCol);

    gFont = AEGfxCreateFont("Assets/buggy-font.ttf", 25);
    titleFont = AEGfxCreateFont("Assets/buggy-font.ttf", 60);
}

void HowToPlay_Update()
{
    AEVec2 cursor = GetCursorPosition();
    bool click = AEInputCheckCurr(AEVK_LBUTTON);
    bool hoverBack = IsHover(cursor, backButtonPos);

    if (hoverBack && click) nextState = GS_MENU;
    if (AEInputCheckTriggered(AEVK_ESCAPE)) nextState = GS_MENU;
}

void HowToPlay_Draw()
{
    AEGfxSetBackgroundColor(0.1f, 0.1f, 0.15f);

    if (titleFont >= 0)
    {
        PrintText(titleFont, "HOW TO PLAY", -0.35f, UITitleY);
    }

    // instructions
    PrintTextGroup(gFont, goalTexts, textCountGoal, -0.4f, goalStartY, UILineSpacing);
    PrintTextGroup(gFont, controlTexts, textCountControls, -0.15f, controlsStartY, UILineSpacing);

    // interactive control feedback
    if (AEInputCheckCurr(AEVK_A))
        PrintText(gFont, "<<< Moving Left!", 0.2f, controlsStartY + (1 * UILineSpacing));

    if (AEInputCheckCurr(AEVK_D))
        PrintText(gFont, "Moving Right! >>>", 0.2f, controlsStartY + (2 * UILineSpacing));

    if (AEInputCheckCurr(AEVK_SPACE))
        PrintText(gFont, "Jump!", 0.2f, controlsStartY + (3 * UILineSpacing));

    AEVec2 cursor = GetCursorPosition();

    bool hoverBack = IsHover(cursor, backButtonPos);

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    DrawButton(normalButton, hoverButton, backButtonPos, hoverBack);

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    PrintText(gFont, "Back", -0.05f, UIBackTextY);

}

void HowToPlay_Unload()
{
    if (normalButton) AEGfxMeshFree(normalButton);
    if (hoverButton) AEGfxMeshFree(hoverButton);

    if (gFont >= 0) AEGfxDestroyFont(gFont);
    if (titleFont >= 0) AEGfxDestroyFont(titleFont);
}