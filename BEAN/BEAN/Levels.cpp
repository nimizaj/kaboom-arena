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

extern Player hamster;
static float hitFlashTimer = 0.0f;
const float FLASH_DURATION = 0.5f;

static bool showDebugHitboxes = false;
static float currentTimeScale = 1.0f;
static int gBonusScore = 0;

namespace
{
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

    Score_Update(g_dt);

    Player_Update(&hamster);
    Environment_Update();
    ChunkMap_Update(g_dt, hamster.position.x);
    Hazard_Update(g_dt);
    PowerUp_Update(g_dt);
    HamsterBall_Update(g_dt);

    if (hitFlashTimer > 0.0f) {
        hitFlashTimer -= g_dt;
        if (hitFlashTimer < 0.0f) {
            hitFlashTimer = 0.0f;
        }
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
        SFX_Play(SFX_HIT);
        Player_TakeDamage(&hamster, 1, 0.0f);
    }

    if (!hamster.isFlying && hamster.position.y < -600.0f) {
        printf("Fell off the map! INSTANT GAME OVER!\n");
        nextState = GS_GAMEOVER;
    }

    if (hamster.justTookDamage) {
        Camera_AddShake(0.4f);
        hitFlashTimer = FLASH_DURATION;
        hamster.justTookDamage = 0;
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
}

bool IsGameOver() { return false; }
bool IsLevelWon() { return false; }
void Level1_Free() {}
