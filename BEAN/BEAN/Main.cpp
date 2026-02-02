#include "Main.hpp"
#include "AEEngine.h"
#include "Levels.hpp"
#include "Settings.hpp"
#include "Mainmenu.hpp"
#include <stdio.h>
#include "Utils.hpp"

// Global Variables Definition
float g_dt = 0.0f;
GameState currentState = GS_MENU; // Start at Menu
GameState nextState = GS_MENU;
AEGfxVertexList* pMeshSquare = 0;
extern GameState prevState;

int gGameRunning = 1;

int APIENTRY wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPWSTR lpCmdLine, _In_ int nCmdShow)
{
    // 1. Initialize Alpha Engine
    if (AESysInit(hInstance, nCmdShow, 1600, 900, 1, 60, true, NULL) == 0)
        return 0;

    // 2. LOAD ASSETS
    // Load ALL assets for every state here to keep it simple
    Level1_Load();
    mainmenu_init();
    Settings_Load(); // Load settings images

    // 3. Game Loop
    while (gGameRunning)
    {
        // A. Handle State Changes
        if (nextState != currentState || nextState == GS_RESTART)
        {
            prevState = currentState;
            currentState = nextState;

            if (currentState == GS_PLAYING) {
                Level1_Init();
            }
            else if (currentState == GS_RESTART) {
                Level1_Init();
                currentState = GS_PLAYING;
                nextState = GS_PLAYING;
            }
            // [FIX] Add Quit Logic
            else if (currentState == GS_QUIT) {
                gGameRunning = 0; // This breaks the while loop
            }
        }

        // [CRITICAL FIX] 
        // I REMOVED Settings_Unload() from here. 
        // It should only be called when the game closes!

        // B. Update Delta Time
        AEFrameRateControllerReset();
        g_dt = (float)AEFrameRateControllerGetFrameTime();

        // C. State Update & Draw Loop
        AESysFrameStart();
        //AEInputUpdate(); // Important to update input every frame

        switch (currentState)
        {
        case GS_MENU:
            // Assuming you have these functions in Mainmenu.cpp
             mainmenu_update(); 
             mainmenu_draw();
            // Temporary debug: Press Enter to play
            //if (AEInputCheckTriggered(AEVK_RETURN)) nextState = GS_PLAYING;
            // Example: Press Enter to Play, 'S' for Settings
            if (AEInputCheckTriggered(AEVK_RETURN)) nextState = GS_PLAYING;
            if (AEInputCheckTriggered(AEVK_S))      nextState = GS_SETTINGS;

            break;

        case GS_PLAYING:
            Level1_Update();
            Level1_Draw();

            if (AEInputCheckTriggered(AEVK_ESCAPE)) nextState = GS_MENU; // Pause/Back logic
            break;

        case GS_GAMEOVER:
            Level1_Draw(); // Draw game in bg
            // Draw "Game Over" Text here...
            if (AEInputCheckTriggered(AEVK_R)) nextState = GS_RESTART;
            if (AEInputCheckTriggered(AEVK_ESCAPE)) nextState = GS_MENU;
            break;

        case GS_SETTINGS:
            Settings_Update();
            Settings_Draw();
            // Note: Settings_Update needs logic to set nextState = GS_MENU when "Back" is clicked
            break;
        }

        AESysFrameEnd();
    }

    // 4. CLEANUP
    // Free everything at the very end
    Level1_Unload();
    // MainMenu_Unload();
    Settings_Unload(); // [FIX] Unload here, safely at the end

    AESysExit();
    return 1;
}