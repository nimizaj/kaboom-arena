// includes

#include <crtdbg.h> // To check for memory leaks
#include "AEEngine.h"
#include "AEInput.h"
#include "Utils.hpp"
#include "Mainmenu.hpp"
#include "Player.hpp"
#include "Environment.hpp"
#include "Hazards.hpp"
#include "Levels.hpp"

// main

//enum GameState {
//	Menu,
//	Playing,
//    HowToPlay,
//    Settings,
//	GameOver
//};

GameState currentState = Menu;

int gGameRunning = 1;
Player g_Player;

// Helper function to start a new game session
void Game_StartSession() {
    Player_Init(&g_Player, 0.0f, 200.0f); // Drop player from sky
    Hazard_Init();                        // Reset meteors
    Level_Init(1);                        // Start timer
    // Note: Environment is static, so we init it once in Main
    currentState = Playing;
}


int APIENTRY wWinMain(
    _In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR lpCmdLine,
    _In_ int nCmdShow)
{
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);

    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    AESysInit(hInstance, nCmdShow, 1600, 900, 1, 60, true, NULL);
    AESysSetWindowTitle("Kaboom Arena");

    mainmmenu_init();
    Environment_Init();
    BG_Init();

    //Environment_Init();
    while (gGameRunning)
    {
        AESysFrameStart();
        AEInputUpdate();

        //apparently both render modes should be in the function itself
        /*AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
        AEGfxSetRenderMode(AE_GFX_RM_COLOR);*/
        AEGfxSetBlendMode(AE_GFX_BM_BLEND);

        /*float dt = 1.0f / AEFrameRateControllerGetFrameRate();*/

        // Calculate Delta Time (dt)
        // This ensures physics run at the same speed on all computers
        float dt = (float)AEFrameRateControllerGetFrameTime();
        if (dt > 0.05f) dt = 0.05f; // Cap dt to prevent physics explosions during lag spikes
        
        switch (currentState) {

        // --- MENU STATE ---
        case Menu:
            mainmenu_update(); // Updates button hovers
            mainmenu_draw();   // Draws buttons

            // Check if user clicked a button or pressed Enter
            // (Assuming mainmenu_update might change state, or we force it here)
            if (currentState == Playing || AEInputCheckTriggered(AEVK_RETURN)) {
                Game_StartSession(); // Reset logic before playing
                currentState = Playing;
            }
            break;

        // --- GAMEPLAY STATE ---
        case Playing:
            // 1. UPDATE LOGIC
            Level_Update(dt);           // Update Timer
            Player_Update(&g_Player, dt); // Move Player & Check Collision
            Environment_Update(dt);     // Move Platforms (if any)
            Hazard_Update(dt);          // Spawn/Move Meteors

            // 2. DRAWING
            // Reset Render Mode to Color for shapes
            AEGfxSetRenderMode(AE_GFX_RM_COLOR);

            Environment_Render();
            Player_Draw(&g_Player);
            Hazard_Draw();
            Level_Draw(); // Updates Window Title with Time

            // 3. STATE TRANSITIONS
            if (IsGameOver()) {
                currentState = GameOver;
            }
            else if (IsLevelWon()) {
                // Could go to a "Level 2" init here
                currentState = GameOver; // Using GameOver screen as "End" for now
            }
            break;

            // --- GAME OVER STATE ---
        case GameOver:
            // Simple Restart Logic
            Level_Draw(); // Keep showing the "Game Over" title text

            // Draw a red overlay or just wait for input
            AEGfxSetBackgroundColor(0.2f, 0.0f, 0.0f); // Dark Red Background

            if (AEInputCheckTriggered(AEVK_R)) {
                Game_StartSession(); // Restart
                AEGfxSetBackgroundColor(0.0f, 0.0f, 0.0f); // Reset Background
            }
            break;

            // --- OTHER STATES ---
        case HowToPlay:
        case Settings:
            // Placeholder: Go back to menu on click
            if (AEInputCheckTriggered(AEVK_LBUTTON)) currentState = Menu;
            break;
        };

        // C. Global Input (Exit)
        if (AEInputCheckTriggered(AEVK_ESCAPE) || !AESysDoesWindowExist())
            gGameRunning = 0;

        // D. End Frame
        AESysFrameEnd();
    }

    // 5. Cleanup (Free Memory)
    Player_Free(&g_Player);
    Environment_Exit();
    Hazard_Free();


    AESysExit();
    return 0;
}