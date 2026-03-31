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
#include "Modifiers.hpp"
#include "UI.hpp" 
#include "Environment.hpp"

// --- Global Variable Definitions ---
// The constructor in Main.hpp handles the default values (all false, 1.0f multiplier)
GameModifiers activeMods;

// Primary Game States
float g_dt;

// Starting States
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
    MainMenu_Load();
    Modifiers_Load();
    Settings_Load();
    Gameover_Load();
    SFX_Load();
    HowToPlay_Load();

    // Force Environment (mountains/trees) to initialize before the window opens
    Level1_Init();

    // Default backdrop paint (Sky Blue)
    AEGfxSetBackgroundColor(0.2f, 0.8f, 1.0f);

    while (gGameRunning)
    {
        AEFrameRateControllerReset();
        g_dt = (float)AEFrameRateControllerGetFrameTime();

        // Always update UI texts so they float smoothly
        UI_UpdateFloatingTexts(g_dt);

        // --- Transition Check ---
        if (nextState != currentState || nextState == GS_RESTART)
        {
            AEGfxTextureSet(nullptr, 0, 0);
            AEGfxSetRenderMode(AE_GFX_RM_COLOR);
            AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
            AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
            AEGfxSetBlendMode(AE_GFX_BM_NONE);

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

        AESysFrameStart();

        switch (currentState)
        {
        case GS_START:
            AEGfxSetCamPosition(0, 0);
            start_update();
            // Left blank intentionally so the DigiPen logo is clean
            start_draw();
            break;

        case GS_MODIFIERS:
            AEGfxSetCamPosition(0, 0);
            Modifiers_Update();
            Environment_Draw(); // <-- Draws ONLY mountains/sky
            Modifiers_Draw();
            break;

        case GS_MENU:
            AEGfxSetCamPosition(0, 0);
            MainMenu_Update();
            Environment_Draw(); // <-- Draws ONLY mountains/sky
            MainMenu_Draw();
            break;

        case GS_PLAYING:
        {
            // 1. Logic Update
            Level1_Update();

            // Viewport Smoothing and Boundary Clamping
            float followSpeed = 0.1f;
            camX += (hamster.position.x - camX) * followSpeed;
            camY += (hamster.position.y - camY) * followSpeed;

            // Strict Boundary Box 
            float limitX = 800.0f;
            float limitY = 150.0f;

            if (camX > limitX) camX = limitX;
            if (camX < -limitX) camX = -limitX;
            if (camY > limitY) camY = limitY;
            if (camY < -limitY) camY = -limitY;

            // Snap to integer coordinates to prevent sub-pixel sprite tearing
            float finalX = (float)((int)(camX + 0.5f));
            float finalY = (float)((int)(camY + 0.5f));

            // Set Camera to follow the player for the World Draw
            AEGfxSetCamPosition(finalX, finalY);

            // <-- THIS draws the whole game (Background + Player + Meteors + HUD)
            Level1_Draw();

            // Full Screen Damage Flash Overlay
            if (hamster.justTookDamage > 0)
            {
                AEGfxSetCamPosition(0.0f, 0.0f);
                AEGfxSetRenderMode(AE_GFX_RM_COLOR);
                AEGfxSetBlendMode(AE_GFX_BM_BLEND);

                AEMtx33 identity;
                AEMtx33Identity(&identity);

                AEMtx33Scale(&identity, 2.0f, 2.0f);
                AEGfxSetTransform(identity.m);

                AEGfxSetColorToAdd(1.0f, 0.0f, 0.0f, 0.4f);
                AEGfxMeshDraw(hamster.pMeshStand, AE_GFX_MDM_TRIANGLES);
                AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
            }
        }
        break;

        case GS_GAMEOVER:
            AEGfxSetCamPosition(camX, camY);
            Environment_Draw();
            AEGfxSetCamPosition(0.0f, 0.0f);
            Gameover_Update();
            Gameover_Draw();
            break;

        case GS_HOWTOPLAY:
            if (prevState == GS_PLAYING) {
                AEGfxSetCamPosition(camX, camY);
                Environment_Draw();
            }
            else {
                AEGfxSetCamPosition(0.0f, 0.0f);
                Environment_Draw();
            }
            AEGfxSetCamPosition(0, 0);
            HowToPlay_Update();
            HowToPlay_Draw();
            break;

        case GS_SETTINGS:
            if (prevState == GS_PLAYING) {
                AEGfxSetCamPosition(camX, camY);
                Environment_Draw();
            }
            AEGfxSetCamPosition(0.0f, 0.0f);
            Settings_Update();
            Environment_Draw(); // <-- Draws ONLY mountains/sky
            Settings_Draw();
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