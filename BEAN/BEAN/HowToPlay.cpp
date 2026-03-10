#include <crtdbg.h> // To check for memory leaks
#include "AEEngine.h"
#include "AEInput.h"
#include "AEGraphics.h"
#include "Utils.hpp"
#include "Main.hpp"
#include "HowToPlay.hpp"

// fonts
static s8 gFont = -1;
static s8 titleFont = -1;

// meshes
static AEGfxVertexList* normalButton = 0;
static AEGfxVertexList* hoverButton = 0;

// button settings
static AEVec2 backButtonPos = { 0, -260.f };
static float buttonWidth = 250.f;
static float buttonHeight = 70.f;

// colours
static unsigned int normalCol = 0xFFBD4AA8;
static unsigned int hoverCol = 0xFFF272DF;

static void printText(const char* text, float x, float y)
{
    AEGfxPrint(gFont, text, x, y, 1, 1, 1, 1, 1);
}

void HowToPlay_Load()
{
    normalButton = sqrMesh(normalCol);
    hoverButton = sqrMesh(hoverCol);

    gFont = AEGfxCreateFont("Assets/buggy-font.ttf", 25);
    titleFont = AEGfxCreateFont("Assets/buggy-font.ttf", 60);
}

void HowToPlay_Init()
{

}

void HowToPlay_Update()
{
    s32 mx, my;
    AEInputGetCursorPosition(&mx, &my);

    AEVec2 cursor;
    cursor.x = (float)(mx - 800);
    cursor.y = (float)(450 - my);

    bool click = AEInputCheckCurr(AEVK_LBUTTON);

    bool hoverBack = PointInRect(cursor, backButtonPos, buttonWidth, buttonHeight);

    if (hoverBack && click)
    {
        nextState = GS_MENU;
    }

    if (AEInputCheckTriggered(AEVK_ESCAPE))
    {
        nextState = GS_MENU;
    }
}

void HowToPlay_Draw()
{
    AEGfxSetBackgroundColor(0.1f, 0.1f, 0.15f);

    if (titleFont >= 0)
    {
        AEGfxPrint(titleFont,
            "HOW TO PLAY",
            -0.35f, 0.7f,
            1, 1, 1, 1, 1);
    }

    // instructions
    printText("Goal:", -0.4f, 0.4f);
    printText("Reach the end of the level!", -0.4f, 0.33f);
    printText("Avoid hazards and enemies.", -0.4f, 0.26f);

    printText("Controls", -0.15f, 0.1f);

    printText("Move Left  : A", -0.25f, 0.03f);
    printText("Move Right : D", -0.25f, -0.04f);
    printText("Jump       : SPACE", -0.25f, -0.11f);

    // interactive control feedback
    if (AEInputCheckCurr(AEVK_A))
        printText("<<< Moving Left!", 0.2f, 0.03f);

    if (AEInputCheckCurr(AEVK_D))
        printText("Moving Right! >>>", 0.2f, -0.04f);

    if (AEInputCheckCurr(AEVK_SPACE))
        printText("Jump!", 0.2f, -0.11f);

    // cursor
    s32 mx, my;
    AEInputGetCursorPosition(&mx, &my);

    AEVec2 cursor;
    cursor.x = (float)(mx - 800);
    cursor.y = (float)(450 - my);

    bool hoverBack = PointInRect(cursor, backButtonPos, buttonWidth, buttonHeight);

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);

    if (hoverBack)
        DrawMesh(hoverButton, backButtonPos, buttonWidth, buttonHeight);
    else
        DrawMesh(normalButton, backButtonPos, buttonWidth, buttonHeight);

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);

    printText("Back", -0.05f, backButtonPos.y / 430);
}

void HowToPlay_Unload()
{
    if (normalButton) AEGfxMeshFree(normalButton);
    if (hoverButton) AEGfxMeshFree(hoverButton);

    if (gFont >= 0) AEGfxDestroyFont(gFont);
    if (titleFont >= 0) AEGfxDestroyFont(titleFont);
}