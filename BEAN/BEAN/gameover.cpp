#include "Gameover.hpp"
#include "AEEngine.h"
#include "Main.hpp"   // Required to access 'nextState' and 'GS_RESTART'/'GS_MENU'
#include "Utils.hpp"  // Required for 'sqrMesh', 'DrawMesh', 'PointInRect'
#include "Player.hpp"
#include <stdio.h>

extern Player hamster;
static char scoreBuffer[50]; // Buffer for score text

// --- INTERNAL VARIABLES ---
// Mesh and Fonts
static AEGfxVertexList* pMeshButton = nullptr;
static s8 fontTitle = -1;  // Big font for "GAME OVER"
static s8 fontButton = -1; // Small font for button text

// Button Positions & Dimensions
static AEVec2 restartBtnPos;
static AEVec2 menuBtnPos;
static float btnWidth = 200.0f;
static float btnHeight = 60.0f;


// Colors (ARGB)
static u32 colorNormal = 0xFF888888; // Grey
static u32 colorHover = 0xFFDDDDDD; // White/Bright Grey


// ---------------------------------------------------------------------------
// Function: Gameover_Load
// ---------------------------------------------------------------------------
void Gameover_Load()
{
    // 1. Create the button shape (reuse the square mesh logic from Utils)
    // We use white (0xFFFFFFFF) so we can tint it any color later.
    pMeshButton = sqrMesh(0xFFFFFFFF);

    // 2. Load Fonts
    // Ensure "Assets/buggy-font.ttf" exists. 
    // If you don't have it, replace the path or remove the font loading code to prevent crashes.
    fontTitle = AEGfxCreateFont("Assets/buggy-font.ttf", 70); // Size 70 for Title
    fontButton = AEGfxCreateFont("Assets/buggy-font.ttf", 25); // Size 25 for Buttons
}

// ---------------------------------------------------------------------------
// Function: Gameover_Init
// ---------------------------------------------------------------------------
void Gameover_Init()
{
    // 1. Setup Button Positions (Centered horizontally)
    // Restart Button: Slightly below the center of the screen
    restartBtnPos.x = 0.0f;
    restartBtnPos.y = -50.0f;

    // Menu Button: Below the Restart button
    menuBtnPos.x = 0.0f;
    menuBtnPos.y = -150.0f;

    // 2. Set Background Color
    // Dark Red (R=0.1, G=0, B=0) to signify failure/death
    AEGfxSetBackgroundColor(0.1f, 0.0f, 0.0f);
}

// ---------------------------------------------------------------------------
// Function: Gameover_Update
// ---------------------------------------------------------------------------
void Gameover_Update()
{
    // 1. Get Mouse Position & Convert to World Coordinates
    s32 mouseX, mouseY;
    AEInputGetCursorPosition(&mouseX, &mouseY);

    // Convert pixels (Screen) to World Space
    // Assuming 1600x900 window, center is (800, 450).
    // Y is flipped because Screen Y goes DOWN, World Y goes UP.
    AEVec2 mouseWorld;
    mouseWorld.x = (float)(mouseX - 800);
    mouseWorld.y = (float)((900 - mouseY) - 450);

    // 2. Check Hover logic using Utils helper
    bool hoverRestart = PointInRect(mouseWorld, restartBtnPos, btnWidth, btnHeight);
    bool hoverMenu = PointInRect(mouseWorld, menuBtnPos, btnWidth, btnHeight);

    // 3. Handle Clicks (Left Mouse Button)
    if (AEInputCheckTriggered(AEVK_LBUTTON))
    {
        if (hoverRestart) {
            printf("Game Over: Restart Clicked\n");
            nextState = GS_RESTART; // Triggers Level Reset in Main.cpp
        }
        else if (hoverMenu) {
            printf("Game Over: Menu Clicked\n");
            AEAudioPlay(audio, bgm, gBGMVolume, 1.f, -1);
            nextState = GS_MENU;    // Returns to Main Menu
        }
    }
}

// ---------------------------------------------------------------------------
// Function: Gameover_Draw
// ---------------------------------------------------------------------------
void Gameover_Draw()
{
    // 1. Prepare for Text Drawing
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    // Draw "GAME OVER" Title
    // Coordinates are Normalized Device Coordinates (-1.0 to 1.0)
    if (fontTitle >= 0) {
        const char* title = "GAME OVER";
        // (-0.4f, 0.4f) places it roughly Top-Center
        AEGfxPrint(fontTitle, title, -0.4f, 0.4f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
    }

    // Draw Final Score 
    if (fontButton >= 0) {
        sprintf_s(scoreBuffer, "Final Score: %d", (int)hamster.score);
        // Draw slightly below title
        AEGfxPrint(fontButton, scoreBuffer, -0.25f, 0.25f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
    }


    // 2. Prepare for Button Drawing
    // We need to check mouse hover again for coloring (Visuals only)
    s32 mouseX, mouseY;
    AEInputGetCursorPosition(&mouseX, &mouseY);
    AEVec2 mouseWorld;
    mouseWorld.x = (float)(mouseX - 800);
    mouseWorld.y = (float)((900 - mouseY) - 450);

    bool hoverRestart = PointInRect(mouseWorld, restartBtnPos, btnWidth, btnHeight);
    bool hoverMenu = PointInRect(mouseWorld, menuBtnPos, btnWidth, btnHeight);

    // Switch to Color Mode for Shapes
    AEGfxSetRenderMode(AE_GFX_RM_COLOR);

    // --- Draw Restart Button ---
    // Tint White if hovered, Grey if idle
    if (hoverRestart) AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    else              AEGfxSetColorToMultiply(0.6f, 0.6f, 0.6f, 1.0f);

    DrawMesh(pMeshButton, restartBtnPos, btnWidth, btnHeight);

    // --- Draw Menu Button ---
    if (hoverMenu)    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    else              AEGfxSetColorToMultiply(0.6f, 0.6f, 0.6f, 1.0f);

    DrawMesh(pMeshButton, menuBtnPos, btnWidth, btnHeight);

    // 3. Draw Button Text
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f); // Reset tint to pure white for text

    // Convert World Y to Screen Y roughly for text placement: Y / 450.0f
    if (fontButton >= 0) {
        // Offset Y slightly (-0.02f) to center text vertically in the button
        AEGfxPrint(fontButton, "RESTART", -0.1f, (restartBtnPos.y / 450.0f) - 0.02f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f);
        AEGfxPrint(fontButton, "MENU", -0.08f, (menuBtnPos.y / 450.0f) - 0.02f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f);
    }
}

// ---------------------------------------------------------------------------
// Function: Gameover_Free
// ---------------------------------------------------------------------------
void Gameover_Free()
{
    // No per-level data to free
}

// ---------------------------------------------------------------------------
// Function: Gameover_Unload
// ---------------------------------------------------------------------------
void Gameover_Unload()
{
    // Free Mesh
    if (pMeshButton) {
        AEGfxMeshFree(pMeshButton);
        pMeshButton = nullptr;
    }
    // Free Fonts
    if (fontTitle >= 0)  AEGfxDestroyFont(fontTitle);
    if (fontButton >= 0) AEGfxDestroyFont(fontButton);
}