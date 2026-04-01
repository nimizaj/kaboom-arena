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
#include "HowToPlay.hpp"
#include "Modifiers.hpp"
#include "UI.hpp"
#include "Environment.hpp"
#include "Camera.hpp"

#include <stdio.h>
#include <math.h>

float g_dt = 0.0f;

GameState currentState = GS_START;
GameState nextState = GS_START;
GameState prevState = GS_START;

int gGameRunning = 1;

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR lpCmdLine,
    _In_ int nCmdShow)
{
    (void)hPrevInstance;
    (void)lpCmdLine;

    if (AESysInit(hInstance, nCmdShow, 1600, 900, 1, 60, true, NULL) == 0)
        return 0;

    start_init();
    Level1_Load();
    MainMenu_Load();
    Modifiers_Load();
    Settings_Load();
    Gameover_Load();
    SFX_Load();
    HowToPlay_Load();

    Level1_Init();
    Camera_Init(hamster.position.x, hamster.position.y);

    AEGfxSetBackgroundColor(0.2f, 0.8f, 1.0f);

    while (gGameRunning)
    {
        AEFrameRateControllerReset();
        g_dt = (float)AEFrameRateControllerGetFrameTime();

        UI_UpdateFloatingTexts(g_dt);

        if (nextState != currentState || nextState == GS_RESTART)
        {
            AEGfxTextureSet(nullptr, 0, 0);
            AEGfxSetRenderMode(AE_GFX_RM_COLOR);
            AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
            AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
            AEGfxSetBlendMode(AE_GFX_BM_NONE);

            prevState = currentState;
            currentState = nextState;

            if ((currentState == GS_PLAYING || currentState == GS_RESTART) &&
                prevState != GS_SETTINGS)
            {
                Level1_Init();
                Camera_Init(hamster.position.x, hamster.position.y);

                if (currentState == GS_RESTART)
                {
                    currentState = GS_PLAYING;
                    nextState = GS_PLAYING;
                }
            }
            else if (currentState == GS_GAMEOVER)
            {
                Gameover_Init();
            }
            else if (currentState == GS_QUIT)
            {
                gGameRunning = 0;
            }
        }

        AESysFrameStart();

        switch (currentState)
        {
        case GS_START:
            AEGfxSetCamPosition(0.0f, 0.0f);
            start_update();
            start_draw();
            break;

        case GS_MODIFIERS:
            AEGfxSetCamPosition(0.0f, 0.0f);
            Modifiers_Update();
            Environment_Draw();
            Modifiers_Draw();
            break;

        case GS_MENU:
            AEGfxSetCamPosition(0.0f, 0.0f);
            MainMenu_Update();
            Environment_Draw();
            MainMenu_Draw();
            break;

        case GS_PLAYING:
            Level1_Update();
            Camera_Update(&hamster, g_dt);
            AEGfxSetCamPosition(Camera_GetX(), Camera_GetY());
            Level1_Draw();
            break;

        case GS_GAMEOVER:
            AEGfxSetCamPosition(Camera_GetX(), Camera_GetY());
            Environment_Draw();

            AEGfxSetCamPosition(0.0f, 0.0f);
            Gameover_Update();
            Gameover_Draw();
            break;

        case GS_HOWTOPLAY:
            if (prevState == GS_PLAYING)
            {
                AEGfxSetCamPosition(Camera_GetX(), Camera_GetY());
                Environment_Draw();
            }
            else
            {
                AEGfxSetCamPosition(0.0f, 0.0f);
                Environment_Draw();
            }

            AEGfxSetCamPosition(0.0f, 0.0f);
            HowToPlay_Update();
            HowToPlay_Draw();
            break;

        case GS_SETTINGS:
            if (prevState == GS_PLAYING)
            {
                AEGfxSetCamPosition(Camera_GetX(), Camera_GetY());
                Environment_Draw();
            }
            else
            {
                AEGfxSetCamPosition(0.0f, 0.0f);
            }

            AEGfxSetCamPosition(0.0f, 0.0f);
            Environment_Draw();
            Settings_Update();
            Settings_Draw();
            break;

        case GS_RESTART:
        case GS_QUIT:
        default:
            break;
        }

        AESysFrameEnd();
    }

    Level1_Unload();
    MainMenu_Free();
    Modifiers_Free();
    Settings_Unload();
    Gameover_Unload();
    SFX_Unload();
    HowToPlay_Unload();

    AESysExit();
    return 1;
}
