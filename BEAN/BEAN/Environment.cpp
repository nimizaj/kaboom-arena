// path: BEAN/BEAN/Environment.cpp
#include "Environment.hpp"
#include "Main.hpp"
#include "Utils.hpp"
#include "Camera.hpp"
#include <math.h>
#include <stdio.h>

// Internal mesh variable
static AEGfxVertexList* pMeshBG = 0;

// --- Textures ---
static AEGfxTexture* pTexBG1 = 0; // Farthest (sky)
static AEGfxTexture* pTexBG2 = 0; // Far
static AEGfxTexture* pTexBG3 = 0; // Mid
static AEGfxTexture* pTexBG4 = 0; // Near

static void DrawLayer(AEGfxTexture* pTex, float cameraX, float parallaxFactor, float offsetY)
{
    if (!pTex || !pMeshBG) {
        return;
    }

    const float texWidth = 1600.0f;
    const float winWidth = (float)AEGfxGetWindowWidth();
    const float winHeight = (float)AEGfxGetWindowHeight() * 1.5f;

    // How much this layer should scroll on screen.
    float scroll = cameraX * parallaxFactor;

    // Screen-space starting position of the repeating texture strip.
    float startScreenX = -fmodf(scroll, texWidth);
    if (startScreenX > 0.0f) {
        startScreenX -= texWidth;
    }

    // Enough tiles to fully cover the screen plus extra buffer.
    const int tileCount = (int)(winWidth / texWidth) + 4;

    AEGfxTextureSet(pTex, 0, 0);

    AEMtx33 scale;
    AEMtx33 trans;
    AEMtx33 m;
    AEMtx33Scale(&scale, texWidth, winHeight);

    for (int i = -1; i <= tileCount; ++i) {
        const float screenX = startScreenX + (i * texWidth);

        // Convert desired screen-space location into world-space
        // because the gameplay camera is already active.
        const float worldX = cameraX + screenX;

        AEMtx33Trans(&trans, worldX, offsetY);
        AEMtx33Concat(&m, &trans, &scale);

        AEGfxSetTransform(m.m);
        AEGfxMeshDraw(pMeshBG, AE_GFX_MDM_TRIANGLES);
    }
}

void Environment_Load()
{
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f,
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pMeshBG = AEGfxMeshEnd();

    pTexBG1 = AEGfxTextureLoad("Assets/bg_layer1.png");
    pTexBG2 = AEGfxTextureLoad("Assets/bg_layer2.png");
    pTexBG3 = AEGfxTextureLoad("Assets/bg_layer3.png");
    pTexBG4 = AEGfxTextureLoad("Assets/bg_layer4.png");

    if (!pTexBG1 || !pTexBG2 || !pTexBG3 || !pTexBG4) {
        printf("WARNING: Some background layers failed to load.\n");
    }
}

void Environment_Init() {}

void Environment_Update()
{
    goToSettings(currentState);
}

void Environment_Draw()
{
    if (!pMeshBG) {
        return;
    }

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);
    AEGfxSetTransparency(1.0f);

    extern float g_dt;
    static float cloudTime = 0.0f;
    cloudTime += g_dt;

    float cloudBobOffset = sinf(cloudTime * 1.5f) * 20.0f;

    float drawX = Camera_GetX();
    float drawY = Camera_GetY();

    if (currentState != GS_PLAYING) {
        drawX = 0.0f;
        drawY = 0.0f;
    }

    (void)drawY; // reserved for future vertical parallax use

    DrawLayer(pTexBG1, drawX, 0.0f, 0.0f);
    DrawLayer(pTexBG2, drawX, 0.2f, cloudBobOffset);
    DrawLayer(pTexBG3, drawX, 0.4f, 0.0f);
    DrawLayer(pTexBG4, drawX, 0.6f, 0.0f);
}

void Environment_Free() {}

void Environment_Unload()
{
    if (pMeshBG) {
        AEGfxMeshFree(pMeshBG);
        pMeshBG = 0;
    }

    if (pTexBG1) { AEGfxTextureUnload(pTexBG1); pTexBG1 = 0; }
    if (pTexBG2) { AEGfxTextureUnload(pTexBG2); pTexBG2 = 0; }
    if (pTexBG3) { AEGfxTextureUnload(pTexBG3); pTexBG3 = 0; }
    if (pTexBG4) { AEGfxTextureUnload(pTexBG4); pTexBG4 = 0; }
}
