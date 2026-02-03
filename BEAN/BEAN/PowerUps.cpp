#include "PowerUps.hpp"
#include "Environment.hpp" // Required to access the 'Platforms' array
#include <stdlib.h> 

static std::vector<PowerUp> powerUpList;
static AEGfxVertexList* pMeshPowerUp = nullptr;

// --- SPAWN SETTINGS ---
static float spawnTimer = 0.0f;
const float SPAWN_DELAY = 15.0f; // Try to spawn every 15 seconds
const int MAX_POWERUPS = 2;      // Constraint: Max 2 items at a time

void PowerUp_Load()
{
    // Create Mesh
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 0.0f, 0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 0.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 1.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 0.0f, 0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 1.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 1.0f);
    pMeshPowerUp = AEGfxMeshEnd();
}

void PowerUp_Init()
{
    powerUpList.clear();
    spawnTimer = 5.0f; // First spawn attempt after 5 seconds
}

void PowerUp_Spawn(float x, float y, PowerUpType type)
{
    PowerUp p;
    p.type = type;
    p.x = x;
    p.y = y;
    p.size = 40.0f;
    p.active = true;
    powerUpList.push_back(p);
}

void PowerUp_Update(float dt)
{
    // --- 1. Timer Logic ---
    spawnTimer -= dt;

    if (spawnTimer <= 0.0f) {
        spawnTimer = SPAWN_DELAY; // Reset timer immediately to maintain pacing

        // --- 2. CONSTRAINT: Check Active Count ---
        int activeCount = 0;
        for (const auto& p : powerUpList) {
            if (p.active) activeCount++;
        }

        // If we already have 2 or more, SKIP this spawn.
        // We do nothing and wait for the next timer cycle (15s later).
        if (activeCount >= MAX_POWERUPS) {
            return;
        }

        // --- 3. CONSTRAINT: Floating Platforms Only ---
        // In Levels.cpp, Index 0 is the Floor. Indices 1 to 5 are floating.
        // We pick a random number between 1 and 5.
        int randIndex = (rand() % 5) + 1;

        // Safety Check: Ensure the platform actually exists/is active
        if (Platforms[randIndex].Current_State == 0) return;

        // Pick Type (50/50 Chance)
        PowerUpType newType = (rand() % 2 == 0) ? PU_SNEAKER : PU_HELMET;

        // Spawn 30 pixels above the platform center
        float spawnX = Platforms[randIndex].position.x;
        float spawnY = Platforms[randIndex].position.y + 30.0f;

        PowerUp_Spawn(spawnX, spawnY, newType);
    }
}

void PowerUp_Draw()
{
    if (!pMeshPowerUp) return;

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);

    for (int i = 0; i < (int)powerUpList.size(); ++i) {
        if (!powerUpList[i].active) continue;

        if (powerUpList[i].type == PU_SNEAKER)
            AEGfxSetColorToMultiply(0.0f, 0.5f, 1.0f, 1.0f); // Blue
        else
            AEGfxSetColorToMultiply(1.0f, 0.8f, 0.0f, 1.0f); // Gold

        AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);

        AEMtx33 scale, trans, result;
        AEMtx33Scale(&scale, powerUpList[i].size, powerUpList[i].size);
        AEMtx33Trans(&trans, powerUpList[i].x, powerUpList[i].y);
        AEMtx33Concat(&result, &trans, &scale);
        AEGfxSetTransform(result.m);
        AEGfxMeshDraw(pMeshPowerUp, AE_GFX_MDM_TRIANGLES);
    }
}

void PowerUp_Unload()
{
    if (pMeshPowerUp) { AEGfxMeshFree(pMeshPowerUp); pMeshPowerUp = nullptr; }
    powerUpList.clear();
}

std::vector<PowerUp>& GetPowerUps() { return powerUpList; }