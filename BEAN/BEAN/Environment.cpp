#include "Environment.hpp"
#include "Main.hpp"
#include "Utils.hpp"
#include "Camera.hpp"
#include <math.h>
#include <stdio.h>

// ========================================================
//                 INTERNAL VARIABLES
// ========================================================

// A simple 1x1 square mesh used as a canvas to draw all our background textures onto
static AEGfxVertexList* pMeshBG = 0;

// --- Parallax Textures ---
static AEGfxTexture* pTexBG1 = 0; // Farthest layer (Sky) - Moves the slowest
static AEGfxTexture* pTexBG2 = 0; // Far layer (Clouds/Distant Mountains)
static AEGfxTexture* pTexBG3 = 0; // Mid layer (Hills)
static AEGfxTexture* pTexBG4 = 0; // Near layer (Foreground) - Moves the fastest

// ========================================================
//                 CORE PARALLAX LOGIC
// ========================================================

// This function does the heavy lifting. It takes a single texture and repeats it 
// endlessly across the screen, moving it at a specific speed to create fake 3D depth.
static void DrawLayer(AEGfxTexture* pTex, float cameraX, float parallaxFactor, float offsetY)
{
    if (!pTex || !pMeshBG) {
        return;
    }

    const float texWidth = 1600.0f; // Width of your background assets
    const float winWidth = (float)AEGfxGetWindowWidth();

    // We scale the height by 1.5x so the background goes high enough into the sky
    // that the player doesn't see the top edge when they jump high.
    const float winHeight = (float)AEGfxGetWindowHeight() * 1.5f;

    // Calculate how much this specific layer should be shifted based on the camera's X position.
    // A factor of 0.0 means it stays glued to the camera (like the sky). 
    // A factor of 1.0 means it moves exactly with the foreground platforms.
    float scroll = cameraX * parallaxFactor;

    // Use modulo (fmodf) to find the remainder. This creates the "infinite treadmill" effect.
    // When the texture scrolls completely off-screen, it instantly snaps back to 0.
    float startScreenX = -fmodf(scroll, texWidth);
    if (startScreenX > 0.0f) {
        startScreenX -= texWidth; // Ensures we always start drawing slightly off-screen to the left
    }

    // Figure out how many texture tiles we need to draw side-by-side to cover the whole window.
    // We add +4 buffer tiles just to be absolutely safe so the edges never pop in.
    const int tileCount = (int)(winWidth / texWidth) + 4;

    AEGfxTextureSet(pTex, 0, 0);

    AEMtx33 scale;
    AEMtx33 trans;
    AEMtx33 m;

    // Scale our 1x1 mesh up to the size of the background texture
    AEMtx33Scale(&scale, texWidth, winHeight);

    // Loop through and draw our row of tiles
    for (int i = -1; i <= tileCount; ++i) {
        // Calculate where on the screen this specific tile belongs
        const float screenX = startScreenX + (i * texWidth);

        // Convert the screen-space coordinate back into world-space.
        // We have to do this because the engine's Camera system is going to shift 
        // EVERYTHING by the cameraX later in the render pipeline!
        const float worldX = cameraX + screenX;

        // Apply translation and scale, then draw
        AEMtx33Trans(&trans, worldX, offsetY);
        AEMtx33Concat(&m, &trans, &scale);

        AEGfxSetTransform(m.m);
        AEGfxMeshDraw(pMeshBG, AE_GFX_MDM_TRIANGLES);
    }
}

// ========================================================
//                 LIFECYCLE FUNCTIONS
// ========================================================

void Environment_Load()
{
    // Generate the generic 1x1 square mesh we use for all layers
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f,
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pMeshBG = AEGfxMeshEnd();

    // Load the 4 depth layers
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
    // Check if the user pressed the hotkey to open the settings menu
    goToSettings(currentState);
}

void Environment_Draw()
{
    if (!pMeshBG) {
        return;
    }

    // Set up standard rendering states for transparent textures
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);
    AEGfxSetTransparency(1.0f);

    extern float g_dt;
    static float cloudTime = 0.0f;
    cloudTime += g_dt;

    // Use a sine wave to make the cloud layer slowly float up and down.
    // 1.5f controls the speed of the bobbing, 20.0f controls how high/low it goes.
    float cloudBobOffset = sinf(cloudTime * 1.5f) * 20.0f;

    // Grab the current camera position to anchor our layers
    float drawX = Camera_GetX();
    float drawY = Camera_GetY();

    // If we are currently sitting in the Main Menu (not actively playing), 
    // we lock the background coordinates to 0,0 so it acts like a static wallpaper.
    if (currentState != GS_PLAYING) {
        drawX = 0.0f;
        drawY = 0.0f;
    }

    (void)drawY; // Explicitly cast to void to prevent compiler warnings about an unused variable

    // Draw the layers from back to front!
    // The third parameter is the Parallax Factor.
    // 0.0 = Locked to camera (Sky)
    // 0.6 = Moves relatively fast (Foreground)
    DrawLayer(pTexBG1, drawX, 0.0f, 0.0f);
    DrawLayer(pTexBG2, drawX, 0.2f, cloudBobOffset); // Apply the sine wave offset to the clouds!
    DrawLayer(pTexBG3, drawX, 0.4f, 0.0f);
    DrawLayer(pTexBG4, drawX, 0.6f, 0.0f);
}

void Environment_Free() {}

void Environment_Unload()
{
    // Clean up GPU memory
    if (pMeshBG) {
        AEGfxMeshFree(pMeshBG);
        pMeshBG = 0;
    }

    if (pTexBG1) { AEGfxTextureUnload(pTexBG1); pTexBG1 = 0; }
    if (pTexBG2) { AEGfxTextureUnload(pTexBG2); pTexBG2 = 0; }
    if (pTexBG3) { AEGfxTextureUnload(pTexBG3); pTexBG3 = 0; }
    if (pTexBG4) { AEGfxTextureUnload(pTexBG4); pTexBG4 = 0; }
}