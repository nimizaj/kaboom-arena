#include "Environment.hpp"
#include "AEFrameRateController.h"
#include "Utils.hpp"

extern int gGameRunning;

// Internal list of all environment objects
static std::vector<GameObject> g_EnvironmentObjects;
static std::vector<GameObject> g_Platforms;

// FIX: Only define this ONCE and use AEGfxVertexList*
static AEGfxVertexList* g_CommonMesh = nullptr;

// Allocate memory for the backgrounds
GameObject BG_Layer1, BG_Layer2, BG_Layer3, BG_Layer4, ground_green;

void CreateGameObject(GameObject& obj, const char* texturePath, AEGfxVertexList* mesh, float x, float y, float sx, float sy) {
    obj.pTex = AEGfxTextureLoad(texturePath);
    obj.pMesh = mesh;
    obj.x = x;
    obj.y = y;
    obj.scaleX = sx;
    obj.scaleY = sy;
    obj.rotation = 0.0f;
}

void DrawGameObject(GameObject& obj) {
    if (!obj.pTex || !obj.pMesh) return;

    AEMtx33 scale, rotate, translate, transform;
    AEMtx33Scale(&scale, obj.scaleX, obj.scaleY);
    AEMtx33Rot(&rotate, obj.rotation);
    AEMtx33Trans(&translate, obj.x, obj.y);

    AEMtx33Concat(&transform, &rotate, &scale);
    AEMtx33Concat(&transform, &translate, &transform);

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);
    AEGfxSetTransparency(1.0f);

    AEGfxTextureSet(obj.pTex, 0, 0);
    AEGfxSetTransform(transform.m);

    AEGfxMeshDraw(obj.pMesh, AE_GFX_MDM_TRIANGLES);
}

void UnloadGameObject(GameObject& obj) {
    if (obj.pTex) {
        AEGfxTextureUnload(obj.pTex);
        obj.pTex = nullptr;
    }
}

void Environment_Init() {
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f,
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    g_CommonMesh = AEGfxMeshEnd();

    // Setup 5 floating platforms at different spots
    float platformPositions[5][2] = {
        { -400.0f,  100.0f },
        {  400.0f,  200.0f },
        {    0.0f,    0.0f },
        { -600.0f, -150.0f },
        {  600.0f, -100.0f }
    };

    for (int i = 0; i < 5; ++i) {
        GameObject platform;
        platform.pMesh = g_CommonMesh;
        // You can use the same texture for all of them!
        platform.pTex = AEGfxTextureLoad("Assets/ground_green.png");
        platform.x = platformPositions[i][0];
        platform.y = platformPositions[i][1];
        platform.scaleX = 300.0f; // Smaller than the floor
        platform.scaleY = 50.0f;
        platform.rotation = 0;

        g_Platforms.push_back(platform);
    }

    // Set up Layer 1 Properties
    BG_Layer1.pMesh = g_CommonMesh;
    BG_Layer1.pTex = AEGfxTextureLoad("Assets/bg_layer1.png"); // Loading the texture
    BG_Layer1.x = 0; BG_Layer1.y = 0;
    BG_Layer1.scaleX = 1600.0f; BG_Layer1.scaleY = 900.0f;
    BG_Layer1.rotation = 0;

    // Set up Layer 2 Properties
    BG_Layer2.pMesh = g_CommonMesh;
    BG_Layer2.pTex = AEGfxTextureLoad("Assets/bg_layer2.png"); // Loading the texture
    BG_Layer2.x = 0; BG_Layer2.y = 0;
    BG_Layer2.scaleX = 1600.0f; BG_Layer2.scaleY = 900.0f;
    BG_Layer2.rotation = 0;

    // Set up Layer 3 Properties
    BG_Layer3.pMesh = g_CommonMesh;
    BG_Layer3.pTex = AEGfxTextureLoad("Assets/bg_layer3.png"); // Loading the texture
    BG_Layer3.x = 0; BG_Layer3.y = 0;
    BG_Layer3.scaleX = 1600.0f; BG_Layer3.scaleY = 900.0f;
    BG_Layer3.rotation = 0;

    // Set up Layer 4 Properties
    BG_Layer4.pMesh = g_CommonMesh;
    BG_Layer4.pTex = AEGfxTextureLoad("Assets/bg_layer4.png"); // Loading the texture
    BG_Layer4.x = 0; BG_Layer4.y = 0;
    BG_Layer4.scaleX = 1600.0f; BG_Layer4.scaleY = 900.0f;
    BG_Layer4.rotation = 0;

    // Set up ground green Properties
    ground_green.pMesh = g_CommonMesh;
    ground_green.pTex = AEGfxTextureLoad("Assets/ground_green.png"); // Loading the texture
    ground_green.x = 0; ground_green.y = -450;
    ground_green.scaleX = 1650.0f; ground_green.scaleY = 110.0f;
    ground_green.rotation = 0;

}

void Environment_Update(float dt) {

    DrawGameObject(BG_Layer1);
    DrawGameObject(BG_Layer2);
    DrawGameObject(BG_Layer3);
    DrawGameObject(BG_Layer4);
    DrawGameObject(ground_green);

    for (GameObject& plat : g_Platforms) {
        DrawGameObject(plat);
    }

}

void Environment_Render() {
    AEGfxSetBackgroundColor(0.0f, 0.0f, 0.0f);
    for (GameObject& obj : g_EnvironmentObjects) {
        DrawGameObject(obj);
    }
}

void Environment_Exit() {
    for (GameObject& obj : g_EnvironmentObjects) {
        UnloadGameObject(obj);
    }
    g_EnvironmentObjects.clear();

    if (g_CommonMesh) {
        AEGfxMeshFree(g_CommonMesh);
        g_CommonMesh = nullptr;
    }

    // Unload the vector objects
    for (GameObject& plat : g_Platforms) {
        UnloadGameObject(plat);
    }
    g_Platforms.clear();

    // BEFORE EXIT: Free the textures just like your guide
    UnloadGameObject(BG_Layer1);
    UnloadGameObject(BG_Layer2);
    UnloadGameObject(BG_Layer3);
    UnloadGameObject(BG_Layer4);
    UnloadGameObject(ground_green);

}

// Main
//int APIENTRY wWinMain(
//    _In_ HINSTANCE hInstance,
//    _In_opt_ HINSTANCE hPrevInstance,
//    _In_ LPWSTR lpCmdLine,
//    _In_ int nCmdShow)
//{
//    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
//
//    UNREFERENCED_PARAMETER(hPrevInstance);
//    UNREFERENCED_PARAMETER(lpCmdLine);
//
//    AESysInit(hInstance, nCmdShow, 1600, 900, 1, 60, true, NULL);
//    AESysSetWindowTitle("Kaboom Arena");
//
//    Environment_Init();
//    while (gGameRunning)
//    {
//        AESysFrameStart();
//
//        float dt = 1.0f / AEFrameRateControllerGetFrameRate();
//        Environment_Update(dt);
//
//        if (AEInputCheckTriggered(AEVK_ESCAPE) || !AESysDoesWindowExist())
//            gGameRunning = 0;
//
//        AESysFrameEnd();
//    }
//
//    AESysExit();
//    return 0;
//}