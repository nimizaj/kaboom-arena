#include "Levels.hpp"
#include "Main.hpp"
#include "Collision.hpp"
#include "Player.hpp"
#include "Hazards.hpp"
#include "Environment.hpp"
#include "ChunkMap.hpp"
#include "UI.hpp"
#include "PowerUps.hpp"
#include "HamsterBalls.hpp"
#include "Score.hpp"
#include "Camera.hpp"
#include "Utils.hpp"
#include "SFX.hpp"
#include <stdio.h>
#include <math.h>
#include <vector>

#ifndef PI
#define PI 3.1415926535f
#endif

extern Player hamster;
static float hitFlashTimer = 0.0f;
const float FLASH_DURATION = 0.5f;
static bool showDebugHitboxes = false;
static float currentTimeScale = 1.0f;
static int gBonusScore = 0;

namespace
{
    // ==========================================
    // --- TRANSITION EFFECT VARIABLES ---
    // ==========================================
    static AEGfxVertexList* pMeshIris = nullptr;
    static AEGfxVertexList* pMeshSolidBlack = nullptr;

    enum TransitionState { TRANS_NONE, TRANS_IN, TRANS_OUT };
    static TransitionState currentTransition = TRANS_NONE;
    static float transitionTimer = 0.0f;

    // ---> TWEAKED: Slowed down from 1.0f to 2.5f seconds
    static const float TRANSITION_DURATION = 2.5f;
    static float irisRadius = 0.0f;

    // Generates a massive black square with a perfect circle cut out of the middle
    static AEGfxVertexList* CreateIrisMesh(unsigned int color) {
        AEGfxMeshStart();
        int segments = 40; // High poly for a perfectly smooth circle
        float innerR = 0.5f;
        float outerR = 2000.0f; // Massive outer bleed to cover the whole screen when scaled

        for (int i = 0; i < segments; i++) {
            float theta1 = ((float)i / segments) * 2.0f * PI;
            float theta2 = ((float)(i + 1) / segments) * 2.0f * PI;

            float inX1 = cosf(theta1) * innerR;
            float inY1 = sinf(theta1) * innerR;
            float inX2 = cosf(theta2) * innerR;
            float inY2 = sinf(theta2) * innerR;

            float outX1 = cosf(theta1) * outerR;
            float outY1 = sinf(theta1) * outerR;
            float outX2 = cosf(theta2) * outerR;
            float outY2 = sinf(theta2) * outerR;

            AEGfxTriAdd(inX1, inY1, color, 0, 0, outX1, outY1, color, 0, 0, inX2, inY2, color, 0, 0);
            AEGfxTriAdd(inX2, inY2, color, 0, 0, outX1, outY1, color, 0, 0, outX2, outY2, color, 0, 0);
        }
        return AEGfxMeshEnd();
    }

    static float WorldToUiX(float worldX)
    {
        const float halfW = (float)AEGfxGetWindowWidth() * 0.5f;
        if (halfW <= 0.0f) {
            return 0.0f;
        }
        return (worldX - Camera_GetX()) / halfW;
    }

    static float WorldToUiY(float worldY)
    {
        const float halfH = (float)AEGfxGetWindowHeight() * 0.5f;
        if (halfH <= 0.0f) {
            return 0.0f;
        }
        return (worldY - Camera_GetY()) / halfH;
    }

    static void SpawnPickupCollectText(const PowerUpCollectEvent& event)
    {
        const float uiX = WorldToUiX(event.worldX);
        const float uiY = WorldToUiY(event.worldY) + 0.08f;

        if (event.type == PU_SNEAKER) {
            UI_SpawnFloatingText(uiX, uiY, "Triple Jump!", 0.0f, 1.0f, 0.2f);
        }
        else if (event.type == PU_HELMET) {
            UI_SpawnFloatingText(uiX, uiY, "Shielded!", 0.2f, 0.6f, 1.0f);
        }
        else if (event.type == PU_HOURGLASS) {
            UI_SpawnFloatingText(uiX, uiY, "Hazards Reset!", 1.0f, 0.9f, 0.0f);
        }
    }

    static void SpawnHamsterBallCollectText(const HamsterBallCollectEvent& event)
    {
        char buffer[32];
        sprintf_s(buffer, "+%d", event.points);

        const float uiX = WorldToUiX(event.worldX);
        const float uiY = WorldToUiY(event.worldY) + 0.10f;
        UI_SpawnFloatingText(uiX, uiY, buffer, 1.0f, 0.95f, 0.25f);
    }
}

void Level1_Load()
{
    Player_Load(&hamster);
    Environment_Load();
    ChunkMap_Load();
    Hazard_Load();
    UI_Load();
    PowerUp_Load();
    HamsterBall_Load();
    Debug_Load();

    // --- Load Transition Meshes ---
    pMeshIris = CreateIrisMesh(0xFF000000); // Solid black mask

    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFF000000, 0, 0, 0.5f, -0.5f, 0xFF000000, 0, 0, -0.5f, 0.5f, 0xFF000000, 0, 0);
    AEGfxTriAdd(0.5f, -0.5f, 0xFF000000, 0, 0, 0.5f, 0.5f, 0xFF000000, 0, 0, -0.5f, 0.5f, 0xFF000000, 0, 0);
    pMeshSolidBlack = AEGfxMeshEnd();
}

void Level1_Init()
{
    float spawnX = -200.0f;
    float spawnY = 0.0f;

    Environment_Init();
    ChunkMap_Init();
    if (ChunkMap_GetPlayerSpawnPosition(&spawnX, &spawnY)) {
        Player_Init(&hamster, spawnX, spawnY);
    }
    else {
        Player_Init(&hamster, -200.0f, 0.0f);
    }

    Hazard_Init();
    PowerUp_Init();
    HamsterBall_Init();
    Score_Init();

    gBonusScore = 0;
    hamster.score = 0.0f;
    hitFlashTimer = 0.0f;

    // --- Trigger Spawn Transition ---
    currentTransition = TRANS_IN;
    transitionTimer = 0.0f;
    irisRadius = 0.0f;
}

void Level1_Update()
{
    if (AEInputCheckTriggered(AEVK_TAB)) {
        showDebugHitboxes = !showDebugHitboxes;
        if (!showDebugHitboxes) hamster.isFlying = false;
    }

    currentTimeScale = 1.0f;
    if (showDebugHitboxes && AEInputCheckCurr(AEVK_LSHIFT)) {
        currentTimeScale = 0.1f;
    }

    extern float g_dt;
    float original_dt = g_dt;
    g_dt *= currentTimeScale;

    if (showDebugHitboxes) {
        if (AEInputCheckTriggered(AEVK_F)) hamster.isFlying = !hamster.isFlying;

        if (AEInputCheckTriggered(AEVK_1)) PowerUp_Spawn(hamster.position.x, hamster.position.y + 100.0f, PU_SNEAKER);
        if (AEInputCheckTriggered(AEVK_2)) PowerUp_Spawn(hamster.position.x, hamster.position.y + 100.0f, PU_HELMET);
        if (AEInputCheckTriggered(AEVK_3)) PowerUp_Spawn(hamster.position.x, hamster.position.y + 100.0f, PU_HOURGLASS);

        if (AEInputCheckTriggered(AEVK_BACK)) {
            Hazard_ClearAll();
        }
    }

    // CHECK FOR DEATH IMMEDIATELY
    bool isDead = (!hamster.isFlying && hamster.position.y < -600.0f) || (hamster.lives <= 0);

    // If dead, trigger the shrink animation instead of instantly ending the game!
    if (isDead && currentTransition != TRANS_OUT) {
        currentTransition = TRANS_OUT;
        transitionTimer = 0.0f;
    }

    // ==========================================
    // ---> THE FREEZE: ONLY UPDATE GAMEPLAY IF ALIVE <---
    // ==========================================
    if (currentTransition != TRANS_OUT) {
        Score_Update(g_dt);
        Player_Update(&hamster);
        Environment_Update();
        ChunkMap_Update(g_dt, hamster.position.x);
        Hazard_Update(g_dt);
        PowerUp_Update(g_dt);
        HamsterBall_Update(g_dt);

        if (hitFlashTimer > 0.0f) {
            hitFlashTimer -= g_dt;
            if (hitFlashTimer < 0.0f) hitFlashTimer = 0.0f;
        }

        AABB playerAABB = Player_GetAABB(&hamster);

        PowerUpCollectEvent collectEvent;
        if (PowerUp_HandlePlayerCollection(&hamster, &collectEvent)) {
            SFX_Play(SFX_POWERUP);
            SpawnPickupCollectText(collectEvent);
        }

        HamsterBallCollectEvent ballEvent;
        if (HamsterBall_HandlePlayerCollection(&hamster, &ballEvent)) {
            gBonusScore += ballEvent.points;
            SFX_Play(SFX_HAMSTER_BALL);
            SpawnHamsterBallCollectText(ballEvent);
        }

        hamster.score = (float)Score_GetCurrent() + (float)gBonusScore;

        if (!showDebugHitboxes && Hazard_CheckPlayerCollision(playerAABB)) {
            if (hamster.invincibilityTimer <= 0.0f) {
                SFX_Play(SFX_HIT, 1.0f);
                Player_TakeDamage(&hamster, 1, 0.0f);
            }
        }

        if (hamster.justTookDamage) {
            Camera_AddShake(0.4f);
            hitFlashTimer = FLASH_DURATION;
            hamster.justTookDamage = 0;
        }
    }

    // ==========================================
    // --- UPDATE TRANSITION ANIMATIONS ---
    // ==========================================
    if (currentTransition == TRANS_IN) {
        transitionTimer += original_dt;
        float progress = transitionTimer / TRANSITION_DURATION;
        if (progress > 1.0f) {
            progress = 1.0f;
            currentTransition = TRANS_NONE;
        }
        irisRadius = sinf(progress * PI * 0.5f) * 1500.0f;
    }
    else if (currentTransition == TRANS_OUT) {
        transitionTimer += original_dt;
        float progress = transitionTimer / TRANSITION_DURATION;
        if (progress > 1.0f) {
            progress = 1.0f;
            nextState = GS_GAMEOVER; // Transition finished, swap states!
        }
        irisRadius = (1.0f - sinf(progress * PI * 0.5f)) * 1500.0f;
    }

    g_dt = original_dt;
    goToSettings(currentState);
}

void Level1_Draw()
{
    Environment_Draw();
    AEGfxSetBackgroundColor(0.0f, 0.0f, 0.0f);

    ChunkMap_Draw();
    Hazard_Draw();
    PowerUp_Draw();
    HamsterBall_Draw();
    Player_Draw(&hamster);

    Hazard_DrawOverlay(hamster.position.x, hamster.position.y);

    if (showDebugHitboxes) {
        AABB playerAABB = Player_GetAABB(&hamster);
        Debug_DrawAABB(playerAABB, 0.0f, 1.0f, 0.0f);

        const Platform* platforms = ChunkMap_GetPlatforms();
        const int platformCount = ChunkMap_GetPlatformCount();

        for (int i = 0; i < platformCount; ++i) {
            if (!platforms || platforms[i].Current_State == 0) continue;

            AABB platformAABB;
            platformAABB.min.x = platforms[i].position.x - (platforms[i].scale.x / 2.0f);
            platformAABB.max.x = platforms[i].position.x + (platforms[i].scale.x / 2.0f);
            platformAABB.min.y = platforms[i].position.y - (platforms[i].scale.y / 2.0f);
            platformAABB.max.y = platforms[i].position.y + (platforms[i].scale.y / 2.0f);
            Debug_DrawAABB(platformAABB, 0.0f, 0.0f, 1.0f);
        }

        std::vector<AABB> hazardDebugAABBs;
        Hazard_GetDebugAABBs(hazardDebugAABBs);
        for (int i = 0; i < (int)hazardDebugAABBs.size(); ++i) {
            Debug_DrawAABB(hazardDebugAABBs[i], 1.0f, 0.0f, 0.0f);
        }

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

    // ==========================================
    // --- DRAW TRANSITION EFFECT LAST ---
    // ==========================================
    if (currentTransition != TRANS_NONE) {
        AEGfxSetRenderMode(AE_GFX_RM_COLOR);
        AEGfxSetBlendMode(AE_GFX_BM_BLEND);

        // ---> TWEAKED: Force the color to be 100% solid pure black
        AEGfxSetColorToMultiply(0.0f, 0.0f, 0.0f, 1.0f);
        AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);

        // If the radius is basically 0, draw a full screen solid black rectangle
        if (irisRadius <= 2.0f) {
            AEMtx33 scale, trans, res;
            AEMtx33Scale(&scale, 4000.0f, 4000.0f);
            AEMtx33Trans(&trans, Camera_GetX(), Camera_GetY());
            AEMtx33Concat(&res, &trans, &scale);
            AEGfxSetTransform(res.m);
            AEGfxMeshDraw(pMeshSolidBlack, AE_GFX_MDM_TRIANGLES);
        }
        else {
            // Draw the massive mask with the hole centered directly on the hamster!
            AEMtx33 scale, trans, res;
            AEMtx33Scale(&scale, irisRadius * 2.0f, irisRadius * 2.0f);
            AEMtx33Trans(&trans, hamster.position.x, hamster.position.y);
            AEMtx33Concat(&res, &trans, &scale);
            AEGfxSetTransform(res.m);
            AEGfxMeshDraw(pMeshIris, AE_GFX_MDM_TRIANGLES);
        }

        // Reset color state
        AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    }
}

void Level1_Unload()
{
    Environment_Unload();
    ChunkMap_Unload();
    Hazard_Unload();
    UI_Unload();
    PowerUp_Unload();
    HamsterBall_Unload();
    Debug_Unload();

    // Clean up memory
    if (pMeshIris) { AEGfxMeshFree(pMeshIris); pMeshIris = nullptr; }
    if (pMeshSolidBlack) { AEGfxMeshFree(pMeshSolidBlack); pMeshSolidBlack = nullptr; }
}

bool IsGameOver() { return false; }
bool IsLevelWon() { return false; }
void Level1_Free() {}