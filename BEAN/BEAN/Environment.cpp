#include "Environment.hpp"
#include "AEFrameRateController.h"
#include "Utils.hpp"

extern int gGameRunning;

// Internal list of all environment objects
std::vector<GameObject> environmentObjects; //container for general object
std::vector<GameObject> Platforms; //container for platforms only

AEGfxVertexList* commonMesh = nullptr; //shared square shape for all

// Allocate memory for the backgrounds
GameObject BG_Layer1, BG_Layer2, BG_Layer3, BG_Layer4, ground_green;

// Initialize a game object's properties
void CreateObject(GameObject& obj, const char* texturePath, AEGfxVertexList* mesh, float x, float y, float sx, float sy) {
    obj.pTex = AEGfxTextureLoad(texturePath); //load image
    obj.pMesh = mesh; //assign square
    obj.x = x; //set horizontal position
    obj.y = y; //set vertical position
    obj.scaleX = sx; //set widith size
    obj.scaleY = sy; //set height size
    obj.rotation = 0.0f; //initialised rotation to 0
}

// Draw an object to the screen
void DrawObject(GameObject& obj) {
    if (!obj.pTex || !obj.pMesh) return; //don't draw if texture or mesh missing

    AEMtx33 scale, rotate, translate, transform; //Matrix variables
    AEMtx33Scale(&scale, obj.scaleX, obj.scaleY); //scaling matrix
    AEMtx33Rot(&rotate, obj.rotation); //rotation matrix
    AEMtx33Trans(&translate, obj.x, obj.y); //translation matrix

    AEMtx33Concat(&transform, &rotate, &scale); //add rotate and scale
    AEMtx33Concat(&transform, &translate, &transform); //add translate to rotate and scale

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE); //use texture
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f); //white base colour
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f); //no extra colour
    AEGfxSetBlendMode(AE_GFX_BM_BLEND); //enable blending
    AEGfxSetTransparency(1.0f); //opaque

    AEGfxTextureSet(obj.pTex, 0, 0); //bind object's texture
    AEGfxSetTransform(transform.m); //set calculated position or scale

    AEGfxMeshDraw(obj.pMesh, AE_GFX_MDM_TRIANGLES); //draw shape
}

// Clean up
void UnloadObject(GameObject& obj) {
    if (obj.pTex) {
        AEGfxTextureUnload(obj.pTex); //remove texture from memory
        obj.pTex = nullptr; //reset pointer
    }
}

// Runs once at start
void Environment_Init() {
    AEGfxMeshStart();
    AEGfxTriAdd( 
        -0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f,
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f); //triangle 1 of square
    AEGfxTriAdd(
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f); //triangle 2 of square

    commonMesh = AEGfxMeshEnd(); //save square so can use again

    // Setup 5 floating platforms at different spots
    float platformPositions[5][2] = {
        { -400.0f,  -300.0f },
        {  400.0f,  -300.0f },
        {    0.0f,    -150.0f },
        { -600.0f, -150.0f },
        {  600.0f, -150.0f }
    };

    for (int i = 0; i < 5; ++i) { //loop to create platforms
        GameObject platform; //create temp obj
        platform.pMesh = commonMesh; //use square mesh
        platform.pTex = AEGfxTextureLoad("Assets/ground_green.png"); //load platform asset
        platform.x = platformPositions[i][0]; //set x position 
        platform.y = platformPositions[i][1]; //set y position
        platform.scaleX = 300.0f; //set width
        platform.scaleY = 50.0f; //set height
        platform.rotation = 0; //no rotation

        Platforms.push_back(platform); //add to list
    }
}

void BG_Init() {

    // Set up bg Layer 1 
    BG_Layer1.pMesh = commonMesh;
    BG_Layer1.pTex = AEGfxTextureLoad("Assets/bg_layer1.png");
    BG_Layer1.x = 0; BG_Layer1.y = 0;
    BG_Layer1.scaleX = 1600.0f; BG_Layer1.scaleY = 900.0f;
    BG_Layer1.rotation = 0;

    // Set up Layer 2 
    BG_Layer2.pMesh = commonMesh;
    BG_Layer2.pTex = AEGfxTextureLoad("Assets/bg_layer2.png");
    BG_Layer2.x = 0; BG_Layer2.y = 0;
    BG_Layer2.scaleX = 1600.0f; BG_Layer2.scaleY = 900.0f;
    BG_Layer2.rotation = 0;

    // Set up Layer 3 
    BG_Layer3.pMesh = commonMesh;
    BG_Layer3.pTex = AEGfxTextureLoad("Assets/bg_layer3.png");
    BG_Layer3.x = 0; BG_Layer3.y = 0;
    BG_Layer3.scaleX = 1600.0f; BG_Layer3.scaleY = 900.0f;
    BG_Layer3.rotation = 0;

    // Set up Layer 4 
    BG_Layer4.pMesh = commonMesh;
    BG_Layer4.pTex = AEGfxTextureLoad("Assets/bg_layer4.png");
    BG_Layer4.x = 0; BG_Layer4.y = 0;
    BG_Layer4.scaleX = 1600.0f; BG_Layer4.scaleY = 900.0f;
    BG_Layer4.rotation = 0;

    // Set up ground green 
    ground_green.pMesh = commonMesh;
    ground_green.pTex = AEGfxTextureLoad("Assets/ground_green.png");
    ground_green.x = 0; ground_green.y = -450;
    ground_green.scaleX = 1650.0f; ground_green.scaleY = 110.0f;
    ground_green.rotation = 0;
}

void Environment_Update(float dt) {

    DrawObject(BG_Layer1);
    DrawObject(BG_Layer2);
    DrawObject(BG_Layer3);
    DrawObject(BG_Layer4);
    DrawObject(ground_green);

    goToSettings(currentState);

    for (GameObject& plat : Platforms) { //loop thru platform list
        DrawObject(plat);
    }

}

void Environment_Render() {
    AEGfxSetBackgroundColor(0.0f, 0.0f, 0.0f); //black bg
    for (GameObject& obj : environmentObjects) { //loop thru general list
        DrawObject(obj);
    }
}

void Environment_Exit() {
    for (GameObject& obj : environmentObjects) {
        UnloadObject(obj);
    }
    environmentObjects.clear();

    if (commonMesh) {
        AEGfxMeshFree(commonMesh);
        commonMesh = nullptr;
    }

    // Unload vector objects
    for (GameObject& plat : Platforms) {
        UnloadObject(plat);
    }
    Platforms.clear();

    // Free textures
    UnloadObject(BG_Layer1);
    UnloadObject(BG_Layer2);
    UnloadObject(BG_Layer3);
    UnloadObject(BG_Layer4);
    UnloadObject(ground_green);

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