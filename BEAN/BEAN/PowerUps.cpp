#include "PowerUps.hpp"
#include "Environment.hpp" // Required to access the 'Platforms' array
#include <stdlib.h> 

static std::vector<PowerUp> powerUpList;
static AEGfxVertexList* pMeshPowerUp = nullptr;

// --- NEW: Texture Pointers ---
static AEGfxTexture* pTexshoe = nullptr;
static AEGfxTexture* pTexShield = nullptr;
static AEGfxTexture* pTexHourglass = nullptr;

// --- SPAWN SETTINGS ---
static float spawnTimer = 0.0f;
static float totalSessionTime = 0.0f;
const float SPAWN_DELAY = 10.0f; // Try to spawn every 10 seconds
const int MAX_POWERUPS = 2;      // Constraint: Max 2 items at a time


void PowerUp_Load()
{
    // Create Mesh
    AEGfxMeshStart();
    //AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 0.0f, 0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 0.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 1.0f);
    //AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 0.0f, 0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 1.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 1.0f);
    AEGfxTriAdd(-1.0f, -1.0f, 0xFFFFFFFF, 0.0f, 1.0f,
        1.0f, -1.0f, 0xFFFFFFFF, 1.0f, 1.0f,
        -1.0f, 1.0f, 0xFFFFFFFF, 0.0f, 0.0f);

    AEGfxTriAdd(1.0f, -1.0f, 0xFFFFFFFF, 1.0f, 1.0f,
        1.0f, 1.0f, 0xFFFFFFFF, 1.0f, 0.0f,
        -1.0f, 1.0f, 0xFFFFFFFF, 0.0f, 0.0f);

    pMeshPowerUp = AEGfxMeshEnd();

    // --- NEW: Load the Textures ---

    // Using jetpack.png for the speed boost.
    pTexshoe = AEGfxTextureLoad("Assets/speed.png");
    if (!pTexshoe) printf("ERROR: Failed to load jetpack.png\n");

    // Using shield.png for the shield.
    pTexShield = AEGfxTextureLoad("Assets/shieldicon.png");
    if (!pTexShield) printf("ERROR: Failed to load shield.png\n");

    // Using hourglass.png for the hourglass.
    pTexHourglass = AEGfxTextureLoad("Assets/PNG/Items/hourglass.png");
    if (!pTexHourglass) printf("ERROR: Failed to load hourglass.png\n");

}

void PowerUp_Init()
{
    powerUpList.clear();
    spawnTimer = 5.0f; // First spawn attempt after 5 seconds
    totalSessionTime = 0.0f; // Resets game time
}

void PowerUp_Spawn(float x, float y, PowerUpType type)
{
    PowerUp p;
    p.type = type;
    p.x = x;
    p.y = y;
    p.size = 50.0f;
    p.active = true;
    powerUpList.push_back(p);
}

void PowerUp_Update(float dt)
{
    totalSessionTime += dt;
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
        // We do nothing and wait for the next timer cycle (10s later).
        if (activeCount >= MAX_POWERUPS) {
            return;
        }

        // --- 3. CONSTRAINT: Floating Platforms Only ---
        // In Levels.cpp, Index 0 is the Floor. Indices 1 to 5 are floating.
        // We pick a random number between 1 and 5.
        int randIndex = (rand() % 5) + 1;

        // Safety Check: Ensure the platform actually exists/is active
        if (Platforms[randIndex].Current_State == 0) return;

        // --- NEW: Conditional Spawning Logic ---
        PowerUpType newType;

        // If 10 seconds have passed, all 3 items can spawn
        if (totalSessionTime >= 10.0f) {
            int choice = rand() % 3; // 0, 1, or 2
            if (choice == 0) newType = PU_SNEAKER;
            else if (choice == 1) newType = PU_HELMET;
            else if (choice == 2) newType = PU_HOURGLASS;
        }
        // If under 10 seconds, only basic items spawn
        else {
            newType = (rand() % 2 == 0) ? PU_SNEAKER : PU_HELMET;
        }
        // ---------------------------------------

        //Pick Type (50/50 Chance)
        //PowerUpType newType = (rand() % 2 == 0) ? PU_SNEAKER : PU_HELMET;

        // Spawn 30 pixels above the platform center
        float spawnX = Platforms[randIndex].position.x;
        float spawnY = Platforms[randIndex].position.y + 30.0f;

        PowerUp_Spawn(spawnX, spawnY, newType);
    }
}

void PowerUp_Draw()
{
    if (!pMeshPowerUp) return;

    // AEGfxSetRenderMode(AE_GFX_RM_COLOR);

    // --- UPDATED: Use Texture Mode ---
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    // Reset Color Multipliers so the original sprite colors show
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);

    for (int i = 0; i < (int)powerUpList.size(); ++i) {
        if (!powerUpList[i].active) continue;

        //if (powerUpList[i].type == PU_SNEAKER)
        //    AEGfxSetColorToMultiply(0.0f, 0.5f, 1.0f, 1.0f); // Blue
        //else
        //    AEGfxSetColorToMultiply(1.0f, 0.8f, 0.0f, 1.0f); // Gold

        // --- NEW: Apply the correct texture based on the power-up type ---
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
                // If the texture failed to load, turn off texture mode 
                // and draw a bright magenta box so you know it's broken!
                AEGfxSetRenderMode(AE_GFX_RM_COLOR);
                AEGfxSetColorToMultiply(1.0f, 0.0f, 1.0f, 1.0f);
            }
        }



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
    // --- NEW: Free Textures from memory ---
    if (pTexshoe) { AEGfxTextureUnload(pTexshoe); pTexshoe = nullptr; }
    if (pTexShield) { AEGfxTextureUnload(pTexShield); pTexShield = nullptr; }
    if (pTexHourglass) { AEGfxTextureUnload(pTexHourglass); pTexHourglass = nullptr; }
    powerUpList.clear();
}

std::vector<PowerUp>& GetPowerUps() { return powerUpList; }