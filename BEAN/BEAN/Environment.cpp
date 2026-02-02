#include "Environment.hpp"
#include "AEFrameRateController.h"
#include "Main.hpp"
#include "Utils.hpp" // Required for goToSettings
#include <stdio.h> 
#include "Player.hpp"

extern Player hamster;

Platform Platforms[GET_PLATFORM_INSTANCE_NUM];
static AEGfxVertexList* pMeshBG = 0; // Separate mesh for backgrounds (usually bigger)

// --- TEXTURES ---
// RESTORED: Background Layers
static AEGfxTexture* pTexBG1 = 0;
static AEGfxTexture* pTexBG2 = 0;
static AEGfxTexture* pTexBG3 = 0;
static AEGfxTexture* pTexBG4 = 0;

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

   ///*  3. Load Platform Texture*/
   // pTexPlatform = AEGfxTextureLoad("Assets/ground_green.png");
   // if (!pTexPlatform) printf("ERROR: Failed to load Platform texture!\n");

    // 4. RESTORED: Load Background Layers
    pTexBG1 = AEGfxTextureLoad("Assets/bg_layer1.png");
    pTexBG2 = AEGfxTextureLoad("Assets/bg_layer2.png");
    pTexBG3 = AEGfxTextureLoad("Assets/bg_layer3.png");
    pTexBG4 = AEGfxTextureLoad("Assets/bg_layer4.png");

    if (!pTexBG1 || !pTexBG2) printf("WARNING: Some background layers failed to load.\n");
}

void Environment_Init()
{
    //// Reset platforms
    //for (int i = 0; i < GET_PLATFORM_INSTANCE_NUM; ++i) {
    //    Platforms[i].Current_State = 0;
    //}

    //// -- Platform Setup (Matches your new code) --
    //// Floor
    //Platforms[0].Current_State = 1;
    //Platforms[0].position.x = 0.0f; Platforms[0].position.y = -250.0f;
    //Platforms[0].scale.x = 1650.0f;  Platforms[0].scale.y = 110.0f;
    //Platforms[0].color = 0xFF888888;

    //// Left Ledge
    //Platforms[1].Current_State = 1;
    //Platforms[1].position.x = -300.0f; Platforms[1].position.y = -50.0f;
    //Platforms[1].scale.x = 200.0f;     Platforms[1].scale.y = 30.0f;
    //Platforms[1].color = 0xFF880000;

    //// Right Ledge
    //Platforms[2].Current_State = 1;
    //Platforms[2].position.x = 300.0f; Platforms[2].position.y = -50.0f;
    //Platforms[2].scale.x = 200.0f;    Platforms[2].scale.y = 30.0f;
    //Platforms[2].color = 0xFF880000;

    //// Top Center
    //Platforms[3].Current_State = 1;
    //Platforms[3].position.x = 0.0f; Platforms[3].position.y = 150.0f;
    //Platforms[3].scale.x = 150.0f;  Platforms[3].scale.y = 30.0f;
    //Platforms[3].color = 0xFF008800;
}

void Environment_Update()
{
    goToSettings(currentState);
}

// Helper function to draw a full-screen background layer
void DrawLayer(AEGfxTexture* pTex, float x, float y) {
    if (!pTex) return;

    AEGfxTextureSet(pTex, 0, 0);
    AEMtx33 scale, trans, m;

    // Scale to match screen size
    AEMtx33Scale(&scale, 1600.0f, 900.0f);

    AEMtx33Trans(&trans, x, y);

    AEMtx33Concat(&m, &trans, &scale);

    AEGfxSetTransform(m.m);
    AEGfxMeshDraw(pMeshBG, AE_GFX_MDM_TRIANGLES);
}

void Environment_Draw()
{
    if (!pMeshPlatform) return;

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);
    AEGfxSetTransparency(1.0f);

    // --- DRAW BACKGROUND LAYERS ---
    // Because the Camera is locked to the player, drawing the background
    // at the player's position makes it look static

    // Far back layer (Sky)
    DrawLayer(pTexBG1, hamster.position.x, hamster.position.y);

    // --- 2. DRAW PLATFORMS ---
    //AEGfxTextureSet(pTexPlatform, 0, 0);
    // Middle layers - Move slightly less than the player for "Parallax" depth
    // (hamster.x * 0.9 means it scrolls slowly)
    DrawLayer(pTexBG2, hamster.position.x * 0.95f, hamster.position.y * 0.95f);
    DrawLayer(pTexBG3, hamster.position.x * 0.90f, hamster.position.y * 0.90f);
    DrawLayer(pTexBG4, hamster.position.x * 0.85f, hamster.position.y * 0.85f);

    // --- DRAW PLATFORMS ---
    AEGfxTextureSet(pTexPlatform, 0, 0);

    for (int i = 0; i < GET_PLATFORM_INSTANCE_NUM; ++i)
    {
        if (Platforms[i].Current_State == 0) continue;

    //for (int i = 0; i < GET_PLATFORM_INSTANCE_NUM; ++i)
    //{
    //    if (Platforms[i].Current_State == 0) continue;

    //    // Matrix Math (With Rotation support restored)
    //    AEMtx33 scale, rot, trans, result;
    //    AEMtx33Scale(&scale, Platforms[i].scale.x, Platforms[i].scale.y);
    //    AEMtx33Rot(&rot, 0.0f); // RESTORED: Rotation (set to 0 for now)
    //    AEMtx33Trans(&trans, Platforms[i].position.x, Platforms[i].position.y);

    //    // Order: Scale -> Rotate -> Translate
    //    AEMtx33Concat(&result, &rot, &scale);
    //    AEMtx33Concat(&result, &trans, &result);

    //    AEGfxSetTransform(result.m);
    //    AEGfxMeshDraw(pMeshPlatform, AE_GFX_MDM_TRIANGLES);
    //}
}

void Environment_Free() {}

void Environment_Unload()
{
    if (pMeshPlatform) {
        AEGfxMeshFree(pMeshPlatform);
        pMeshPlatform = 0;
    }

    // Clean up textures
    //if (pTexPlatform) { AEGfxTextureUnload(pTexPlatform); pTexPlatform = 0; }
    if (pTexBG1) { AEGfxTextureUnload(pTexBG1); pTexBG1 = 0; }
    if (pTexBG2) { AEGfxTextureUnload(pTexBG2); pTexBG2 = 0; }
    if (pTexBG3) { AEGfxTextureUnload(pTexBG3); pTexBG3 = 0; }
    if (pTexBG4) { AEGfxTextureUnload(pTexBG4); pTexBG4 = 0; }
}