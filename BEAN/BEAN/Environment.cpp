#include "Environment.hpp"
#include "AEFrameRateController.h"
#include "Main.hpp"
#include "Utils.hpp" // Required for goToSettings
#include <stdio.h> 
#include "Player.hpp"

extern Player hamster;

Platform Platforms[GET_PLATFORM_INSTANCE_NUM];

// Internal Mash variables
static AEGfxVertexList* pMeshBG = 0; // Separate mesh for backgrounds (usually bigger)

// --- TEXTURES ---
// RESTORED: Background Layers
static AEGfxTexture* pTexBG1 = 0; // Farthest (sky)
static AEGfxTexture* pTexBG2 = 0; // Far
static AEGfxTexture* pTexBG3 = 0; // Mid
static AEGfxTexture* pTexBG4 = 0;  //Near
//static AEGfxTexture* pTexGround = 0;

void Environment_Load()
{
    // 1. Create Platform Mesh (Square)
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f, 0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f, 0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pMeshPlatform = AEGfxMeshEnd();

    // 2. Create Background Mesh (Same shape, but separate pointer for safety)
    // We reuse the same mesh for simplicity since both are squares.
    pMeshBG = pMeshPlatform;

    //pTexGround = AEGfxTextureLoad("Assets/ground_green.png");

    // 4. RESTORED: Load Background Layers
    pTexBG1 = AEGfxTextureLoad("Assets/bg_layer1.png");
    pTexBG2 = AEGfxTextureLoad("Assets/bg_layer2.png");
    pTexBG3 = AEGfxTextureLoad("Assets/bg_layer3.png");
    pTexBG4 = AEGfxTextureLoad("Assets/bg_layer4.png");

    if (!pTexBG1 || !pTexBG2) printf("WARNING: Some background layers failed to load.\n");
}

void Environment_Init(){}

void Environment_Update()
{
    goToSettings(currentState);
}

void DrawLayer(AEGfxTexture* pTex, float playerX, float playerY, float parallaxFactor) {
    if (!pTex) return;

    float texWidth = 1600.0f;  // Matches your screen/asset width
    float texHeight = 900.0f;

    // 1. Calculate how much the background has "slipped" relative to the player
    // A factor of 0.1f means the background moves at 10% of the player's speed
    float relativeScroll = -(playerX * parallaxFactor);

    // 2. Wrap the position so it's always between -texWidth and 0
    float offsetX = fmodf(relativeScroll, texWidth);
    if (offsetX > 0) offsetX -= texWidth;

    AEGfxTextureSet(pTex, 0, 0);
    AEMtx33 scale, trans, m;
    AEMtx33Scale(&scale, texWidth, texHeight);

    // 3. Draw TWO tiles to ensure the screen is always covered
    for (int i = 0; i < 2; ++i) {
        // We add playerX/Y because the Camera is attached to the player.
        // This 'pins' the background to the camera view.
        float finalX = playerX + offsetX + (i * texWidth);

        AEMtx33Trans(&trans, finalX, playerY);
        AEMtx33Concat(&m, &trans, &scale);

        AEGfxSetTransform(m.m);
        AEGfxMeshDraw(pMeshBG, AE_GFX_MDM_TRIANGLES);
    }
}

void Environment_Draw()
{
    if (!pMeshPlatform) return;

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    // Layer 1: Sky (Solid color, doesn't need to tile/scroll)
    DrawLayer(pTexBG1, hamster.position.x, hamster.position.y, 0.0f);
    // Layer 2: Clouds (Moves very slowly)
    DrawLayer(pTexBG2, hamster.position.x, hamster.position.y, 0.45f);
    // Layer 3: Far Hills
    DrawLayer(pTexBG3, hamster.position.x, hamster.position.y, 0.45f);
    // Layer 4: Near Hills/Trees (Moves faster)
    DrawLayer(pTexBG4, hamster.position.x, hamster.position.y, 0.45f);

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);
    AEGfxSetTransparency(1.0f);

    // --- DRAW PLATFORMS ---
    AEGfxTextureSet(pTexPlatform, 0, 0);
}

void Environment_Free() {
}

void Environment_Unload()
{
    if (pMeshPlatform) {
        AEGfxMeshFree(pMeshPlatform);
        pMeshPlatform = 0;
    }

    // Clean up textures
    //if (pTexGround) { AEGfxTextureUnload(pTexGround); pTexGround = 0; }
    if (pTexBG1) { AEGfxTextureUnload(pTexBG1); pTexBG1 = 0; }
    if (pTexBG2) { AEGfxTextureUnload(pTexBG2); pTexBG2 = 0; }
    if (pTexBG3) { AEGfxTextureUnload(pTexBG3); pTexBG3 = 0; }
    if (pTexBG4) { AEGfxTextureUnload(pTexBG4); pTexBG4 = 0; }
}