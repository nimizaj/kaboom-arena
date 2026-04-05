//Afif, Yuan Ning
#include "Modifiers.hpp"
#include "Main.hpp"
#include "AEEngine.h"
#include "SFX.hpp"
#include "Utils.hpp"
#include <stdio.h>
#include <math.h>

// UI layout constants for the scrolling list
const float SCROLL_SPEED = 0.05f;
const float MAX_SCROLL_VAL = 1.0f;
const float ROW_SPACING_WORLD = 120.0f;
const float LIST_START_Y_WORLD = 250.0f;

// Scrollbar metrics
const float SCROLLBAR_X = 770.0f;
const float TRACK_HEIGHT = 600.0f;
const float THUMB_HEIGHT = 80.0f;
const float THUMB_TRAVEL = 500.0f;

struct ModifierUI {
    const char* name;
    const char* desc;
    bool* flag;
    float multiplier;
};

static s8 modFont = -1;
static s8 descFont = -1;
static s8 titleFont = -1;
static AEGfxVertexList* whiteMesh = nullptr;
static float scrollAmount = 0.0f; // Range: 0.0 to 1.0

// Data table for all available game modifiers
static ModifierUI modList[] = {
    { "Moon Gravity", "Lowers gravity for slower and higher jumps.", &activeMods.moonGravity, 0.5f },
    { "Invisibility", "Hammy is invisible.", &activeMods.shadowHamster, 0.5f },
    { "Fragile", "You only have 1 Life.", &activeMods.fragile, 1.0f },
    { "Slow Mode", "Movement speed is reduced.", &activeMods.slowMode, 0.5f },
    { "No Dash", "Dashing ability is disabled.", &activeMods.noDash, 0.5f },
    { "Chonk Mode", "Larger Hammy and harder to move.", &activeMods.chonkMode, 0.5f },
    { "Armageddon", "Hazards ramp faster and spawn more aggressively.", &activeMods.armageddon, 1.0f },
    { "Item Drought", "Power-ups disabled.", &activeMods.itemDrought, 1.0f },
    { "Heavyweight", "Hammy falls faster, higher gravity.", &activeMods.heavyweight, 0.5f }
};

static const int numMods = sizeof(modList) / sizeof(ModifierUI);

// Transition state variables
static bool isLoadingScreen = false;
static float loadingTimer = 0.0f;
static const float LOADING_DURATION = 2.5f;

// Textures and meshes for the loading animation
static AEGfxTexture* pTexLoadingHamster = nullptr;
static AEGfxTexture* pTexChocTarget = nullptr;
static AEGfxVertexList* pMeshLoadingHamster = nullptr;
static AEGfxVertexList* pMeshSquare = nullptr;
static AEGfxVertexList* pMeshSolidBlack = nullptr;

void Modifiers_Init()
{
    // Reset the loading screen flags so they don't carry over from previous session
    isLoadingScreen = false;
    loadingTimer = 0.0f;

    //  Reset the scroll position to the top of the list
    scrollAmount = 0.0f;
}

void Modifiers_Load()
{
    // Load UI fonts
    modFont = AEGfxCreateFont("Assets/buggy-font.ttf", 30);
    descFont = AEGfxCreateFont("Assets/buggy-font.ttf", 18);
    titleFont = AEGfxCreateFont("Assets/buggy-font.ttf", 70);

    // Create a base white square mesh for standard UI buttons
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f,
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    whiteMesh = AEGfxMeshEnd();

    scrollAmount = 0.0f;

    // Load textures for the loading screen transition
    pTexLoadingHamster = AEGfxTextureLoad("Assets/walkright.png");
    pTexChocTarget = AEGfxTextureLoad("Assets/chocolate.png");

    // Create hamster sprite mesh (maps to the 6-frame sprite sheet)
    float u = 0.5f;
    float v = 0.333f;
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, v, 0.5f, -0.5f, 0xFFFFFFFF, u, v, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, u, v, 0.5f, 0.5f, 0xFFFFFFFF, u, 0.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pMeshLoadingHamster = AEGfxMeshEnd();

    // Standard square mesh for the chocolate items
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f, 0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f, 0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pMeshSquare = AEGfxMeshEnd();

    // Solid black mesh used to fade the screen out
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFF000000, 0, 0, 0.5f, -0.5f, 0xFF000000, 0, 0, -0.5f, 0.5f, 0xFF000000, 0, 0);
    AEGfxTriAdd(0.5f, -0.5f, 0xFF000000, 0, 0, 0.5f, 0.5f, 0xFF000000, 0, 0, -0.5f, 0.5f, 0xFF000000, 0, 0);
    pMeshSolidBlack = AEGfxMeshEnd();

    isLoadingScreen = false;
    loadingTimer = 0.0f;
}

void Modifiers_Update()
{
    float dt = (float)AEFrameRateControllerGetFrameTime();

    // Lock normal UI updates if the loading transition is currently playing
    if (isLoadingScreen) {
        loadingTimer += dt;
        if (loadingTimer >= LOADING_DURATION) {
            isLoadingScreen = false;
            nextState = GS_PLAYING;
        }
        return;
    }

    // Recalculate score multiplier based on active flags
    activeMods.scoreMultiplier = 1.0f;
    for (int i = 0; i < numMods; ++i) {
        if (*modList[i].flag) {
            activeMods.scoreMultiplier += modList[i].multiplier;
        }
    }

    // Process mouse wheel for the scrollbar
    s32 scrollDelta = 0;
    AEInputMouseWheelDelta(&scrollDelta);
    if (scrollDelta != 0) {
        scrollAmount -= (float)scrollDelta * SCROLL_SPEED;
    }

    // Clamp scroll value
    if (scrollAmount < 0.0f) scrollAmount = 0.0f;
    if (scrollAmount > MAX_SCROLL_VAL) scrollAmount = MAX_SCROLL_VAL;

    // Check for user clicks on the ON/OFF toggles
    if (AEInputCheckTriggered(AEVK_LBUTTON)) {
        AEVec2 mouse = GetCursorPosition();
        float scrollWorldOffset = scrollAmount * 400.0f;

        for (int i = 0; i < numMods; i++) {
            float currentY = LIST_START_Y_WORLD - (i * ROW_SPACING_WORLD) + scrollWorldOffset;

            // Handle 'ON' button click
            if (mouse.x > 275.0f && mouse.x < 425.0f &&
                mouse.y > currentY - 20.0f && mouse.y < currentY + 60.0f) {
                *modList[i].flag = true;
                SFX_Play(SFX_HOVER);
            }

            // Handle 'OFF' button click
            if (mouse.x > 425.0f && mouse.x < 575.0f &&
                mouse.y > currentY - 20.0f && mouse.y < currentY + 60.0f) {
                *modList[i].flag = false;
                SFX_Play(SFX_HOVER);
            }
        }
    }

    // Start game transition
    if (AEInputCheckTriggered(AEVK_RETURN)) {
        SFX_Play(SFX_HOVER);
        isLoadingScreen = true;
        loadingTimer = 0.0f;
    }

    // Return to main menu
    if (AEInputCheckTriggered(AEVK_ESCAPE)) nextState = GS_MENU;
}

void Modifiers_Draw()
{
    AEGfxSetBackgroundColor(0.1f, 0.1f, 0.2f);
    PrintText(modFont, "CHALLENGE MODIFIERS", -0.4f, 0.85f, 0.4f, 0.4f, 0.4f);

    float scrollOffset = scrollAmount * 400.0f;

    // Render the scrolling list of modifiers
    for (int i = 0; i < numMods; i++) {
        float currentY = LIST_START_Y_WORLD - (i * ROW_SPACING_WORLD) + scrollOffset;
        float currentYnew = currentY / 450.0f;

        // Simple clipping: don't render items off-screen
        if (currentYnew > 0.6f || currentYnew < -0.6f) continue;

        bool active = *(modList[i].flag);

        PrintText(modFont, modList[i].name, -0.8f, currentYnew + 0.05f, 0.4f, 0.4f, 0.4f);
        PrintText(descFont, modList[i].desc, -0.8f, currentYnew - 0.04f, 0.4f, 0.4f, 0.4f);

        AEGfxSetRenderMode(AE_GFX_RM_COLOR);

        // Draw 'ON' button (green if active, greyed out otherwise)
        if (active) AEGfxSetColorToMultiply(0.0f, 0.8f, 0.0f, 1.0f);
        else        AEGfxSetColorToMultiply(0.8f, 0.0f, 0.0f, 1.0f);
        DrawMesh(whiteMesh, { 350.0f, currentY + 20.0f }, 150.0f, 80.0f);

        // Draw 'OFF' button
        if (!active) AEGfxSetColorToMultiply(0.0f, 0.8f, 0.0f, 1.0f);
        else         AEGfxSetColorToMultiply(0.8f, 0.0f, 0.0f, 1.0f);
        DrawMesh(whiteMesh, { 500.0f, currentY + 20.0f }, 150.0f, 80.0f);

        AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
        AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
        PrintText(modFont, "ON", 0.4f, currentYnew);
        PrintText(modFont, "OFF", 0.58f, currentYnew);
    }

    // Render the scrollbar track
    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    AEGfxSetColorToMultiply(0.15f, 0.15f, 0.2f, 0.8f);
    DrawMesh(whiteMesh, { SCROLLBAR_X, 0.0f }, 12.0f, TRACK_HEIGHT);

    // Render the scrollbar thumb
    float thumbY = 250.0f - (scrollAmount * THUMB_TRAVEL);
    AEGfxSetColorToMultiply(0.95f, 0.45f, 0.87f, 1.0f);
    DrawMesh(whiteMesh, { SCROLLBAR_X, thumbY }, 12.0f, THUMB_HEIGHT);

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);

    PrintText(descFont, "PRESS [ENTER] TO START GAME", -0.32f, -0.75f, 1.0f, 0.9f, 0.2f);

    // Display updated multiplier
    char buf[64];
    sprintf_s(buf, "Total Multiplier: %.1fx", activeMods.scoreMultiplier);
    PrintText(modFont, buf, -0.43f, -0.85f, 0.4f, 0.4f, 0.4f);

    // Draw the loading screen overlay if triggered
    if (isLoadingScreen || loadingTimer > 0.0f) {

        float fadeOut = loadingTimer / 0.4f;
        if (fadeOut > 1.0f) fadeOut = 1.0f;

        // Darken the background
        AEGfxSetRenderMode(AE_GFX_RM_COLOR);
        AEGfxSetBlendMode(AE_GFX_BM_BLEND);
        AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, fadeOut);
        AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);

        AEMtx33 scale, trans, res;
        AEMtx33Scale(&scale, 4000.0f, 4000.0f);
        AEMtx33Trans(&trans, 0, 0);
        AEMtx33Concat(&res, &trans, &scale);
        AEGfxSetTransform(res.m);
        AEGfxMeshDraw(pMeshSolidBlack, AE_GFX_MDM_TRIANGLES);

        if (loadingTimer > 0.3f) {
            float alpha = (loadingTimer - 0.3f) / 0.3f;
            if (alpha > 1.0f) alpha = 1.0f;

            AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
            AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, alpha);

            // Pulsing loading text
            float textPulse = sinf(loadingTimer * 8.0f) * 0.02f;
            PrintText(titleFont, "LOADING...", -0.38f, -0.4f + textPulse);

            // Calculate the hamster's position sweeping across the screen
            float progress = loadingTimer / LOADING_DURATION;
            float startX = -800.0f;
            float endX = 800.0f;
            float hamsterX = startX + (progress * (endX - startX));
            float hamsterY = 50.0f;

            // Draw the chocolate trail
            if (pTexChocTarget && pMeshSquare) {
                AEGfxTextureSet(pTexChocTarget, 0, 0);

                int numChocs = 6;
                float chocSpacing = 220.0f;
                float firstChocX = -550.0f;

                for (int i = 0; i < numChocs; i++) {
                    float chocX = firstChocX + (i * chocSpacing);

                    // Stop drawing the chocolate once the hamster's mouth passes it
                    if (hamsterX < chocX - 50.0f) {
                        float chocBob = sinf(loadingTimer * 8.0f + i) * 12.0f;
                        float chocRot = sinf(loadingTimer * 4.0f + i) * 0.2f;

                        AEMtx33 cScale, cRot, cTrans, cRes;
                        AEMtx33Scale(&cScale, 70.0f, 70.0f);
                        AEMtx33Rot(&cRot, chocRot);
                        AEMtx33Trans(&cTrans, chocX, hamsterY + chocBob);

                        AEMtx33Concat(&cRes, &cRot, &cScale);
                        AEMtx33Concat(&cRes, &cTrans, &cRes);
                        AEGfxSetTransform(cRes.m);
                        AEGfxMeshDraw(pMeshSquare, AE_GFX_MDM_TRIANGLES);
                    }
                }
            }

            // Draw the animated hamster
            if (pTexLoadingHamster && pMeshLoadingHamster) {
                int frame = (int)(loadingTimer * 20.0f) % 6;
                int col = frame % 2;
                int row = frame / 2;

                AEGfxTextureSet(pTexLoadingHamster, col * 0.5f, row * 0.333f);

                AEMtx33 hScale, hTrans, hRes;
                AEMtx33Scale(&hScale, 200.0f, 200.0f);
                AEMtx33Trans(&hTrans, hamsterX, hamsterY);
                AEMtx33Concat(&hRes, &hTrans, &hScale);
                AEGfxSetTransform(hRes.m);
                AEGfxMeshDraw(pMeshLoadingHamster, AE_GFX_MDM_TRIANGLES);
            }
        }

        AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    }
}

void Modifiers_Free()
{
    if (whiteMesh) {
        AEGfxMeshFree(whiteMesh);
        whiteMesh = nullptr;
    }
    if (modFont >= 0) AEGfxDestroyFont(modFont);
    if (descFont >= 0) AEGfxDestroyFont(descFont);
    if (titleFont >= 0) AEGfxDestroyFont(titleFont);

    if (pTexLoadingHamster) AEGfxTextureUnload(pTexLoadingHamster);
    if (pTexChocTarget) AEGfxTextureUnload(pTexChocTarget);

    if (pMeshLoadingHamster) AEGfxMeshFree(pMeshLoadingHamster);
    if (pMeshSquare) AEGfxMeshFree(pMeshSquare);
    if (pMeshSolidBlack) AEGfxMeshFree(pMeshSolidBlack);
}