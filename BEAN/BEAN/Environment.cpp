#include "Environment.hpp"
#include "AEFrameRateController.h"
#include "Main.hpp"
#include "Utils.hpp" 
#include <stdio.h> 
#include <math.h>
#include "Player.hpp"

extern Player hamster;
extern float camX;
extern float camY;

extern GameState currentState;

Platform Platforms[GET_PLATFORM_INSTANCE_NUM];

// Internal Mesh variables
static AEGfxVertexList* pMeshBG = 0;

// --- Textures ---
static AEGfxTexture* pTexBG1 = 0; // Farthest (sky)
static AEGfxTexture* pTexBG2 = 0; // Far
static AEGfxTexture* pTexBG3 = 0; // Mid
static AEGfxTexture* pTexBG4 = 0; // Near

void Environment_Load()
{
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f, 0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f, 0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pMeshPlatform = AEGfxMeshEnd();

    pMeshBG = pMeshPlatform;

    // Load Background Layers
    pTexBG1 = AEGfxTextureLoad("Assets/bg_layer1.png");
    pTexBG2 = AEGfxTextureLoad("Assets/bg_layer2.png");
    pTexBG3 = AEGfxTextureLoad("Assets/bg_layer3.png");
    pTexBG4 = AEGfxTextureLoad("Assets/bg_layer4.png");

    if (!pTexBG1 || !pTexBG2) printf("WARNING: Some background layers failed to load.\n");
}

void Environment_Init() {}

void Environment_Update()
{
    goToSettings(currentState);
}

void DrawLayer(AEGfxTexture* pTex, float cameraX, float cameraY, float parallaxFactor, float offsetY) {

    if (!pTex) return;

    float winWidth = (float)AEGfxGetWindowWidth()*2;
    float winHeight = (float)AEGfxGetWindowHeight()*1.5;

    // Calculate scroll based on the texture's native width (1600) 
    // to keep the aspect ratio feeling consistent
    float texWidth = 1600.0f;
    float relativeScroll = cameraX * parallaxFactor;
    float offsetX = -fmodf(relativeScroll, texWidth);

    AEGfxTextureSet(pTex, 0, 0);

    AEMtx33 scale, trans, m;
    // Scale to the WINDOW height to remove top/bottom black bars
    AEMtx33Scale(&scale, texWidth, winHeight);

    for (int i = -1; i <= 1; ++i) {
        float finalX = offsetX + (i * texWidth);

        // add offsetY for your cloud bobbing effect
        AEMtx33Trans(&trans, finalX, 0.0f + offsetY);
        AEMtx33Concat(&m, &trans, &scale);

        AEGfxSetTransform(m.m);
        AEGfxMeshDraw(pMeshBG, AE_GFX_MDM_TRIANGLES);
    }
}

void Environment_Draw()
{
    // Use pMeshBG here just to be safe
    if (!pMeshBG) return;

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);
    AEGfxSetTransparency(1.0f);

    // Cloud bobbing
    extern float g_dt;
    static float cloudTime = 0.0f;
    cloudTime += g_dt;

    // Calculates the smooth up and down motion
    float cloudBobOffset = sinf(cloudTime * 1.5f) * 20.0f;

    float drawX = camX;
    float drawY = camY;

    // If we are in ANY menu screen, the engine camera resets to 0,0.
    // We must force the background to draw at 0,0 so it doesn't get left behind!
    if (currentState != GS_PLAYING) {
        drawX = 0.0f;
        drawY = 0.0f;
    }

    // Layer 1: Sky (No offset)
    DrawLayer(pTexBG1, drawX, drawY, 0.0f, 0.0f);

    // Layer 2: Clouds (Pass in our new cloudBobOffset!)
    DrawLayer(pTexBG2, drawX, drawY, 0.2f, cloudBobOffset);

    // Layer 3: Far Hills (No offset)
    DrawLayer(pTexBG3, drawX, drawY, 0.4f, 0.0f);

    // Layer 4: Near Hills/Trees (No offset)
    DrawLayer(pTexBG4, drawX, drawY, 0.6f, 0.0f);
}

void Environment_Free() {}

void Environment_Unload()
{
    // Clean up textures
    if (pTexBG1) { AEGfxTextureUnload(pTexBG1); pTexBG1 = 0; }
    if (pTexBG2) { AEGfxTextureUnload(pTexBG2); pTexBG2 = 0; }
    if (pTexBG3) { AEGfxTextureUnload(pTexBG3); pTexBG3 = 0; }
    if (pTexBG4) { AEGfxTextureUnload(pTexBG4); pTexBG4 = 0; }
}