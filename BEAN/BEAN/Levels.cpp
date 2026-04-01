#include "Levels.hpp"
#include "Main.hpp"
#include "Collision.hpp"
#include "Player.hpp"
#include "Hazards.hpp"
#include "Environment.hpp"
#include "UI.hpp"
#include "PowerUps.hpp" 
#include <stdio.h>
#include <math.h>

extern Player hamster;
AEGfxVertexList* pMeshSquare = nullptr;
static float hitFlashTimer = 0.0f;
const float FLASH_DURATION = 0.5f;

// Toggle for drawing hitboxes (Press TAB in-game)
static bool showDebugHitboxes = false;
// NEW: Track the current time scale for slow-mo
static float currentTimeScale = 1.0f;

// ---------------------------------------------------------------------------
// Function: HandlePlayerDeath
// ---------------------------------------------------------------------------
void HandlePlayerDeath() {
    // --- Check Helmet Stack ---
    if (hamster.helmetLives > 0) {
        printf("Helmet Used! Remaining: %d\n", hamster.helmetLives - 1);
        hamster.helmetLives--; // Reduce stack by 1
        hamster.invincibilityTimer = 2.0f; // Give I-frames
        return; // ABORT DEATH
    }
    // -----------------------------------

    hamster.lives--;
    printf("Player Died! Lives left: %d\n", hamster.lives);
    hitFlashTimer = FLASH_DURATION;

    if (hamster.lives > 0) {
        // Respawn
        hamster.position.x = -200.0f;
        hamster.position.y = 0.0f;
        hamster.velocity.x = 0;
        hamster.velocity.y = 0;

        // Reset Powerups on Death (Reset to base values)
        hamster.speedMultiplier = 1.0f;
        hamster.helmetLives = 0;
        hamster.tripleJumpTimer = 0.0f; // <-- Reset Triple Jump

        hamster.invincibilityTimer = 2.0f;
    }
    else {
        nextState = GS_GAMEOVER;
    }
}

void Level1_Load()
{
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f, 0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f, 0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f, -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pMeshSquare = AEGfxMeshEnd();

    pTexPlatform = AEGfxTextureLoad("Assets/ground_green.png");

    Player_Load(&hamster);
    Environment_Load();
    Hazard_Load();
    UI_Load();
    PowerUp_Load();

    Debug_Load();
}

void Level1_Init()
{
    Player_Init(&hamster, -200.0f, 0.0f);
    Environment_Init();
    Hazard_Init();
    PowerUp_Init();

    hitFlashTimer = 0.0f;

    // Platform Setup
    Platforms[0].Current_State = 1;
    Platforms[0].position.x = 0.0f; Platforms[0].position.y = -450.0f;
    Platforms[0].scale.x = 1800.0f; Platforms[0].scale.y = 100.0f;
    Platforms[0].pTex = pTexPlatform;

    float platformPositions[14][2] = {
            {-550, -300}, // Platform 1 (Left-most)
            {-400, -150}, // Platform 2
            {-150, -150}, // Platform 3
            {-250, -0}, // Platform 4
            {  50, -0}, // Platform 5
            { 200, -300},  // Platform 6
            { 300, -150}, // Platform 7
            { 550, -0},  // Platform 8 (Right-most)
            { 620, -250},
            {-550, 0}, // Platform 1 (Left-most)
            {-250, 250}, // Platform 4
            { 200, 100},  // Platform 6
            { 300, 150}, // Platform 7
            { 550, 0},  // Platform 8 (Right-most)
    };

    for (int i = 0; i < 14; ++i) {
        int a = i + 1;
        Platforms[a].Current_State = 1;
        Platforms[a].position.x = platformPositions[i][0];
        Platforms[a].position.y = platformPositions[i][1];

        // Slightly thinner platforms to fit the tighter X-space
        Platforms[a].scale.x = 180.0f;
        Platforms[a].scale.y = 40.0f;
        Platforms[a].pTex = pTexPlatform;
    }
}

void Level1_Update()
{
    // Toggle Debug Hitboxes on/off with TAB
    if (AEInputCheckTriggered(AEVK_TAB)) {
        showDebugHitboxes = !showDebugHitboxes;
        if (!showDebugHitboxes) hamster.isFlying = false; // Turn off fly when exiting debug
    }

    // --- TIME DILATION (SLOW-MO) ---
    currentTimeScale = 1.0f;
    if (showDebugHitboxes && AEInputCheckCurr(AEVK_LSHIFT)) {
        currentTimeScale = 0.1f; // 10% speed
    }

    // TEMPORARILY scale global time for the update loop
    extern float g_dt;
    float original_dt = g_dt;
    g_dt *= currentTimeScale;

    // --- DEBUG CONTROLS ---
    if (showDebugHitboxes) {
        // Toggle Fly Mode
        if (AEInputCheckTriggered(AEVK_F)) hamster.isFlying = !hamster.isFlying;

        // Spawn Items
        if (AEInputCheckTriggered(AEVK_1)) PowerUp_Spawn(hamster.position.x, hamster.position.y + 100.0f, PU_SNEAKER);
        if (AEInputCheckTriggered(AEVK_2)) PowerUp_Spawn(hamster.position.x, hamster.position.y + 100.0f, PU_HELMET);
        if (AEInputCheckTriggered(AEVK_3)) PowerUp_Spawn(hamster.position.x, hamster.position.y + 100.0f, PU_HOURGLASS);

        // Nuke Meteors
        if (AEInputCheckTriggered(AEVK_BACK)) {
            std::vector<Meteor>& meteors = GetMeteors();
            for (auto& m : meteors) m.active = false;
        }
    }

    hamster.score += g_dt * 100.0f;

    Player_Update(&hamster);
    Environment_Update();
    Hazard_Update(g_dt);
    PowerUp_Update(g_dt);

    if (hitFlashTimer > 0.0f) {
        hitFlashTimer -= g_dt;
        if (hitFlashTimer < 0.0f) hitFlashTimer = 0.0f;
    }

    AABB playerAABB;
    playerAABB.min.x = hamster.position.x - (hamster.scale.x / 2.0f);
    playerAABB.max.x = hamster.position.x + (hamster.scale.x / 2.0f);
    playerAABB.min.y = hamster.position.y - (hamster.scale.y / 2.0f);
    playerAABB.max.y = hamster.position.y + (hamster.scale.y / 2.0f);

    // --- CHECK POWERUP COLLISION ---
    std::vector<PowerUp>& powerUps = GetPowerUps();
    for (int i = 0; i < (int)powerUps.size(); ++i) {
        if (!powerUps[i].active) continue;

        AABB puAABB;
        puAABB.min.x = powerUps[i].x - (powerUps[i].size / 2.0f);
        puAABB.max.x = powerUps[i].x + (powerUps[i].size / 2.0f);
        puAABB.min.y = powerUps[i].y - (powerUps[i].size / 2.0f);
        puAABB.max.y = powerUps[i].y + (powerUps[i].size / 2.0f);

        if (CollisionIntersection_RectRect(playerAABB, puAABB)) {

            // Position the text slightly above the player's screen center
            float textSpawnX = 0.0f;
            float textSpawnY = 0.2f;

            if (powerUps[i].type == PU_SNEAKER) {
                // VIBRANT GREEN
                UI_SpawnFloatingText(0.0f, 0.2f, "Triple Jump!", 0.0f, 1.0f, 0.2f);
                hamster.tripleJumpTimer = 8.0f; // Give 8 seconds of Triple Jump
            }
            else if (powerUps[i].type == PU_HELMET) {
                // ELECTRIC BLUE
                UI_SpawnFloatingText(0.0f, 0.2f, "Shielded!", 0.2f, 0.6f, 1.0f);

                hamster.helmetLives = 1;
            }
            else if (powerUps[i].type == PU_HOURGLASS) {
                // BRIGHT GOLD
                UI_SpawnFloatingText(0.0f, 0.2f, "Meteors Slowed!", 1.0f, 0.9f, 0.0f);
                const float SLOW_DURATION = 5.0f;
                const float SLOW_FACTOR = 0.5f; // 50% speed
            }

            powerUps[i].active = false;
        }
    }

    // Check Meteors
    std::vector<Meteor>& meteors = GetMeteors();
    for (int i = 0; i < (int)meteors.size(); ++i) {
        if (!meteors[i].active) continue;
        AABB meteorAABB;
        meteorAABB.min.x = meteors[i].x - (meteors[i].size / 2.0f);
        meteorAABB.max.x = meteors[i].x + (meteors[i].size / 2.0f);
        meteorAABB.min.y = meteors[i].y - (meteors[i].size / 2.0f);
        meteorAABB.max.y = meteors[i].y + (meteors[i].size / 2.0f);

        if (CollisionIntersection_RectRect(playerAABB, meteorAABB)) {
            // --- GOD MODE (Only take damage if debug hitboxes are OFF) ---
            if (hamster.invincibilityTimer <= 0.0f && !showDebugHitboxes) {
                HandlePlayerDeath();
            }
        }
    }

    // Platform Collisions
    // --- Skip gravity and platforms if flying ---
    if (!hamster.isFlying) {
        hamster.isGrounded = 0;
        for (int i = 0; i < GET_PLATFORM_INSTANCE_NUM; ++i) {
            if (Platforms[i].Current_State == 0) continue;
            AABB platformAABB;
            platformAABB.min.x = Platforms[i].position.x - (Platforms[i].scale.x / 2.0f);
            platformAABB.max.x = Platforms[i].position.x + (Platforms[i].scale.x / 2.0f);
            platformAABB.min.y = Platforms[i].position.y - (Platforms[i].scale.y / 2.0f);
            platformAABB.max.y = Platforms[i].position.y + (Platforms[i].scale.y / 2.0f);

            if (CollisionIntersection_RectRect(playerAABB, platformAABB)) {
                if (hamster.velocity.y <= 0 && hamster.position.y > Platforms[i].position.y) {
                    float platformTop = Platforms[i].position.y + (Platforms[i].scale.y / 2.0f);
                    float playerHalfHeight = hamster.scale.y / 2.0f;
                    hamster.position.y = platformTop + playerHalfHeight;
                    hamster.velocity.y = 0;
                    hamster.isGrounded = 1;

                    // Reset jump charges dynamically based on powerup!
                    hamster.jumpsRemaining = (hamster.tripleJumpTimer > 0.0f) ? 2 : 1;
                }
            }
        }

        if (hamster.position.y < -550.0f) {
            printf("Fell off the map! INSTANT GAME OVER!\n");
            nextState = GS_GAMEOVER;
        }
    }

    // RESTORE original time so the rest of the engine doesn't break!
    g_dt = original_dt;

    goToSettings(currentState);
}

void Level1_Draw()
{
    Environment_Draw();
    AEGfxSetBackgroundColor(0.0f, 0.0f, 0.0f);

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    AEGfxTextureSet(pTexPlatform, 0, 0);

    for (int i = 0; i < GET_PLATFORM_INSTANCE_NUM; ++i) {
        if (Platforms[i].Current_State == 0) continue;
        AEGfxTextureSet(Platforms[i].pTex, 0, 0);
        AEMtx33 scale, rot, trans, result;
        AEMtx33Scale(&scale, Platforms[i].scale.x, Platforms[i].scale.y);
        AEMtx33Rot(&rot, Platforms[i].rotation);
        AEMtx33Trans(&trans, Platforms[i].position.x, Platforms[i].position.y);
        AEMtx33Concat(&result, &rot, &scale);
        AEMtx33Concat(&result, &trans, &result);
        AEGfxSetTransform(result.m);
        AEGfxMeshDraw(pMeshSquare, AE_GFX_MDM_TRIANGLES);
    }

    Hazard_Draw();
    PowerUp_Draw();
    Player_Draw(&hamster);

    // Hazard Overlay
    Hazard_DrawOverlay(hamster.position.x, hamster.position.y);

    // Flash Effect
    if (hitFlashTimer > 0.0f) {
        float alpha = (hitFlashTimer / FLASH_DURATION) * 0.6f;
        AEGfxSetRenderMode(AE_GFX_RM_COLOR);
        AEGfxSetBlendMode(AE_GFX_BM_BLEND);
        AEGfxSetTransparency(alpha);
        AEGfxSetColorToMultiply(1.0f, 0.0f, 0.0f, 1.0f);
        AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
        AEMtx33 scale, trans, m;
        AEMtx33Scale(&scale, 1600.0f, 900.0f);
        AEMtx33Trans(&trans, hamster.position.x, hamster.position.y);
        AEMtx33Concat(&m, &trans, &scale);
        AEGfxSetTransform(m.m);
        AEGfxMeshDraw(pMeshSquare, AE_GFX_MDM_TRIANGLES);
        AEGfxSetTransparency(1.0f);
    }

    // --- DRAW DEBUG HITBOXES ---
    if (showDebugHitboxes) {
        // Player (Green)
        AABB playerAABB;
        playerAABB.min.x = hamster.position.x - (hamster.scale.x / 2.0f);
        playerAABB.max.x = hamster.position.x + (hamster.scale.x / 2.0f);
        playerAABB.min.y = hamster.position.y - (hamster.scale.y / 2.0f);
        playerAABB.max.y = hamster.position.y + (hamster.scale.y / 2.0f);
        Debug_DrawAABB(playerAABB, 0.0f, 1.0f, 0.0f);

        // Platforms (Blue)
        for (int i = 0; i < GET_PLATFORM_INSTANCE_NUM; ++i) {
            if (Platforms[i].Current_State == 0) continue;
            AABB platformAABB;
            platformAABB.min.x = Platforms[i].position.x - (Platforms[i].scale.x / 2.0f);
            platformAABB.max.x = Platforms[i].position.x + (Platforms[i].scale.x / 2.0f);
            platformAABB.min.y = Platforms[i].position.y - (Platforms[i].scale.y / 2.0f);
            platformAABB.max.y = Platforms[i].position.y + (Platforms[i].scale.y / 2.0f);
            Debug_DrawAABB(platformAABB, 0.0f, 0.0f, 1.0f);
        }

        // Meteors (Red)
        std::vector<Meteor>& meteors = GetMeteors();
        for (int i = 0; i < (int)meteors.size(); ++i) {
            if (!meteors[i].active) continue;
            AABB meteorAABB;
            meteorAABB.min.x = meteors[i].x - (meteors[i].size / 2.0f);
            meteorAABB.max.x = meteors[i].x + (meteors[i].size / 2.0f);
            meteorAABB.min.y = meteors[i].y - (meteors[i].size / 2.0f);
            meteorAABB.max.y = meteors[i].y + (meteors[i].size / 2.0f);
            Debug_DrawAABB(meteorAABB, 1.0f, 0.0f, 0.0f);
        }

        // PowerUps (Yellow)
        std::vector<PowerUp>& powerUps = GetPowerUps();
        for (int i = 0; i < (int)powerUps.size(); ++i) {
            if (!powerUps[i].active) continue;
            AABB puAABB;
            puAABB.min.x = powerUps[i].x - (powerUps[i].size / 2.0f);
            puAABB.max.x = powerUps[i].x + (powerUps[i].size / 2.0f);
            puAABB.min.y = powerUps[i].y - (powerUps[i].size / 2.0f);
            puAABB.max.y = powerUps[i].y + (powerUps[i].size / 2.0f);
            Debug_DrawAABB(puAABB, 1.0f, 1.0f, 0.0f);
        }
    }

    float currentMeteorSpeed = Hazard_GetMeteorSpeed();
    UI_Draw(&hamster, showDebugHitboxes, hamster.isFlying, currentTimeScale, currentMeteorSpeed);
}

void Level1_Unload()
{
    if (pMeshSquare) { AEGfxMeshFree(pMeshSquare); pMeshSquare = 0; }
    if (pTexPlatform) { AEGfxTextureUnload(pTexPlatform); pTexPlatform = 0; }
    Environment_Unload();
    Hazard_Unload();
    UI_Unload();
    PowerUp_Unload();

    Debug_Unload();
}

bool IsGameOver() { return false; }
bool IsLevelWon() { return false; }
void Level1_Free() {}