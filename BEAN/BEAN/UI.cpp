//Afif, Yun Xi, Yuan Ning, Nichelle
#include "UI.hpp"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "GameConfig.hpp"
#include "Camera.hpp"
#include "ChunkMap.hpp"

// Internal State

static s8 fontId = -1;
static s8 warningFontId = -1;
static char strBuffer[256];

extern GameModifiers activeMods;

// Heart sprites
static AEGfxVertexList* pMeshHeart = nullptr;
static AEGfxTexture* pTexHearts = nullptr;

// Floating combat text pool
// We use a fixed-size array (Object Pool pattern) to avoid dynamic memory allocation 
// every time the player picks up an item.
#define MAX_FLOATING_TEXTS 8

struct FloatingText {
    bool active;
    char text[64];
    float x, y;
    float lifeTime;
    float maxLifeTime;
    float r, g, b;
};

static FloatingText floatingTexts[MAX_FLOATING_TEXTS] = { 0 };
static float gUiPulseTime = 0.0f;

// System Functions

void UI_Load()
{
    fontId = AEGfxCreateFont("Assets/buggy-font.ttf", 30);
    warningFontId = AEGfxCreateFont("Assets/buggy-font.ttf", 34);

    // Custom Heart Mesh UV Mapping
    // The sprite sheet has "Full Heart" on the top half, and "Empty Heart" on the bottom half.
    // We map the mesh's V coordinates from 0.0 to 0.5 so it only shows the top half by default.
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 0.5f,
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 0.5f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);

    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 0.5f,
        0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pMeshHeart = AEGfxMeshEnd();

    pTexHearts = AEGfxTextureLoad("Assets/hearts.png");
    gUiPulseTime = 0.0f;
}

void UI_SpawnFloatingText(float screenX, float screenY, const char* text, float r, float g, float b)
{
    int freeIndex = -1;
    int oldestIndex = 0;
    float oldestLife = -1.0f;

    // Scan the pool for an inactive slot.
    // While scanning, also keep track of the oldest active text.
    for (int i = 0; i < MAX_FLOATING_TEXTS; ++i) {
        if (!floatingTexts[i].active) {
            freeIndex = i;
            break;
        }

        if (floatingTexts[i].lifeTime > oldestLife) {
            oldestLife = floatingTexts[i].lifeTime;
            oldestIndex = i;
        }
    }

    // Fallback: If the pool is completely full, overwrite the oldest text 
    // instead of failing to show the new one.
    const int slot = (freeIndex >= 0) ? freeIndex : oldestIndex;

    floatingTexts[slot].active = true;
    strcpy_s(floatingTexts[slot].text, text);
    floatingTexts[slot].x = screenX;
    floatingTexts[slot].y = screenY;
    floatingTexts[slot].lifeTime = 0.0f;
    floatingTexts[slot].maxLifeTime = 2.0f;
    floatingTexts[slot].r = r;
    floatingTexts[slot].g = g;
    floatingTexts[slot].b = b;
}

void UI_UpdateFloatingTexts(float dt)
{
    gUiPulseTime += dt;

    for (int i = 0; i < MAX_FLOATING_TEXTS; ++i) {
        if (floatingTexts[i].active) {
            floatingTexts[i].lifeTime += dt;

            // Slowly drift upwards over time
            floatingTexts[i].y += 0.6f * dt;

            if (floatingTexts[i].lifeTime >= floatingTexts[i].maxLifeTime) {
                floatingTexts[i].active = false;
                memset(floatingTexts[i].text, 0, 64);
            }
        }
    }
}

// Rendering Logic

void UI_Draw(Player* pPlayer, bool isDebugMode, bool isFlying, float timeScale, float meteorSpeed)
{
    if (fontId < 0 || !pPlayer) return;

    const float camX = Camera_GetX();
    const float camY = Camera_GetY();

    // Damage Flash Overlay
    if (pPlayer->justTookDamage > 0) {
        AEGfxSetRenderMode(AE_GFX_RM_COLOR);
        AEGfxSetBlendMode(AE_GFX_BM_BLEND);

        AEMtx33 scale, trans, transform;
        // Hack: We scale the player's quad up massively to cover the whole screen,
        // then tint it red. This saves us from having to load a dedicated full-screen mesh.
        AEMtx33Scale(&scale, 2000.0f, 2000.0f);
        AEMtx33Trans(&trans, camX, camY);
        AEMtx33Concat(&transform, &trans, &scale);
        AEGfxSetTransform(transform.m);

        AEGfxSetColorToAdd(1.0f, 0.0f, 0.0f, 0.4f);
        AEGfxMeshDraw(pPlayer->pMeshStand, AE_GFX_MDM_TRIANGLES);
        AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    }

    // Setup for standard UI drawing
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);

    // Draw Hearts (Lives)
    if (pMeshHeart && pTexHearts) {
        int maxLives = activeMods.fragile ? 1 : 3;

        float heartSize = 100.0f;
        float heartSpacing = 80.0f;

        // Anchor to top left of the camera
        float heartStartX = camX - 720.0f;
        float heartStartY = camY + 405.0f;

        for (int i = 0; i < maxLives; ++i) {
            // UV Shifting Trick: If the player has lost this life, we shift the V coordinate 
            // down by 0.5 to read the "Empty Heart" half of the texture instead.
            float vOffset = (i < pPlayer->lives) ? 0.0f : 0.5f;
            AEGfxTextureSet(pTexHearts, 0.0f, vOffset);

            AEMtx33 scale, trans, transform;
            AEMtx33Scale(&scale, heartSize, heartSize);
            AEMtx33Trans(&trans, heartStartX + (i * heartSpacing), heartStartY);
            AEMtx33Concat(&transform, &trans, &scale);

            AEGfxSetTransform(transform.m);
            AEGfxMeshDraw(pMeshHeart, AE_GFX_MDM_TRIANGLES);
        }
    }

    AEGfxTextureSet(nullptr, 0, 0);

    // Draw Score
    sprintf_s(strBuffer, "Score: %d", (int)pPlayer->score);
    AEGfxPrint(fontId, strBuffer, 0.50f, 0.90f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);

    // Phase Shift Warnings
    if (ChunkMap_IsPhaseWarning()) {
        char phaseBuffer[64];
        float remaining = ChunkMap_GetPhaseWarningTimeRemaining();
        int secondsLeft = (int)ceilf(remaining);
        if (secondsLeft < 1) {
            secondsLeft = 1;
        }

        // Sine wave math makes the text pulse rapidly between full opacity (1.0) and faded (0.4)
        float pulse = 0.70f + 0.30f * (0.5f + 0.5f * sinf(gUiPulseTime * 10.0f));

        sprintf_s(phaseBuffer, "PHASE SHIFT IN %d", secondsLeft);
        AEGfxPrint(
            warningFontId >= 0 ? warningFontId : fontId,
            phaseBuffer,
            -0.16f, 0.90f,
            1.0f,
            1.0f, pulse, 0.2f, // Turns yellow-ish while pulsing
            1.0f
        );
    }
    else if (ChunkMap_IsPhaseTransition()) {
        float pulse = 0.70f + 0.30f * (0.5f + 0.5f * sinf(gUiPulseTime * 14.0f));

        AEGfxPrint(
            warningFontId >= 0 ? warningFontId : fontId,
            "SHIFTING...",
            -0.05f, 0.90f,
            1.0f,
            1.0f, pulse, 0.2f,
            1.0f
        );
    }

    // Draw Floating Texts
    for (int i = 0; i < MAX_FLOATING_TEXTS; ++i) {
        if (floatingTexts[i].active) {
            float alpha = 1.0f;

            // Start fading out smoothly during the final 0.5 seconds of its lifetime
            if (floatingTexts[i].lifeTime > 0.5f) {
                alpha = 1.0f - ((floatingTexts[i].lifeTime - 0.5f) / (floatingTexts[i].maxLifeTime - 0.5f));
            }
            if (alpha < 0.0f) alpha = 0.0f;

            // Attempt to roughly center the text based on its string length
            float textLen = (float)strlen(floatingTexts[i].text);
            float centerX = floatingTexts[i].x - (textLen * 0.015f);

            AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, alpha);
            AEGfxPrint(fontId, floatingTexts[i].text, centerX, floatingTexts[i].y, 0.7f, floatingTexts[i].r, floatingTexts[i].g, floatingTexts[i].b, alpha);
        }
    }

    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f); // Reset

    // Debug Overlay
    if (isDebugMode) {
        float debugY = -0.45f;
        AEGfxSetColorToMultiply(0.0f, 1.0f, 0.0f, 1.0f);

        sprintf_s(strBuffer, "POS: X:%.0f  Y:%.0f", pPlayer->position.x, pPlayer->position.y);
        AEGfxPrint(fontId, strBuffer, -0.95f, debugY, 0.8f, 1.0f, 1.0f, 1.0f, 1.0f);
        debugY -= 0.08f;

        sprintf_s(strBuffer, "METEOR SPEED: %.1f", meteorSpeed);
        AEGfxPrint(fontId, strBuffer, -0.95f, debugY, 0.8f, 1.0f, 1.0f, 1.0f, 1.0f);
        debugY -= 0.08f;

        sprintf_s(strBuffer, "FLY MODE (F): %s", isFlying ? "ON" : "OFF");
        AEGfxPrint(fontId, strBuffer, -0.95f, debugY, 0.8f, 1.0f, 1.0f, 1.0f, 1.0f);
        debugY -= 0.08f;

        sprintf_s(strBuffer, "SLOW-MO (SHIFT): %.1fx", timeScale);
        AEGfxPrint(fontId, strBuffer, -0.95f, debugY, 0.8f, 1.0f, 1.0f, 1.0f, 1.0f);
        debugY -= 0.08f;

        AEGfxPrint(fontId, "SPAWN: 1:Speed  2:Shield  3:Time", -0.95f, debugY, 0.8f, 1.0f, 1.0f, 1.0f, 1.0f);
        debugY -= 0.08f;

        AEGfxPrint(fontId, "NUKE: BACKSPACE", -0.95f, debugY, 0.8f, 1.0f, 1.0f, 1.0f, 1.0f);
    }

    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
}

void UI_Unload()
{
    if (fontId >= 0) {
        AEGfxDestroyFont(fontId);
        fontId = -1;
    }
    if (warningFontId >= 0) {
        AEGfxDestroyFont(warningFontId);
        warningFontId = -1;
    }
    if (pMeshHeart) {
        AEGfxMeshFree(pMeshHeart);
        pMeshHeart = nullptr;
    }
    if (pTexHearts) {
        AEGfxTextureUnload(pTexHearts);
        pTexHearts = nullptr;
    }
}