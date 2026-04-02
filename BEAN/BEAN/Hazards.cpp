#include "Hazards.hpp"
#include "GameConfig.hpp"
#include "ChunkMap.hpp"
#include <stdlib.h>
#include <math.h>
#include <stdio.h>

struct FlameParticle
{
    float x, y;
    float life;
    float maxLife;
    float size;
    float rotation;
    bool active;
};

static std::vector<FlameParticle> particleList;
static std::vector<Meteor> meteorList;
static std::vector<Telegraph> telegraphList;

static AEGfxVertexList* pMeshMeteor = nullptr;

static AEGfxTexture* pTexMeteor = nullptr;
static AEGfxTexture* pTexTrail = nullptr;
static AEGfxTexture* pTexWarning = nullptr;

static float survivalTime = 0.0f;
static float spawnTimer = 0.0f;

static bool isDarknessActive = false;
static float darknessTimer = 0.0f;
static float timeUntilDarkness = 0.0f;

static const float TELEGRAPH_DURATION = 0.5f;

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

static float GetCurrentMeteorSpeedInternal()
{
    float currentSpeed = START_SPEED - (survivalTime * GetSpeedDecayPerSecond());
    if (currentSpeed < MAX_SPEED) {
        currentSpeed = MAX_SPEED;
    }
    return currentSpeed;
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
    pMeshMeteor = AEGfxMeshEnd();

    pTexMeteor = AEGfxTextureLoad("Assets/meteor.png");
    pTexTrail = AEGfxTextureLoad("Assets/PNG/Particles/flame.png");
    pTexWarning = AEGfxTextureLoad("Assets/warning.png");

    if (!pTexMeteor || !pTexTrail || !pTexWarning) {
        printf("ERROR: Failed to load Hazard textures\n");
    }
}

void Hazard_Init()
{
    meteorList.clear();
    telegraphList.clear();
    particleList.clear();

    survivalTime = 0.0f;
    spawnTimer = START_SPAWN_RATE;

    isDarknessActive = false;
    darknessTimer = 0.0f;
    timeUntilDarkness = BASE_DARKNESS_COOLDOWN;
}

void Hazard_ResetDifficulty()
{
    survivalTime = 0.0f;
    spawnTimer = START_SPAWN_RATE;
}

void Hazard_ApplyHourglassReset()
{
    Hazard_ResetDifficulty();

    for (int i = 0; i < (int)meteorList.size(); ++i) {
        if (!meteorList[i].active) continue;
        meteorList[i].velocityY = START_SPEED;
        meteorList[i].speed = fabsf(START_SPEED);
    }
}

void Hazard_Update(float dt)
{
    survivalTime += dt;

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

    spawnTimer -= dt;
    if (spawnTimer <= 0.0f) {
        float telegraphX = 0.0f;
        if (ChunkMap_GetRandomHazardSpawnX(&telegraphX)) {
            Telegraph t;
            t.x = telegraphX;
            t.timer = TELEGRAPH_DURATION;
            t.active = true;
            telegraphList.push_back(t);
        }

        spawnTimer = GetCurrentSpawnRate();
    }

    for (int i = 0; i < (int)telegraphList.size(); ++i) {
        if (!telegraphList[i].active) continue;

        telegraphList[i].timer -= dt;
        if (telegraphList[i].timer <= 0.0f) {
            Meteor m;
            m.x = telegraphList[i].x;
            m.y = 550.0f;
            m.velocityY = GetCurrentMeteorSpeedInternal();
            m.size = 80.0f;
            m.speed = fabsf(m.velocityY);
            m.active = true;
            m.flickerTimer = 0.0f;

            meteorList.push_back(m);
            telegraphList[i].active = false;
        }
    }

    for (int i = 0; i < (int)meteorList.size(); ++i) {
        if (!meteorList[i].active) continue;

        meteorList[i].y += meteorList[i].velocityY * dt;
        meteorList[i].speed = fabsf(meteorList[i].velocityY);
        meteorList[i].flickerTimer += dt;

        FlameParticle p;
        p.x = meteorList[i].x + ((rand() % 20) - 10.0f);
        p.y = meteorList[i].y + 20.0f;
        p.maxLife = 0.3f;
        p.life = p.maxLife;
        p.size = 40.0f;
        p.rotation = (float)(rand() % 360);
        p.active = true;
        particleList.push_back(p);

        if (meteorList[i].y < -650.0f) {
            meteorList[i].active = false;
        }
    }

    for (int i = 0; i < (int)particleList.size(); ++i) {
        if (!particleList[i].active) continue;

        particleList[i].life -= dt;
        particleList[i].y += 50.0f * dt;
        if (particleList[i].life <= 0.0f) {
            particleList[i].active = false;
        }
    }
}

void Hazard_Draw()
{
    if (!pMeshMeteor) return;

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    if (pTexWarning) {
        AEGfxTextureSet(pTexWarning, 0, 0);
        for (const auto& t : telegraphList) {
            if (!t.active) continue;

            float blink = (sinf(t.timer * 40.0f) * 0.5f) + 0.5f;
            AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, blink);

            AEMtx33 scale, trans, m;
            AEMtx33Scale(&scale, 60.0f, 60.0f);
            AEMtx33Trans(&trans, t.x, 400.0f);
            AEMtx33Concat(&m, &trans, &scale);
            AEGfxSetTransform(m.m);
            AEGfxMeshDraw(pMeshMeteor, AE_GFX_MDM_TRIANGLES);
        }
    }

    if (pTexTrail) {
        AEGfxTextureSet(pTexTrail, 0, 0);
        for (const auto& p : particleList) {
            if (!p.active) continue;

            float alpha = p.life / p.maxLife;
            AEGfxSetColorToMultiply(1.0f, 0.5f, 0.0f, alpha);

            AEMtx33 s, r, tr, m;
            AEMtx33Scale(&s, p.size * alpha, p.size * alpha);
            AEMtx33Rot(&r, p.rotation);
            AEMtx33Trans(&tr, p.x, p.y);
            AEMtx33Concat(&m, &r, &s);
            AEMtx33Concat(&m, &tr, &m);
            AEGfxSetTransform(m.m);
            AEGfxMeshDraw(pMeshMeteor, AE_GFX_MDM_TRIANGLES);
        }
    }

    if (pTexMeteor) {
        AEGfxTextureSet(pTexMeteor, 0, 0);
        AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);

        for (const auto& m : meteorList) {
            if (!m.active) continue;

            AEMtx33 s, tr, res;
            AEMtx33Scale(&s, m.size, m.size);
            AEMtx33Trans(&tr, m.x, m.y);
            AEMtx33Concat(&res, &tr, &s);
            AEGfxSetTransform(res.m);
            AEGfxMeshDraw(pMeshMeteor, AE_GFX_MDM_TRIANGLES);
        }
    }
}

void Hazard_DrawOverlay(float playerX, float playerY)
{
    if (!isDarknessActive || !pMeshMeteor) return;

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    AEGfxSetColorToMultiply(0.0f, 0.0f, 0.0f, 1.0f);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    const float holeRad = 300.0f;
    const float bigSize = 4000.0f;

    AEMtx33 s, tr, m;

    AEMtx33Scale(&s, bigSize * 2.0f, bigSize);
    AEMtx33Trans(&tr, playerX, playerY + holeRad + (bigSize / 2.0f));
    AEMtx33Concat(&m, &tr, &s);
    AEGfxSetTransform(m.m);
    AEGfxMeshDraw(pMeshMeteor, AE_GFX_MDM_TRIANGLES);

    AEMtx33Trans(&tr, playerX, playerY - holeRad - (bigSize / 2.0f));
    AEMtx33Concat(&m, &tr, &s);
    AEGfxSetTransform(m.m);
    AEGfxMeshDraw(pMeshMeteor, AE_GFX_MDM_TRIANGLES);

    AEMtx33Scale(&s, bigSize, holeRad * 2.0f);
    AEMtx33Trans(&tr, playerX - holeRad - (bigSize / 2.0f), playerY);
    AEMtx33Concat(&m, &tr, &s);
    AEGfxSetTransform(m.m);
    AEGfxMeshDraw(pMeshMeteor, AE_GFX_MDM_TRIANGLES);

    AEMtx33Trans(&tr, playerX + holeRad + (bigSize / 2.0f), playerY);
    AEMtx33Concat(&m, &tr, &s);
    AEGfxSetTransform(m.m);
    AEGfxMeshDraw(pMeshMeteor, AE_GFX_MDM_TRIANGLES);
}

float Hazard_GetMeteorSpeed()
{
    return GetCurrentMeteorSpeedInternal();
}

void Hazard_Unload()
{
    if (pMeshMeteor) {
        AEGfxMeshFree(pMeshMeteor);
        pMeshMeteor = nullptr;
    }
    if (pTexMeteor) {
        AEGfxTextureUnload(pTexMeteor);
        pTexMeteor = nullptr;
    }
    if (pTexTrail) {
        AEGfxTextureUnload(pTexTrail);
        pTexTrail = nullptr;
    }
    if (pTexWarning) {
        AEGfxTextureUnload(pTexWarning);
        pTexWarning = nullptr;
    }

    meteorList.clear();
    particleList.clear();
    telegraphList.clear();
}

std::vector<Meteor>& GetMeteors()
{
    return meteorList;
}
