#include "UI.hpp"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "Main.hpp"

static s8 fontId = -1;
static char strBuffer[256];
extern GameModifiers activeMods;

// --- Access Camera Coordinates from Main.cpp ---
extern float camX;
extern float camY;

// --- Heart Sprite Data ---
static AEGfxVertexList* pMeshHeart = nullptr;
static AEGfxTexture* pTexHearts = nullptr;

// --- Floating Text System Data ---
#define MAX_FLOATING_TEXTS 5
struct FloatingText {
    bool active;
    char text[64];
    float x, y;
    float lifeTime;
    float maxLifeTime;
    float r, g, b;
};

static FloatingText floatingTexts[MAX_FLOATING_TEXTS] = { 0 };

// ===========================================================================
// Core UI Functions
// ===========================================================================

void UI_Load()
{
    fontId = AEGfxCreateFont("Assets/buggy-font.ttf", 30);

    // --- CREATE HEART MESH ---
    // Maps exactly to the top half of your sprite sheet (V: 0.0 to 0.5)
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 0.5f,
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 0.5f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);

    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 0.5f,
        0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pMeshHeart = AEGfxMeshEnd();

    // LOAD THE TEXTURE
    pTexHearts = AEGfxTextureLoad("Assets/hearts.png");
}

void UI_SpawnFloatingText(float screenX, float screenY, const char* text, float r, float g, float b)
{
    for (int i = 0; i < MAX_FLOATING_TEXTS; ++i) {
        // Prevent duplicate texts stacking on each other
        if (floatingTexts[i].active && strcmp(floatingTexts[i].text, text) == 0) return;

        if (!floatingTexts[i].active) {
            floatingTexts[i].active = true;
            strcpy_s(floatingTexts[i].text, text);
            floatingTexts[i].x = screenX;
            floatingTexts[i].y = screenY;
            floatingTexts[i].lifeTime = 0.0f;
            floatingTexts[i].maxLifeTime = 2.0f; // Lasts 2 seconds total
            floatingTexts[i].r = r;
            floatingTexts[i].g = g;
            floatingTexts[i].b = b;
            break;
        }
    }
}

void UI_UpdateFloatingTexts(float dt)
{
    for (int i = 0; i < MAX_FLOATING_TEXTS; ++i) {
        if (floatingTexts[i].active) {
            floatingTexts[i].lifeTime += dt;

            // Drift upwards
            floatingTexts[i].y += 0.6f * dt;

            // Deactivate when lifetime is over
            if (floatingTexts[i].lifeTime >= floatingTexts[i].maxLifeTime) {
                floatingTexts[i].active = false;
                memset(floatingTexts[i].text, 0, 64); // Clear buffer
            }
        }
    }
}

void UI_Draw(Player* pPlayer, bool isDebugMode, bool isFlying, float timeScale, float meteorSpeed)
{
    if (fontId < 0 || !pPlayer) return;

    // ==========================================================
    // 1. WORLD SPACE EFFECTS (Auras, attached to player)
    // ==========================================================
    if (pPlayer->helmetLives > 0) {
        AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
        AEGfxSetBlendMode(AE_GFX_BM_BLEND);

        bool isMoving = (fabsf(pPlayer->velocity.x) > 0.1f && pPlayer->isGrounded);
        AEGfxVertexList* currentMesh = nullptr;
        AEGfxTexture* activeTex = nullptr;
        float uOffset = 0.0f, vOffset = 0.0f;

        if (isMoving) {
            currentMesh = pPlayer->pMeshWalk;
            if (pPlayer->speedMultiplier > 1.0f) activeTex = pPlayer->pTexHelmetRun;
            else activeTex = pPlayer->pTexHelmetWalk;

            int column = pPlayer->currentFrame % 2;
            int row = pPlayer->currentFrame / 2;
            uOffset = column * 0.5f;
            vOffset = row * 0.333f;
        }
        else {
            currentMesh = pPlayer->pMeshStand;
            activeTex = pPlayer->pTexStand;
            uOffset = 0.0f;
            vOffset = 0.0f;
        }

        AEGfxTextureSet(activeTex, uOffset, vOffset);

        // Tint transparent blue
        AEGfxSetColorToMultiply(0.2f, 0.5f, 1.0f, 0.5f);
        AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);

        AEMtx33 scale, trans, transform;
        float auraWidth = pPlayer->scale.x * 1.3f * (float)pPlayer->facingDirection;
        float auraHeight = pPlayer->scale.y * 1.3f;

        AEMtx33Scale(&scale, auraWidth, auraHeight);
        AEMtx33Trans(&trans, pPlayer->position.x, pPlayer->position.y);
        AEMtx33Concat(&transform, &trans, &scale);

        AEGfxSetTransform(transform.m);
        AEGfxMeshDraw(currentMesh, AE_GFX_MDM_TRIANGLES);

        AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f); // Reset
    }

    // ==========================================================
    // 2. SCREEN SPACE UI (Follows the Camera)
    // ==========================================================

    // --- Damage Flash Overlay ---
    if (pPlayer->justTookDamage > 0) {
        AEGfxSetRenderMode(AE_GFX_RM_COLOR);
        AEGfxSetBlendMode(AE_GFX_BM_BLEND);

        AEMtx33 scale, trans, transform;
        AEMtx33Scale(&scale, 2000.0f, 2000.0f); // Cover the whole screen
        AEMtx33Trans(&trans, camX, camY);       // Anchor to camera center
        AEMtx33Concat(&transform, &trans, &scale);
        AEGfxSetTransform(transform.m);

        AEGfxSetColorToAdd(1.0f, 0.0f, 0.0f, 0.4f);
        AEGfxMeshDraw(pPlayer->pMeshStand, AE_GFX_MDM_TRIANGLES);
        AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    }

    // --- Prepare for Texture/Text UI ---
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);

    // --- DRAW HEART SPRITES (Lives) ---
    if (pMeshHeart && pTexHearts) {
        int maxLives = activeMods.fragile ? 1 : 3;

        // 1. SIZE: Still nice and chunky!
        float heartSize = 100.0f;

        // 2. TIGHTER SPACING: Smaller than the size so they sit snug next to each other
        float heartSpacing = 80.0f;

        // 3. PERFECT ALIGNMENT: Matches the 0.90f height of the Score text exactly!
        float heartStartX = camX - 720.0f;
        float heartStartY = camY + 405.0f;

        for (int i = 0; i < maxLives; ++i) {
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

    // Unbind texture before drawing fonts
    AEGfxTextureSet(nullptr, 0, 0);

    // --- DRAW SCORE ---
    sprintf_s(strBuffer, "Score: %d", (int)pPlayer->score);

    // Pulled back to 0.45f so the numbers have plenty of room to grow
    AEGfxPrint(fontId, strBuffer, 0.50f, 0.90f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);

    // --- DRAW FLOATING TEXTS ---
    for (int i = 0; i < MAX_FLOATING_TEXTS; ++i) {
        if (floatingTexts[i].active) {
            float alpha = 1.0f;
            if (floatingTexts[i].lifeTime > 0.5f) {
                alpha = 1.0f - ((floatingTexts[i].lifeTime - 0.5f) / (floatingTexts[i].maxLifeTime - 0.5f));
            }
            if (alpha < 0.0f) alpha = 0.0f;

            float textLen = (float)strlen(floatingTexts[i].text);
            float centerX = floatingTexts[i].x - (textLen * 0.015f);

            AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, alpha);
            AEGfxPrint(fontId, floatingTexts[i].text, centerX, floatingTexts[i].y, 0.7f, 0.7f, 1.0f, 1.0f, 1.0f);
        }
    }

    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f); // Reset

    // --- DEBUG OVERLAY ---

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
}

void UI_Unload()
{
    if (fontId >= 0) {
        AEGfxDestroyFont(fontId);
        fontId = -1;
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