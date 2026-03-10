#include "Main.hpp"
#include "AEEngine.h"
#include "Levels.hpp"
#include "Settings.hpp"
#include "Mainmenu.hpp"
#include "Player.hpp"
#include "gameover.hpp"
#include "SFX.hpp"
#include "Utils.hpp"
#include "Start.hpp"
#include <stdio.h>
#include <math.h>
#include "HowToPlay.hpp"

// Primary Game States
float g_dt;
GameState currentState = GS_START;
GameState nextState = GS_START;
GameState prevState;
int gGameRunning = 1;

// Viewport Coordinates
float camX = 0.0f;
float camY = 0.0f;

int APIENTRY wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPWSTR lpCmdLine, _In_ int nCmdShow)
{
    if (AESysInit(hInstance, nCmdShow, 1600, 900, 1, 60, true, NULL) == 0) return 0;

    start_init();
    Level1_Load();
    mainmenu_init();
    Settings_Load();
    Gameover_Load();
    SFX_Load();
    HowToPlay_Load();

    // Default backdrop paint
    AEGfxSetBackgroundColor(0.2f, 0.8f, 1.0f);

    while (gGameRunning)
    {
        // --- Transition Check ---
        if (nextState != currentState || nextState == GS_RESTART)
        {
            prevState = currentState;
            currentState = nextState;

            if ((currentState == GS_PLAYING || currentState == GS_RESTART) && prevState != GS_SETTINGS) {
                Level1_Init();

                // Snap viewport to hamster immediately to prevent sweeping motion
                camX = hamster.position.x;
                camY = hamster.position.y;

                if (currentState == GS_RESTART) {
                    currentState = GS_PLAYING;
                    nextState = GS_PLAYING;
                }
            }
            else if (currentState == GS_GAMEOVER) Gameover_Init();
            else if (currentState == GS_QUIT) gGameRunning = 0;
        }

        AEFrameRateControllerReset();
        g_dt = (float)AEFrameRateControllerGetFrameTime();
        AESysFrameStart();

        switch (currentState)
        {
        case GS_START:
            start_update();
            start_draw();
            break;

        case GS_MENU:
            AEGfxSetCamPosition(0, 0);
            mainmenu_update();
            mainmenu_draw();
            break;

        case GS_PLAYING:
        {
            Level1_Update();

            // --- Viewport Smoothing ---
            float followSpeed = 0.1f;
            camX += (hamster.position.x - camX) * followSpeed;
            camY += (hamster.position.y - camY) * followSpeed;

            // --- Strict Boundary Box ---
            // Kept very tight on the Y-axis so the player can jump without pulling the background down
            float limitX = 800.0f;
            float limitY = 150.0f;

            if (camX > limitX) camX = limitX;
            if (camX < -limitX) camX = -limitX;
            if (camY > limitY) camY = limitY;
            if (camY < -limitY) camY = -limitY;

            // Rounding coordinates to kill sub-pixel tearing
            float finalX = (float)((int)(camX + 0.5f));
            float finalY = (float)((int)(camY + 0.5f));

            // Apply camera matrix ONCE for the whole frame
            AEGfxSetCamPosition(finalX, finalY);

            // Execute rendering pipeline
            Level1_Draw();
        }
        break;

        case GS_GAMEOVER:
            AEGfxSetCamPosition(0, 0);
            Gameover_Update();
            Gameover_Draw();
            break;

        case GS_HOWTOPLAY:
            AEGfxSetCamPosition(0, 0);
            HowToPlay_Update();
            HowToPlay_Draw();
            break;

        case GS_SETTINGS:
            Settings_Update();
            Settings_Draw();
            break;
        }

        AESysFrameEnd();
    }

    Level1_Unload();
    mainmenu_free();
    Settings_Unload();
    Gameover_Unload();
    SFX_Unload();
    HowToPlay_Unload();

    AESysExit();
    return 1;
}