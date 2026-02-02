#include "Main.hpp"
#include "AEEngine.h"
#include "Levels.hpp"
#include "Settings.hpp"
#include "Mainmenu.hpp" // Assuming you have this
#include <stdio.h>
#include "Utils.hpp"

// Global Variables
float g_dt = 0.0f;
GameState currentState = GS_MENU;
GameState nextState = GS_MENU;
AEGfxVertexList* pMeshSquare = 0;
extern GameState prevState;

int gGameRunning = 1;

int APIENTRY wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPWSTR lpCmdLine, _In_ int nCmdShow)
{
    // 1. Initialize Alpha Engine
    // (SysInit, Window Create, etc.)
    if (AESysInit(hInstance, nCmdShow, 1600, 900, 1, 60, true, NULL) == 0)
        return 0;

    Settings_Load();

    // 2. LOAD ASSETS (Critical Step!)
    // We call this ONCE to create the player/platform meshes.
    Level1_Load();
    mainmenu_init(); // If you have assets for the menu

    // 3. Game Loop
    while (gGameRunning)
    {
        // A. Handle State Changes
        // If the state changed (e.g., Menu -> Playing), we need to Initialize
        if (nextState != currentState || nextState == GS_RESTART)
        {
            currentState = nextState;

            if (currentState == GS_PLAYING) {
                Level1_Init(); // Reset Player Position & Platforms
            }
            else if (currentState == GS_RESTART) {
                Level1_Init();      // Reset everything
                currentState = GS_PLAYING; // Go back to playing immediately
                nextState = GS_PLAYING;
            }
        }
        Settings_Unload();

        // B. Update Delta Time
        AEFrameRateControllerReset();
        g_dt = (float)AEFrameRateControllerGetFrameTime();

        // C. State Update & Draw Loop
        AESysFrameStart();

        // Handle Input to Exit
        if (AEInputCheckTriggered(AEVK_ESCAPE)) nextState = GS_QUIT;

        switch (currentState)
        {
        case GS_MENU:
            // Assuming you have these functions in Mainmenu.cpp
             mainmenu_update(); 
             mainmenu_draw();
            // Temporary debug: Press Enter to play
            //if (AEInputCheckTriggered(AEVK_RETURN)) nextState = GS_PLAYING;
            break;

        case GS_PLAYING:
            Level1_Update(); // Physics, Collision, Win/Lose Logic
            Level1_Draw();   // Render Player and Platforms
            break;

        case GS_GAMEOVER:
            // Draw "Game Over" text
            Level1_Draw(); // Keep drawing game in background
            // If press R, Restart
            if (AEInputCheckTriggered(AEVK_R)) nextState = GS_RESTART;
            break;

        case Settings:
            Settings_Update();
            Settings_Draw();
            break;

        }



        AESysFrameEnd();
    }

    // 4. CLEANUP
    // Free the meshes we created in Load
    Level1_Unload();
    // MainMenu_Unload();

    AESysExit();
    return 1;
}