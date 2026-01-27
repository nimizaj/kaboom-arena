// includes

#include <crtdbg.h> // To check for memory leaks
#include "AEEngine.h"
#include "AEInput.h"
#include "Utils.hpp"
#include "Mainmenu.hpp"

// main

enum GameState {
	Menu,
	Playing,
    HowToPlay,
    Settings,
	GameOver
};

GameState currentState = Menu;

int gGameRunning = 1;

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

    //Environment_Init();
    while (gGameRunning)
    {
        AESysFrameStart();
        AEInputUpdate();

        AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
        AEGfxSetRenderMode(AE_GFX_RM_COLOR);

        float dt = 1.0f / AEFrameRateControllerGetFrameRate();
        
        switch (currentState) {
        case Menu:
            //insert code once mainmenu has been created (mainmenu update, mainmenu draw)
            mainmenu_update();
            mainmenu_draw();
            if (AEInputCheckTriggered(AEVK_RETURN)) {   //when user clicks play
                //add reset player and reset environment code in here
                currentState = Menu;
            }
            break;
        case Playing:
            //insert code once player, environment, and levels has been coded (player update, environment update, levels update)

            /*if player.IsDead() {
                currentState = GameOver;
            }*/

            // add code to dray player, environment, and levels
                break;
        case GameOver:
            //insert code once gameover has been created
            if (AEInputCheckTriggered(AEVK_R)) { //when player chooses to restart
                //add code to reset everything
                currentState = Playing;
            }
            break;
        };

        if (AEInputCheckTriggered(AEVK_ESCAPE) || !AESysDoesWindowExist()) //exit application
            gGameRunning = 0;

        AESysFrameEnd();
    }

    AESysExit();
    return 0;
}