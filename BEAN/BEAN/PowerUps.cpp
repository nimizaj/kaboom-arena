//Afif, Yun Xi, Yuan Ning, Nichelle
#include "PowerUps.hpp"
#include "Hazards.hpp"
#include "ChunkMap.hpp"
#include "GameConfig.hpp"
#include "Player.hpp"
#include "Collision.hpp"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <algorithm>

extern Player hamster;

// Internal State
namespace
{
    static std::vector<PowerUp> powerUpList;
    static AEGfxVertexList* pMeshPowerUp = nullptr;

    // Texture Pointers
    static AEGfxTexture* pTexShoe = nullptr;
    static AEGfxTexture* pTexShield = nullptr;
    static AEGfxTexture* pTexHourglass = nullptr;

    // Spawn & Session State
    static float spawnTimer = 0.0f;
    static float totalSessionTime = 0.0f;
    static bool wasPhaseUnstableLastFrame = false;

    // Constants & Tuning
    const float SPAWN_DELAY = 10.0f;
    const float RESPAWN_AFTER_PHASE_SHIFT = 2.5f;
    const int MAX_POWERUPS = 2;
    const int MAX_SPAWN_ATTEMPTS = 12;

    const float MIN_PLAYER_DISTANCE_X = 180.0f;
    const float MIN_PLAYER_DISTANCE_Y = 110.0f;
    const float MIN_POWERUP_DISTANCE = 130.0f;
    const float HOVER_SPEED = 4.0f;
    const float HOVER_AMPLITUDE = 8.0f;

    // Helper Functions

    // We use distance squared to skip the expensive sqrt() call. 
    // Always compare the result against (targetDistance * targetDistance).
    static float DistanceSq(float ax, float ay, float bx, float by)
    {
        const float dx = ax - bx;
        const float dy = ay - by;
        return (dx * dx) + (dy * dy);
    }

    static int CountActivePowerUps()
    {
        int count = 0;
        for (size_t i = 0; i < powerUpList.size(); ++i) {
            if (powerUpList[i].active) {
                ++count;
            }
        }
        return count;
    }

    static void RemoveInactivePowerUps()
    {
        // Standard erase-remove idiom to clean up collected/expired powerups
        powerUpList.erase(
            std::remove_if(powerUpList.begin(), powerUpList.end(),
                [](const PowerUp& p) { return !p.active; }),
            powerUpList.end());
    }

    static void ClearAllPowerUps()
    {
        for (size_t i = 0; i < powerUpList.size(); ++i) {
            powerUpList[i].active = false;
        }
        RemoveInactivePowerUps();
    }

    // Ensures we don't spawn a powerup directly on top of the player or another powerup
    static bool IsSpawnCandidateSafe(float x, float y)
    {
        if (fabsf(x - hamster.position.x) < MIN_PLAYER_DISTANCE_X &&
            fabsf(y - hamster.position.y) < MIN_PLAYER_DISTANCE_Y) {
            return false;
        }

        for (size_t i = 0; i < powerUpList.size(); ++i) {
            if (!powerUpList[i].active) continue;

            if (DistanceSq(x, y, powerUpList[i].x, powerUpList[i].y) <
                (MIN_POWERUP_DISTANCE * MIN_POWERUP_DISTANCE)) {
                return false;
            }
        }

        return true;
    }

    static bool TryGetChunkAwareSpawnPosition(float* outX, float* outY)
    {
        if (!outX || !outY) return false;

        // Try a few times to find a valid anchor point from the chunk map.
        // If we fail after MAX_SPAWN_ATTEMPTS, we just wait until the next spawn tick to try again.
        for (int attempt = 0; attempt < MAX_SPAWN_ATTEMPTS; ++attempt) {
            float candidateX = 0.0f;
            float candidateY = 0.0f;

            if (!ChunkMap_GetRandomSpawnPlatformPosition(&candidateX, &candidateY)) {
                return false; // Map isn't ready or has no platforms
            }

            if (IsSpawnCandidateSafe(candidateX, candidateY)) {
                *outX = candidateX;
                *outY = candidateY;
                return true;
            }
        }

        return false;
    }

    // Progressive RNG: The item pool changes depending on how long the player has survived
    static PowerUpType ChoosePowerUpType()
    {
        // Early game: Only movement and defense
        if (totalSessionTime < 10.0f) {
            return (rand() % 2 == 0) ? PU_SNEAKER : PU_HELMET;
        }

        // Mid game: Introduce the hourglass (hazard reset) at a low drop rate
        if (totalSessionTime < 20.0f) {
            const int roll = rand() % 5;
            if (roll <= 1) return PU_SNEAKER;
            if (roll <= 3) return PU_HELMET;
            return PU_HOURGLASS;
        }

        // Late game: Standard weighted distribution
        const int roll = rand() % 6;
        if (roll <= 1) return PU_SNEAKER;
        if (roll <= 3) return PU_HELMET;
        return PU_HOURGLASS;
    }

    static float GetPowerUpHoverOffset(int index)
    {
        // By adding the index into the sine wave, multiple powerups will bob out of sync with each other
        return sinf((totalSessionTime * HOVER_SPEED) + (index * 0.7f)) * HOVER_AMPLITUDE;
    }

    static AABB GetPowerUpAABB(const PowerUp& powerUp, int index)
    {
        // We must include the visual hover offset in the hitbox calculation, 
        // otherwise the player could touch the sprite without triggering the collection.
        const float hoverYOffset = GetPowerUpHoverOffset(index);
        AABB aabb;
        aabb.min.x = powerUp.x - (powerUp.size * 0.5f);
        aabb.max.x = powerUp.x + (powerUp.size * 0.5f);
        aabb.min.y = (powerUp.y + hoverYOffset) - (powerUp.size * 0.5f);
        aabb.max.y = (powerUp.y + hoverYOffset) + (powerUp.size * 0.5f);
        return aabb;
    }

    static void ApplyCollectedPowerUp(Player* pPlayer, PowerUpType type)
    {
        if (!pPlayer) return;

        if (type == PU_SNEAKER) {
            // Unlocks triple jump
            if (pPlayer->maxAirJumps < 2) {
                pPlayer->maxAirJumps = 2;
                pPlayer->jumpsRemaining += 1;

                if (pPlayer->jumpsRemaining > pPlayer->maxAirJumps) {
                    pPlayer->jumpsRemaining = pPlayer->maxAirJumps;
                }
            }
        }
        else if (type == PU_HELMET) {
            // Grants a 1-hit shield
            pPlayer->helmetLives = 1;
        }
        else if (type == PU_HOURGLASS) {
            // Drops the meteor speed back down to baseline
            Hazard_ApplyHourglassReset();
        }
    }
}

// System Functions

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

    pTexShoe = AEGfxTextureLoad("Assets/speed.png");
    if (!pTexShoe) printf("ERROR: Failed to load speed.png\n");

    pTexShield = AEGfxTextureLoad("Assets/shieldicon.png");
    if (!pTexShield) printf("ERROR: Failed to load shieldicon.png\n");

    pTexHourglass = AEGfxTextureLoad("Assets/PNG/Items/hourglass.png");
    if (!pTexHourglass) printf("ERROR: Failed to load hourglass.png\n");
}

void PowerUp_Init()
{
    powerUpList.clear();
    spawnTimer = 5.0f; // Give the player a few seconds before the first item drops
    totalSessionTime = 0.0f;
    wasPhaseUnstableLastFrame = false;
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
        ClearAllPowerUps();
        return;
    }

    // If the map is shifting (warning or transition), wipe the powerups.
    // This prevents them from hanging in mid-air without a platform underneath.
    const bool phaseUnstable = ChunkMap_IsPhaseWarning() || ChunkMap_IsPhaseTransition();
    if (phaseUnstable) {
        if (!wasPhaseUnstableLastFrame) {
            ClearAllPowerUps();
            spawnTimer = RESPAWN_AFTER_PHASE_SHIFT; // Delay the next spawn until the dust settles
        }
        wasPhaseUnstableLastFrame = true;
        return;
    }

    if (wasPhaseUnstableLastFrame) {
        spawnTimer = RESPAWN_AFTER_PHASE_SHIFT;
        wasPhaseUnstableLastFrame = false;
    }

    // Tick down the spawn clock
    spawnTimer -= dt;
    if (spawnTimer > 0.0f) {
        RemoveInactivePowerUps();
        return;
    }

    // Reset timer and attempt to spawn
    spawnTimer = SPAWN_DELAY;

    if (CountActivePowerUps() >= MAX_POWERUPS) {
        RemoveInactivePowerUps();
        return;
    }

    float spawnX = 0.0f;
    float spawnY = 0.0f;

    // Only spawn if we can find a safe spot on an actual platform
    if (!TryGetChunkAwareSpawnPosition(&spawnX, &spawnY)) {
        RemoveInactivePowerUps();
        return;
    }

    PowerUp_Spawn(spawnX, spawnY, ChoosePowerUpType());
    RemoveInactivePowerUps();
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
            AEGfxTextureSet(pTexShoe, 0, 0);
        }
        else if (powerUpList[i].type == PU_HELMET) {
            AEGfxTextureSet(pTexShield, 0, 0);
        }
        else if (powerUpList[i].type == PU_HOURGLASS) {
            if (pTexHourglass) {
                AEGfxTextureSet(pTexHourglass, 0, 0);
            }
            else {
                // Fallback magenta square if the texture is missing
                AEGfxSetRenderMode(AE_GFX_RM_COLOR);
                AEGfxSetColorToMultiply(1.0f, 0.0f, 1.0f, 1.0f);
            }
        }

        const float hoverYOffset = GetPowerUpHoverOffset(i);
        const float finalDrawY = powerUpList[i].y + hoverYOffset;

        AEMtx33 scale, trans, final;
        AEMtx33Scale(&scale, powerUpList[i].size, powerUpList[i].size);
        AEMtx33Trans(&trans, powerUpList[i].x, finalDrawY);
        AEMtx33Concat(&final, &trans, &scale);
        AEGfxSetTransform(final.m);
        AEGfxMeshDraw(pMeshPowerUp, AE_GFX_MDM_TRIANGLES);
    }
}

// Gameplay Interaction

bool PowerUp_HandlePlayerCollection(Player* pPlayer, PowerUpCollectEvent* outEvent)
{
    // Initialize the event struct safely
    if (outEvent) {
        outEvent->collected = false;
        outEvent->type = PU_SNEAKER;
        outEvent->worldX = 0.0f;
        outEvent->worldY = 0.0f;
    }

    if (!pPlayer) return false;

    const AABB playerAABB = Player_GetAABB(pPlayer);

    for (int i = 0; i < (int)powerUpList.size(); ++i) {
        if (!powerUpList[i].active) continue;

        const AABB pickupAABB = GetPowerUpAABB(powerUpList[i], i);

        if (!CollisionIntersection_RectRect(playerAABB, pickupAABB)) {
            continue;
        }

        // Collision detected, apply the mechanical buff
        ApplyCollectedPowerUp(pPlayer, powerUpList[i].type);

        // Populate the event so the caller (Levels.cpp) can spawn UI text and play SFX
        if (outEvent) {
            outEvent->collected = true;
            outEvent->type = powerUpList[i].type;
            outEvent->worldX = powerUpList[i].x;
            outEvent->worldY = powerUpList[i].y + GetPowerUpHoverOffset(i);
        }

        powerUpList[i].active = false;
        RemoveInactivePowerUps();
        return true;
    }

    RemoveInactivePowerUps();
    return false;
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
    if (pTexShoe) {
        AEGfxTextureUnload(pTexShoe);
        pTexShoe = nullptr;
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