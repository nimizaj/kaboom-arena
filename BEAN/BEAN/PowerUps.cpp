// ============================================================
// path: BEAN/BEAN/PowerUps.cpp
// ============================================================
#include "PowerUps.hpp"
#include "ChunkMap.hpp"
#include "GameConfig.hpp"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <vector>

static std::vector<PowerUp> powerUpList;
static AEGfxVertexList* pMeshPowerUp = nullptr;

// --- Texture Pointers ---
static AEGfxTexture* pTexshoe = nullptr;
static AEGfxTexture* pTexShield = nullptr;
static AEGfxTexture* pTexHourglass = nullptr;

// --- Spawn Settings ---
static float spawnTimer = 0.0f;
static float totalSessionTime = 0.0f;
const float SPAWN_DELAY = 10.0f;
const int MAX_POWERUPS = 2;

void PowerUp_Load()
{
    AEGfxMeshStart();
    AEGfxTriAdd(-1.0f, -1.0f, 0xFFFFFFFF, 0.0f, 1.0f,
        1.0f, -1.0f, 0xFFFFFFFF, 1.0f, 1.0f,
        -1.0f, 1.0f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(1.0f, -1.0f, 0xFFFFFFFF, 1.0f, 1.0f,
        1.0f, 1.0f, 0xFFFFFFFF, 1.0f, 0.0f,
        -1.0f, 1.0f, 0xFFFFFFFF, 0.0f, 0.0f);
    pMeshPowerUp = AEGfxMeshEnd();

    pTexshoe = AEGfxTextureLoad("Assets/speed.png");
    if (!pTexshoe) printf("ERROR: Failed to load speed.png\n");

    pTexShield = AEGfxTextureLoad("Assets/shieldicon.png");
    if (!pTexShield) printf("ERROR: Failed to load shieldicon.png\n");

    pTexHourglass = AEGfxTextureLoad("Assets/PNG/Items/hourglass.png");
    if (!pTexHourglass) printf("ERROR: Failed to load hourglass.png\n");
}

void PowerUp_Init()
{
    powerUpList.clear();
    spawnTimer = 5.0f;
    totalSessionTime = 0.0f;
}

void PowerUp_Spawn(float x, float y, PowerUpType type)
{
    PowerUp p;
    p.type = type;
    p.x = x;
    p.y = y;
    p.size = 30.0f;
    p.active = true;
    powerUpList.push_back(p);
}

void PowerUp_Update(float dt)
{
    totalSessionTime += dt;

    if (activeMods.itemDrought) {
        return;
    }

    spawnTimer -= dt;
    if (spawnTimer <= 0.0f) {
        spawnTimer = SPAWN_DELAY;

        int activeCount = 0;
        for (const auto& p : powerUpList) {
            if (p.active) activeCount++;
        }

        if (activeCount >= MAX_POWERUPS) {
            return;
        }

        float spawnX = 0.0f;
        float spawnY = 0.0f;
        if (!ChunkMap_GetRandomSpawnPlatformPosition(&spawnX, &spawnY)) {
            return;
        }

        PowerUpType newType = PU_SNEAKER;

        if (totalSessionTime >= 10.0f) {
            int choice = rand() % 3;
            if (choice == 0)      newType = PU_SNEAKER;
            else if (choice == 1) newType = PU_HELMET;
            else                  newType = PU_HOURGLASS;
        }
        else {
            newType = (rand() % 2 == 0) ? PU_SNEAKER : PU_HELMET;
        }

        PowerUp_Spawn(spawnX, spawnY, newType);
    }
}

void PowerUp_Draw()
{
    if (!pMeshPowerUp) return;

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);

    for (int i = 0; i < (int)powerUpList.size(); ++i) {
        if (!powerUpList[i].active) continue;

        if (powerUpList[i].type == PU_SNEAKER) {
            AEGfxTextureSet(pTexshoe, 0, 0);
        }
        else if (powerUpList[i].type == PU_HELMET) {
            AEGfxTextureSet(pTexShield, 0, 0);
        }
        else if (powerUpList[i].type == PU_HOURGLASS) {
            if (pTexHourglass) {
                AEGfxTextureSet(pTexHourglass, 0, 0);
            }
            else {
                AEGfxSetRenderMode(AE_GFX_RM_COLOR);
                AEGfxSetColorToMultiply(1.0f, 0.0f, 1.0f, 1.0f);
            }
        }

        float hoverYOffset = sinf(totalSessionTime * 4.0f) * 8.0f;
        float finalDrawY = powerUpList[i].y + hoverYOffset;

        AEMtx33 scale, trans, final;
        AEMtx33Scale(&scale, powerUpList[i].size, powerUpList[i].size);
        AEMtx33Trans(&trans, powerUpList[i].x, finalDrawY);
        AEMtx33Concat(&final, &trans, &scale);
        AEGfxSetTransform(final.m);
        AEGfxMeshDraw(pMeshPowerUp, AE_GFX_MDM_TRIANGLES);
    }
}

std::vector<PowerUp>& GetPowerUps()
{
    return powerUpList;
}

void PowerUp_Unload()
{
    if (pMeshPowerUp) {
        AEGfxMeshFree(pMeshPowerUp);
        pMeshPowerUp = nullptr;
    }
    if (pTexshoe) {
        AEGfxTextureUnload(pTexshoe);
        pTexshoe = nullptr;
    }
    if (pTexShield) {
        AEGfxTextureUnload(pTexShield);
        pTexShield = nullptr;
    }
    if (pTexHourglass) {
        AEGfxTextureUnload(pTexHourglass);
        pTexHourglass = nullptr;
    }
}
