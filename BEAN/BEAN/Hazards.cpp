#include "Hazards.hpp"
#include "GameConfig.hpp"
#include "ChunkMap.hpp"
#include "Player.hpp"
#include <algorithm>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

extern Player hamster;

#ifndef PI
#define PI 3.1415926535f
#endif

namespace
{
    struct FlameParticle
    {
        float x, y;
        float vx, vy;
        float life;
        float maxLife;
        float size;
        float rotation;
        float r, g, b;
        float stretchX;
        float stretchY;
        bool active;
    };

    struct SideWarning
    {
        float x;
        float y;
        float timer;
        bool fromLeft;
        bool active;
    };

    struct SideProjectile
    {
        float x;
        float y;
        float velocityX;
        float size;
        float trailTimer;
        bool fromLeft;
        bool active;
    };

    struct HazardColumnLock
    {
        float x;
        float timer;
    };

    static std::vector<FlameParticle> particleList;
    static std::vector<Meteor> meteorList;
    static std::vector<Telegraph> telegraphList;
    static std::vector<SideWarning> sideWarningList;
    static std::vector<SideProjectile> sideProjectileList;
    static std::vector<HazardColumnLock> columnLocks;

    static AEGfxVertexList* pMeshHazard = nullptr;
    static AEGfxTexture* pTexMeteor = nullptr;
    static AEGfxTexture* pTexToiletPaper = nullptr;
    static AEGfxTexture* pTexIron = nullptr;
    static AEGfxTexture* pTexTrail = nullptr;
    static AEGfxTexture* pTexWarning = nullptr;
    static AEGfxTexture* pTexMissileLeft = nullptr;
    static AEGfxTexture* pTexMissileRight = nullptr;

    static float survivalTime = 0.0f;
    static float meteorSpawnTimer = 0.0f;
    static float sideSpawnTimer = 0.0f;

    static bool isDarknessActive = false;
    static float darknessTimer = 0.0f;
    static float timeUntilDarkness = 0.0f;

    static const float TELEGRAPH_DURATION = 0.55f;
    static const float SIDE_WARNING_DURATION = 0.65f;

    static const float DARKNESS_DURATION = 5.0f;
    static const float BASE_DARKNESS_COOLDOWN = 15.0f;

    static const float START_SPAWN_RATE = 1.5f;
    static const float MIN_SPAWN_RATE = 0.4f;
    static const float START_SPEED = -200.0f;
    static const float MAX_SPEED = -800.0f;

    static const float BASE_SPAWN_DECAY = 0.02f;
    static const float BASE_SPEED_DECAY = 10.909091f;

    static const float ARMAGEDDON_SPAWN_DECAY = 0.03f;
    static const float ARMAGEDDON_SPEED_DECAY = 14.0f;

    static const float START_SIDE_SPAWN_RATE = 4.0f;
    static const float MIN_SIDE_SPAWN_RATE = 1.8f;
    static const float SIDE_SPAWN_DECAY = 0.05f;
    static const float SIDE_PROJECTILE_SPEED = 650.0f;
    static const float SIDE_PROJECTILE_SIZE = 92.0f;

    static const float METEOR_COLUMN_SPACING = 180.0f;
    static const float PLAYER_X_EXCLUSION = 160.0f;
    static const float SIDE_Y_EXCLUSION = 120.0f;
    static const float SIDE_WARNING_EDGE_OFFSET = 760.0f;
    static const float SIDE_PROJECTILE_EDGE_OFFSET = 900.0f;
    static const float SIDE_WARNING_MIN_Y = -180.0f;
    static const float SIDE_WARNING_MAX_Y = 260.0f;
    static const float COLUMN_LOCK_DURATION = 1.2f;
    static const int MAX_SPAWN_ATTEMPTS = 12;
    static const float MISSILE_TAIL_OFFSET_X = 42.0f;

    static float GetSpawnDecayPerSecond()
    {
        return activeMods.armageddon ? ARMAGEDDON_SPAWN_DECAY : BASE_SPAWN_DECAY;
    }

    static float GetSpeedDecayPerSecond()
    {
        return activeMods.armageddon ? ARMAGEDDON_SPEED_DECAY : BASE_SPEED_DECAY;
    }

    static float GetCurrentSpawnRate()
    {
        float currentSpawnRate = START_SPAWN_RATE - (survivalTime * GetSpawnDecayPerSecond());
        if (currentSpawnRate < MIN_SPAWN_RATE) {
            currentSpawnRate = MIN_SPAWN_RATE;
        }
        return currentSpawnRate;
    }

    static float GetCurrentSideSpawnRate()
    {
        float currentSideSpawnRate = START_SIDE_SPAWN_RATE - (survivalTime * SIDE_SPAWN_DECAY);
        if (currentSideSpawnRate < MIN_SIDE_SPAWN_RATE) {
            currentSideSpawnRate = MIN_SIDE_SPAWN_RATE;
        }
        return currentSideSpawnRate;
    }

    static float GetCurrentMeteorSpeedInternal()
    {
        float currentSpeed = START_SPEED - (survivalTime * GetSpeedDecayPerSecond());
        if (currentSpeed < MAX_SPEED) {
            currentSpeed = MAX_SPEED;
        }
        return currentSpeed;
    }

    static void CleanupInactiveHazards()
    {
        meteorList.erase(std::remove_if(meteorList.begin(), meteorList.end(),
            [](const Meteor& m) { return !m.active; }), meteorList.end());

        telegraphList.erase(std::remove_if(telegraphList.begin(), telegraphList.end(),
            [](const Telegraph& t) { return !t.active; }), telegraphList.end());

        particleList.erase(std::remove_if(particleList.begin(), particleList.end(),
            [](const FlameParticle& p) { return !p.active; }), particleList.end());

        sideWarningList.erase(std::remove_if(sideWarningList.begin(), sideWarningList.end(),
            [](const SideWarning& w) { return !w.active; }), sideWarningList.end());

        sideProjectileList.erase(std::remove_if(sideProjectileList.begin(), sideProjectileList.end(),
            [](const SideProjectile& p) { return !p.active; }), sideProjectileList.end());

        columnLocks.erase(std::remove_if(columnLocks.begin(), columnLocks.end(),
            [](const HazardColumnLock& c) { return c.timer <= 0.0f; }), columnLocks.end());
    }

    static void AddColumnLock(float x)
    {
        HazardColumnLock lock;
        lock.x = x;
        lock.timer = COLUMN_LOCK_DURATION;
        columnLocks.push_back(lock);
    }

    static bool IsColumnLocked(float x)
    {
        for (size_t i = 0; i < columnLocks.size(); ++i) {
            if (fabsf(columnLocks[i].x - x) < METEOR_COLUMN_SPACING * 0.5f) {
                return true;
            }
        }
        return false;
    }

    static bool IsMeteorSpawnFair(float candidateX)
    {
        if (fabsf(candidateX - hamster.position.x) < PLAYER_X_EXCLUSION) {
            return false;
        }

        if (IsColumnLocked(candidateX)) {
            return false;
        }

        for (size_t i = 0; i < telegraphList.size(); ++i) {
            if (telegraphList[i].active && fabsf(telegraphList[i].x - candidateX) < METEOR_COLUMN_SPACING) {
                return false;
            }
        }

        for (size_t i = 0; i < meteorList.size(); ++i) {
            if (meteorList[i].active && fabsf(meteorList[i].x - candidateX) < METEOR_COLUMN_SPACING) {
                return false;
            }
        }

        return true;
    }

    static bool PickFairMeteorSpawnX(float* outX)
    {
        if (!outX) {
            return false;
        }

        for (int attempt = 0; attempt < MAX_SPAWN_ATTEMPTS; ++attempt) {
            float candidateX = 0.0f;
            if (!ChunkMap_GetRandomHazardSpawnX(&candidateX)) {
                return false;
            }

            if (IsMeteorSpawnFair(candidateX)) {
                *outX = candidateX;
                return true;
            }
        }

        return false;
    }

    static bool IsSideYFair(float y)
    {
        if (fabsf(y - hamster.position.y) < SIDE_Y_EXCLUSION) {
            return false;
        }

        for (size_t i = 0; i < sideWarningList.size(); ++i) {
            if (sideWarningList[i].active && fabsf(sideWarningList[i].y - y) < 80.0f) {
                return false;
            }
        }

        for (size_t i = 0; i < sideProjectileList.size(); ++i) {
            if (sideProjectileList[i].active && fabsf(sideProjectileList[i].y - y) < 80.0f) {
                return false;
            }
        }

        return true;
    }

    static bool PickFairSideWarning(bool fromLeft, float* outX, float* outY)
    {
        if (!outX || !outY) {
            return false;
        }

        for (int attempt = 0; attempt < MAX_SPAWN_ATTEMPTS; ++attempt) {
            float candidateY = SIDE_WARNING_MIN_Y + ((float)rand() / (float)RAND_MAX) * (SIDE_WARNING_MAX_Y - SIDE_WARNING_MIN_Y);
            if (!IsSideYFair(candidateY)) {
                continue;
            }

            *outY = candidateY;
            *outX = fromLeft ? (hamster.position.x - SIDE_WARNING_EDGE_OFFSET) : (hamster.position.x + SIDE_WARNING_EDGE_OFFSET);
            return true;
        }

        return false;
    }

    static void SpawnSideWarningPair()
    {
        if (survivalTime < 8.0f) {
            return;
        }

        float leftX = 0.0f;
        float leftY = 0.0f;
        float rightX = 0.0f;
        float rightY = 0.0f;

        const bool hasLeft = PickFairSideWarning(true, &leftX, &leftY);
        const bool hasRight = PickFairSideWarning(false, &rightX, &rightY);

        if (hasLeft) {
            SideWarning warning;
            warning.x = leftX;
            warning.y = leftY;
            warning.timer = SIDE_WARNING_DURATION;
            warning.fromLeft = true;
            warning.active = true;
            sideWarningList.push_back(warning);
        }

        if (hasRight) {
            SideWarning warning;
            warning.x = rightX;
            warning.y = rightY;
            warning.timer = SIDE_WARNING_DURATION;
            warning.fromLeft = false;
            warning.active = true;
            sideWarningList.push_back(warning);
        }
    }

    static void SpawnFlameParticle(
        float x, float y,
        float vx, float vy,
        float size,
        float maxLife,
        float r, float g, float b,
        float stretchX,
        float stretchY,
        float rotation)
    {
        FlameParticle p;
        p.x = x;
        p.y = y;
        p.vx = vx;
        p.vy = vy;
        p.life = maxLife;
        p.maxLife = maxLife;
        p.size = size;
        p.rotation = rotation;
        p.r = r;
        p.g = g;
        p.b = b;
        p.stretchX = stretchX;
        p.stretchY = stretchY;
        p.active = true;
        particleList.push_back(p);
    }

    static void SpawnMissileTailFlame(float x, float y, bool fromLeft)
    {
        const float dir = fromLeft ? -1.0f : 1.0f;
        const float tailX = x + (dir * -MISSILE_TAIL_OFFSET_X);

        SpawnFlameParticle(
            tailX + ((rand() % 8) - 4.0f),
            y + ((rand() % 8) - 4.0f),
            dir * -180.0f + ((rand() % 40) - 20.0f),
            ((rand() % 20) - 10.0f),
            18.0f + (float)(rand() % 8),
            0.10f + ((float)(rand() % 8) * 0.01f),
            1.0f, 0.95f, 0.75f,
            1.2f, 0.9f,
            fromLeft ? 3.1415926f : 0.0f);

        SpawnFlameParticle(
            tailX + ((rand() % 12) - 6.0f),
            y + ((rand() % 12) - 6.0f),
            dir * -260.0f + ((rand() % 80) - 40.0f),
            ((rand() % 40) - 20.0f),
            26.0f + (float)(rand() % 12),
            0.16f + ((float)(rand() % 10) * 0.01f),
            1.0f, 0.55f, 0.12f,
            1.8f, 1.0f,
            fromLeft ? 3.1415926f : 0.0f);

        if ((rand() % 100) < 65) {
            SpawnFlameParticle(
                tailX + ((rand() % 14) - 7.0f),
                y + ((rand() % 14) - 7.0f),
                dir * -320.0f + ((rand() % 120) - 60.0f),
                ((rand() % 60) - 30.0f),
                22.0f + (float)(rand() % 10),
                0.14f + ((float)(rand() % 12) * 0.01f),
                1.0f, 0.25f, 0.08f,
                2.1f, 1.1f,
                fromLeft ? 3.1415926f : 0.0f);
        }
    }

    static AABB MakeMeteorAABB(const Meteor& meteor)
    {
        AABB aabb;
        // Hitbox remains identical for fairness, regardless of sprite
        aabb.min.x = meteor.x - (meteor.size * 0.5f);
        aabb.max.x = meteor.x + (meteor.size * 0.5f);
        aabb.min.y = meteor.y - (meteor.size * 0.5f);
        aabb.max.y = meteor.y + (meteor.size * 0.5f);
        return aabb;
    }

    static AABB MakeSideProjectileAABB(const SideProjectile& projectile)
    {
        AABB aabb;
        aabb.min.x = projectile.x - (projectile.size * 0.5f);
        aabb.max.x = projectile.x + (projectile.size * 0.5f);
        aabb.min.y = projectile.y - (projectile.size * 0.25f);
        aabb.max.y = projectile.y + (projectile.size * 0.25f);
        return aabb;
    }
}

void Hazard_Load()
{
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f,
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pMeshHazard = AEGfxMeshEnd();

    pTexMeteor = AEGfxTextureLoad("Assets/meteor.png");
    pTexToiletPaper = AEGfxTextureLoad("Assets/toiletpaper.png");
    pTexIron = AEGfxTextureLoad("Assets/iron.png");

    pTexTrail = AEGfxTextureLoad("Assets/PNG/Particles/flame.png");
    pTexWarning = AEGfxTextureLoad("Assets/warning.png");
    pTexMissileLeft = AEGfxTextureLoad("Assets/missile_left.png");
    pTexMissileRight = AEGfxTextureLoad("Assets/missile_right.png");

    if (!pTexMeteor || !pTexTrail || !pTexWarning || !pTexMissileLeft || !pTexMissileRight || !pTexToiletPaper || !pTexIron) {
        printf("ERROR: Failed to load Hazard textures\n");
    }
}

void Hazard_Init()
{
    meteorList.clear();
    telegraphList.clear();
    particleList.clear();
    sideWarningList.clear();
    sideProjectileList.clear();
    columnLocks.clear();

    survivalTime = 0.0f;
    meteorSpawnTimer = START_SPAWN_RATE;
    sideSpawnTimer = START_SIDE_SPAWN_RATE;

    isDarknessActive = false;
    darknessTimer = 0.0f;
    timeUntilDarkness = BASE_DARKNESS_COOLDOWN;
}

void Hazard_ResetDifficulty()
{
    survivalTime = 0.0f;
    meteorSpawnTimer = START_SPAWN_RATE;
    sideSpawnTimer = START_SIDE_SPAWN_RATE;
}

void Hazard_ApplyHourglassReset()
{
    Hazard_ResetDifficulty();
    Hazard_ClearAll();
}

void Hazard_Update(float dt)
{
    survivalTime += dt;

    for (size_t i = 0; i < columnLocks.size(); ++i) {
        columnLocks[i].timer -= dt;
    }

    if (isDarknessActive) {
        darknessTimer -= dt;
        if (darknessTimer <= 0.0f) {
            isDarknessActive = false;

            float nextCooldown = BASE_DARKNESS_COOLDOWN - (survivalTime * 0.1f);
            if (nextCooldown < 5.0f) {
                nextCooldown = 5.0f;
            }
            timeUntilDarkness = nextCooldown;
        }
    }
    else {
        timeUntilDarkness -= dt;
        if (timeUntilDarkness <= 0.0f) {
            isDarknessActive = true;
            darknessTimer = DARKNESS_DURATION;
        }
    }

    meteorSpawnTimer -= dt;
    if (meteorSpawnTimer <= 0.0f) {
        float telegraphX = 0.0f;
        if (PickFairMeteorSpawnX(&telegraphX)) {
            Telegraph t;
            t.x = telegraphX;
            t.timer = TELEGRAPH_DURATION;
            t.active = true;
            telegraphList.push_back(t);
            AddColumnLock(telegraphX);
        }

        meteorSpawnTimer = GetCurrentSpawnRate();
    }

    sideSpawnTimer -= dt;
    if (!activeMods.itemDrought && sideSpawnTimer <= 0.0f) {
        SpawnSideWarningPair();
        sideSpawnTimer = GetCurrentSideSpawnRate();
    }

    for (size_t i = 0; i < telegraphList.size(); ++i) {
        if (!telegraphList[i].active) continue;

        telegraphList[i].timer -= dt;
        if (telegraphList[i].timer <= 0.0f) {
            Meteor m;
            m.x = telegraphList[i].x;
            m.y = hamster.position.y + 700.0f;
            m.velocityY = GetCurrentMeteorSpeedInternal();
            m.size = 80.0f;
            m.speed = fabsf(m.velocityY);
            m.flickerTimer = 0.0f;
            m.active = true;

            // Assign Random Hazard Type
            m.type = rand() % 3;

            meteorList.push_back(m);
            telegraphList[i].active = false;
        }
    }

    for (size_t i = 0; i < sideWarningList.size(); ++i) {
        if (!sideWarningList[i].active) continue;

        sideWarningList[i].timer -= dt;
        if (sideWarningList[i].timer <= 0.0f) {
            SideProjectile projectile;
            projectile.fromLeft = sideWarningList[i].fromLeft;
            projectile.x = projectile.fromLeft ? (hamster.position.x - SIDE_PROJECTILE_EDGE_OFFSET) : (hamster.position.x + SIDE_PROJECTILE_EDGE_OFFSET);
            projectile.y = sideWarningList[i].y;
            projectile.velocityX = projectile.fromLeft ? SIDE_PROJECTILE_SPEED : -SIDE_PROJECTILE_SPEED;
            projectile.size = SIDE_PROJECTILE_SIZE;
            projectile.trailTimer = 0.0f;
            projectile.active = true;
            sideProjectileList.push_back(projectile);
            sideWarningList[i].active = false;
        }
    }

    for (size_t i = 0; i < meteorList.size(); ++i) {
        if (!meteorList[i].active) continue;

        meteorList[i].y += meteorList[i].velocityY * dt;
        meteorList[i].speed = fabsf(meteorList[i].velocityY);
        meteorList[i].flickerTimer += dt;

        SpawnFlameParticle(
            meteorList[i].x + ((rand() % 20) - 10.0f),
            meteorList[i].y + 20.0f,
            ((rand() % 30) - 15.0f),
            80.0f + (float)(rand() % 40),
            34.0f + (float)(rand() % 10),
            0.20f,
            1.0f, 0.55f, 0.08f,
            1.0f, 1.0f,
            (float)(rand() % 360));

        if (meteorList[i].y < hamster.position.y - 900.0f) {
            meteorList[i].active = false;
        }
    }

    for (size_t i = 0; i < sideProjectileList.size(); ++i) {
        if (!sideProjectileList[i].active) continue;

        sideProjectileList[i].x += sideProjectileList[i].velocityX * dt;
        sideProjectileList[i].trailTimer += dt;

        if (sideProjectileList[i].trailTimer >= 0.02f) {
            sideProjectileList[i].trailTimer = 0.0f;
            SpawnMissileTailFlame(sideProjectileList[i].x, sideProjectileList[i].y, sideProjectileList[i].fromLeft);
        }

        if (fabsf(sideProjectileList[i].x - hamster.position.x) > 1200.0f) {
            sideProjectileList[i].active = false;
        }
    }

    for (size_t i = 0; i < particleList.size(); ++i) {
        if (!particleList[i].active) continue;

        particleList[i].life -= dt;
        particleList[i].x += particleList[i].vx * dt;
        particleList[i].y += particleList[i].vy * dt;
        particleList[i].rotation += 2.5f * dt;

        particleList[i].vx *= (1.0f - (1.8f * dt));
        particleList[i].vy *= (1.0f - (1.0f * dt));

        if (particleList[i].life <= 0.0f) {
            particleList[i].active = false;
        }
    }

    CleanupInactiveHazards();
}

void Hazard_Draw()
{
    if (!pMeshHazard) return;

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    if (pTexWarning) {
        AEGfxTextureSet(pTexWarning, 0, 0);

        for (size_t i = 0; i < telegraphList.size(); ++i) {
            if (!telegraphList[i].active) continue;

            float blink = (sinf(telegraphList[i].timer * 40.0f) * 0.5f) + 0.5f;
            AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, blink);

            AEMtx33 scale, trans, m;
            AEMtx33Scale(&scale, 60.0f, 60.0f);
            AEMtx33Trans(&trans, telegraphList[i].x, hamster.position.y + 420.0f);
            AEMtx33Concat(&m, &trans, &scale);
            AEGfxSetTransform(m.m);
            AEGfxMeshDraw(pMeshHazard, AE_GFX_MDM_TRIANGLES);
        }

        for (size_t i = 0; i < sideWarningList.size(); ++i) {
            if (!sideWarningList[i].active) continue;

            float blink = (sinf(sideWarningList[i].timer * 35.0f) * 0.5f) + 0.5f;
            AEGfxSetColorToMultiply(1.0f, 0.85f, 0.3f, blink);

            AEMtx33 scale, trans, m;
            AEMtx33Scale(&scale, 70.0f, 70.0f);
            AEMtx33Trans(&trans, sideWarningList[i].x, sideWarningList[i].y);
            AEMtx33Concat(&m, &trans, &scale);
            AEGfxSetTransform(m.m);
            AEGfxMeshDraw(pMeshHazard, AE_GFX_MDM_TRIANGLES);
        }
    }

    if (pTexTrail) {
        AEGfxTextureSet(pTexTrail, 0, 0);
        for (size_t i = 0; i < particleList.size(); ++i) {
            if (!particleList[i].active) continue;

            float alpha = particleList[i].life / particleList[i].maxLife;
            float scaleAlpha = 0.55f + (0.45f * alpha);

            AEGfxSetColorToMultiply(
                particleList[i].r,
                particleList[i].g,
                particleList[i].b,
                alpha);

            AEMtx33 s, r, tr, m;
            AEMtx33Scale(
                &s,
                particleList[i].size * particleList[i].stretchX * scaleAlpha,
                particleList[i].size * particleList[i].stretchY * scaleAlpha);
            AEMtx33Rot(&r, particleList[i].rotation);
            AEMtx33Trans(&tr, particleList[i].x, particleList[i].y);
            AEMtx33Concat(&m, &r, &s);
            AEMtx33Concat(&m, &tr, &m);
            AEGfxSetTransform(m.m);
            AEGfxMeshDraw(pMeshHazard, AE_GFX_MDM_TRIANGLES);
        }
    }

    // --- Draw the Random Hazards! ---
    for (size_t i = 0; i < meteorList.size(); ++i) {
        if (!meteorList[i].active) continue;

        // Pick the right texture and color tint based on type
        if (meteorList[i].type == 0 && pTexMeteor) {
            AEGfxTextureSet(pTexMeteor, 0, 0);
            AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
        }
        else if (meteorList[i].type == 1 && pTexToiletPaper) {
            AEGfxTextureSet(pTexToiletPaper, 0, 0);
            AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f); // White tint for Toilet Paper
        }
        else if (meteorList[i].type == 2 && pTexIron) {
            AEGfxTextureSet(pTexIron, 0, 0);
            AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
        }

        AEMtx33 s, tr, res;
        AEMtx33Scale(&s, meteorList[i].size, meteorList[i].size);
        AEMtx33Trans(&tr, meteorList[i].x, meteorList[i].y);
        AEMtx33Concat(&res, &tr, &s);

        AEGfxSetTransform(res.m);
        AEGfxMeshDraw(pMeshHazard, AE_GFX_MDM_TRIANGLES);
    }

    // Reset Color Multiplier after drawing hazards
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);

    for (size_t i = 0; i < sideProjectileList.size(); ++i) {
        if (!sideProjectileList[i].active) continue;

        AEGfxTextureSet(sideProjectileList[i].fromLeft ? pTexMissileLeft : pTexMissileRight, 0, 0);
        AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);

        AEMtx33 s, tr, res;
        AEMtx33Scale(&s, sideProjectileList[i].size, sideProjectileList[i].size * 0.6f);
        AEMtx33Trans(&tr, sideProjectileList[i].x, sideProjectileList[i].y);
        AEMtx33Concat(&res, &tr, &s);
        AEGfxSetTransform(res.m);
        AEGfxMeshDraw(pMeshHazard, AE_GFX_MDM_TRIANGLES);
    }
}

void Hazard_DrawOverlay(float playerX, float playerY)
{
    if (!isDarknessActive || !pMeshHazard) return;

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);

    const float pulse = 1.0f + (0.04f * sinf(survivalTime * 2.5f));

    // Outer fully dark mask
    const float outerHoleX = 290.0f * pulse;
    const float outerHoleY = 250.0f * pulse;

    // Mid ring for softer edge
    const float midHoleX = 235.0f * pulse;
    const float midHoleY = 205.0f * pulse;

    // Inner ring keeps the center readable
    const float innerHoleX = 185.0f * pulse;
    const float innerHoleY = 165.0f * pulse;

    const float bigSize = 4000.0f;

    auto DrawMaskBand = [&](float holeX, float holeY, float alpha)
        {
            AEMtx33 s, tr, m;
            AEGfxSetColorToMultiply(0.0f, 0.0f, 0.0f, alpha);

            // top
            AEMtx33Scale(&s, bigSize * 2.0f, bigSize);
            AEMtx33Trans(&tr, playerX, playerY + holeY + (bigSize * 0.5f));
            AEMtx33Concat(&m, &tr, &s);
            AEGfxSetTransform(m.m);
            AEGfxMeshDraw(pMeshHazard, AE_GFX_MDM_TRIANGLES);

            // bottom
            AEMtx33Trans(&tr, playerX, playerY - holeY - (bigSize * 0.5f));
            AEMtx33Concat(&m, &tr, &s);
            AEGfxSetTransform(m.m);
            AEGfxMeshDraw(pMeshHazard, AE_GFX_MDM_TRIANGLES);

            // left
            AEMtx33Scale(&s, bigSize, holeY * 2.0f);
            AEMtx33Trans(&tr, playerX - holeX - (bigSize * 0.5f), playerY);
            AEMtx33Concat(&m, &tr, &s);
            AEGfxSetTransform(m.m);
            AEGfxMeshDraw(pMeshHazard, AE_GFX_MDM_TRIANGLES);

            // right
            AEMtx33Trans(&tr, playerX + holeX + (bigSize * 0.5f), playerY);
            AEMtx33Concat(&m, &tr, &s);
            AEGfxSetTransform(m.m);
            AEGfxMeshDraw(pMeshHazard, AE_GFX_MDM_TRIANGLES);
        };

    // Draw from darkest outer band to lighter inner feather
    DrawMaskBand(outerHoleX, outerHoleY, 0.92f);
    DrawMaskBand(midHoleX, midHoleY, 0.55f);
    DrawMaskBand(innerHoleX, innerHoleY, 0.28f);

    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
}

float Hazard_GetMeteorSpeed()
{
    return GetCurrentMeteorSpeedInternal();
}

bool Hazard_CheckPlayerCollision(const AABB& playerAABB)
{
    for (size_t i = 0; i < meteorList.size(); ++i) {
        if (!meteorList[i].active) continue;

        if (CollisionIntersection_RectRect(playerAABB, MakeMeteorAABB(meteorList[i]))) {
            return true;
        }
    }

    for (size_t i = 0; i < sideProjectileList.size(); ++i) {
        if (!sideProjectileList[i].active) continue;

        if (CollisionIntersection_RectRect(playerAABB, MakeSideProjectileAABB(sideProjectileList[i]))) {
            return true;
        }
    }

    return false;
}

void Hazard_GetDebugAABBs(std::vector<AABB>& outAABBs)
{
    outAABBs.clear();

    for (size_t i = 0; i < meteorList.size(); ++i) {
        if (meteorList[i].active) {
            outAABBs.push_back(MakeMeteorAABB(meteorList[i]));
        }
    }

    for (size_t i = 0; i < sideProjectileList.size(); ++i) {
        if (sideProjectileList[i].active) {
            outAABBs.push_back(MakeSideProjectileAABB(sideProjectileList[i]));
        }
    }
}

void Hazard_ClearAll()
{
    meteorList.clear();
    telegraphList.clear();
    particleList.clear();
    sideWarningList.clear();
    sideProjectileList.clear();
    columnLocks.clear();
}

void Hazard_Unload()
{
    if (pMeshHazard) {
        AEGfxMeshFree(pMeshHazard);
        pMeshHazard = nullptr;
    }
    if (pTexMeteor) {
        AEGfxTextureUnload(pTexMeteor);
        pTexMeteor = nullptr;
    }
    if (pTexToiletPaper) {
        AEGfxTextureUnload(pTexToiletPaper);
        pTexToiletPaper = nullptr;
    }
    if (pTexIron) {
        AEGfxTextureUnload(pTexIron);
        pTexIron = nullptr;
    }
    if (pTexTrail) {
        AEGfxTextureUnload(pTexTrail);
        pTexTrail = nullptr;
    }
    if (pTexWarning) {
        AEGfxTextureUnload(pTexWarning);
        pTexWarning = nullptr;
    }
    if (pTexMissileLeft) {
        AEGfxTextureUnload(pTexMissileLeft);
        pTexMissileLeft = nullptr;
    }
    if (pTexMissileRight) {
        AEGfxTextureUnload(pTexMissileRight);
        pTexMissileRight = nullptr;
    }

    Hazard_ClearAll();
}

std::vector<Meteor>& GetMeteors()
{
    return meteorList;
}   