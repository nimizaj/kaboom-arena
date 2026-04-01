#include "PowerUps.hpp"
#include "Environment.hpp" 
#include <stdlib.h>
#include <math.h>          
#include "GameConfig.hpp"

extern GameModifiers activeMods;

static std::vector<PowerUp> powerUpList;
static AEGfxVertexList* pMeshPowerUp = nullptr;

// --- Texture Pointers ---
static AEGfxTexture* pTexshoe = nullptr;
static AEGfxTexture* pTexShield = nullptr;
static AEGfxTexture* pTexHourglass = nullptr;

// --- Spawn Settings ---
static float spawnTimer = 0.0f;
static float totalSessionTime = 0.0f;
const float SPAWN_DELAY = 10.0f; // Try to spawn every 10 seconds
const int MAX_POWERUPS = 2;      // Constraint: Max 2 items at a time

void PowerUp_Load()
{
    // Create Mesh
    AEGfxMeshStart();

    AEGfxTriAdd(-1.0f, -1.0f, 0xFFFFFFFF, 0.0f, 1.0f,
        1.0f, -1.0f, 0xFFFFFFFF, 1.0f, 1.0f,
        -1.0f, 1.0f, 0xFFFFFFFF, 0.0f, 0.0f);

    AEGfxTriAdd(1.0f, -1.0f, 0xFFFFFFFF, 1.0f, 1.0f,
        1.0f, 1.0f, 0xFFFFFFFF, 1.0f, 0.0f,
        -1.0f, 1.0f, 0xFFFFFFFF, 0.0f, 0.0f);

    pMeshPowerUp = AEGfxMeshEnd();

    // --- Load the Textures ---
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
    spawnTimer = 5.0f;       // First spawn attempt after 5 seconds
    totalSessionTime = 0.0f; // Resets game time
}

void PowerUp_Spawn(float x, float y, PowerUpType type)
{
    PowerUp p;
    p.type = type;
    p.x = x;
    p.y = y;
    p.size = 30.0f; // Set to a uniform, smaller size so it matches the hamster better
    p.active = true;
    powerUpList.push_back(p);
}

void PowerUp_Update(float dt)
{
    totalSessionTime += dt;
    // --- 1. Timer Logic ---
    spawnTimer -= dt;

    if (spawnTimer <= 0.0f) {

        // [MODIFIER: ITEM DROUGHT]
        // Base delay is 10s. If Drought is ON, wait 25 seconds instead!
        float currentDelay = activeMods.itemDrought ? 25.0f : SPAWN_DELAY;
        spawnTimer = currentDelay; // Reset timer

        // --- 2. Constraint: Check Active Count ---
        int activeCount = 0;
        for (const auto& p : powerUpList) {
            if (p.active) activeCount++;
        }

        // [MODIFIER: ITEM DROUGHT]
        // Normally max 2 items. If Drought is ON, max 1 item!
        int currentMax = activeMods.itemDrought ? 1 : MAX_POWERUPS;

        // If we already reached the max, SKIP this spawn.
        if (activeCount >= currentMax) {
            return;
        }

        // --- 3. Constraint: Floating Platforms Only ---
        int randIndex = (rand() % 5) + 1;

        // Safety Check: Ensure the platform actually exists/is active
        if (Platforms[randIndex].Current_State == 0) return;

        // --- Conditional Spawning Logic ---
        PowerUpType newType = PU_SNEAKER; // default fallback

        // If 10 seconds have passed, all 3 items can spawn, if under 10 seconds, only basic items spawn
        if (totalSessionTime >= 10.0f)
        {
            int choice = rand() % 3;
            switch (choice)
            {
            case 0: newType = PU_SNEAKER;  break;
            case 1: newType = PU_HELMET;   break;
            case 2: newType = PU_HOURGLASS; break;
            default: break; // keeps the safe default
            }
        }
        else
        {
            newType = (rand() % 2 == 0) ? PU_SNEAKER : PU_HELMET;
        }

        // Spawn 60 pixels above the platform center to ensure it hovers OVER the platform
        float spawnX = Platforms[randIndex].position.x;
        float spawnY = Platforms[randIndex].position.y + 60.0f;

        PowerUp_Spawn(spawnX, spawnY, newType);
    }
}

void PowerUp_Draw()
{
    if (!pMeshPowerUp) return;

    // --- Use Texture Mode ---
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    // Reset Color Multipliers so the original sprite colors show
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);

    for (int i = 0; i < (int)powerUpList.size(); ++i) {
        if (!powerUpList[i].active) continue;

        // --- Apply the correct texture based on the power-up type ---
        if (powerUpList[i].type == PU_SNEAKER) {
            AEGfxTextureSet(pTexshoe, 0, 0);
        }
        else if (powerUpList[i].type == PU_HELMET) {
            AEGfxTextureSet(pTexShield, 0, 0);
        }
        else if (powerUpList[i].type == PU_HOURGLASS) {
            if (pTexHourglass != nullptr) {
                AEGfxTextureSet(pTexHourglass, 0, 0);
            }
            else {
                // If the texture failed to load, draw a bright magenta box
                AEGfxSetRenderMode(AE_GFX_RM_COLOR);
                AEGfxSetColorToMultiply(1.0f, 0.0f, 1.0f, 1.0f);
            }
        }

        // Uses totalSessionTime to smoothly oscillate the Y position.
        // Multiply time by 4.0f to change hover speed. Multiply sinf by 8.0f for hover height.
        float hoverYOffset = sinf(totalSessionTime * 4.0f) * 8.0f;
        float finalDrawY = powerUpList[i].y + hoverYOffset;

        AEMtx33 scale, trans, result;
        AEMtx33Scale(&scale, powerUpList[i].size, powerUpList[i].size);
        AEMtx33Trans(&trans, powerUpList[i].x, finalDrawY); // Use our new finalDrawY
        AEMtx33Concat(&result, &trans, &scale);

        AEGfxSetTransform(result.m);
        AEGfxMeshDraw(pMeshPowerUp, AE_GFX_MDM_TRIANGLES);
    }
}

void PowerUp_Unload()
{
    if (pMeshPowerUp) { AEGfxMeshFree(pMeshPowerUp); pMeshPowerUp = nullptr; }
    // --- Free Textures from memory ---
    if (pTexshoe) { AEGfxTextureUnload(pTexshoe); pTexshoe = nullptr; }
    if (pTexShield) { AEGfxTextureUnload(pTexShield); pTexShield = nullptr; }
    if (pTexHourglass) { AEGfxTextureUnload(pTexHourglass); pTexHourglass = nullptr; }
    powerUpList.clear();
}

std::vector<PowerUp>& GetPowerUps() { return powerUpList; }