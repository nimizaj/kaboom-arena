// ============================================================
// path: BEAN/BEAN/ChunkMap.cpp
// ============================================================
#include "ChunkMap.hpp"
#include <stdlib.h>
#include <string.h>

namespace
{
    Platform gPlatforms[GET_PLATFORM_INSTANCE_NUM];
    AEGfxVertexList* pMeshPlatform = nullptr;
    AEGfxTexture* pTexPlatform = nullptr;

    bool gIsPhaseA = true;
    float gPhaseTimer = 0.0f;

    void ClearPlatforms()
    {
        memset(gPlatforms, 0, sizeof(gPlatforms));

        for (int i = 0; i < GET_PLATFORM_INSTANCE_NUM; ++i) {
            gPlatforms[i].rotation = 0.0f;
            gPlatforms[i].Current_State = 0;
            gPlatforms[i].pTex = pTexPlatform;
            gPlatforms[i].color = 0xFFFFFFFF;
        }
    }

    void SetPlatform(int index, float x, float y, float width, float height)
    {
        if (index < 0 || index >= GET_PLATFORM_INSTANCE_NUM) {
            return;
        }

        gPlatforms[index].Current_State = 1;
        gPlatforms[index].position.x = x;
        gPlatforms[index].position.y = y;
        gPlatforms[index].scale.x = width;
        gPlatforms[index].scale.y = height;
        gPlatforms[index].rotation = 0.0f;
        gPlatforms[index].pTex = pTexPlatform;
        gPlatforms[index].color = 0xFFFFFFFF;
    }

    AABB BuildPlatformAABB(const Platform& platform)
    {
        AABB platformAABB;
        platformAABB.min.x = platform.position.x - (platform.scale.x / 2.0f);
        platformAABB.max.x = platform.position.x + (platform.scale.x / 2.0f);
        platformAABB.min.y = platform.position.y - (platform.scale.y / 2.0f);
        platformAABB.max.y = platform.position.y + (platform.scale.y / 2.0f);
        return platformAABB;
    }
}

void ChunkMap_Load()
{
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f,
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pMeshPlatform = AEGfxMeshEnd();

    pTexPlatform = AEGfxTextureLoad("Assets/ground_green.png");
}

void ChunkMap_Init()
{
    gIsPhaseA = true;
    gPhaseTimer = 0.0f;

    ClearPlatforms();

    // Legacy hardcoded terrain lives here temporarily until text-loaded chunks land.
    SetPlatform(0, 0.0f, -450.0f, 1800.0f, 100.0f);

    const float platformPositions[14][2] = {
        { -550.0f, -300.0f },
        { -400.0f, -150.0f },
        { -150.0f, -150.0f },
        { -250.0f,   -0.0f },
        {   50.0f,   -0.0f },
        {  200.0f, -300.0f },
        {  300.0f, -150.0f },
        {  550.0f,   -0.0f },
        {  620.0f, -250.0f },
        { -550.0f,    0.0f },
        { -250.0f,  250.0f },
        {  200.0f,  100.0f },
        {  300.0f,  150.0f },
        {  550.0f,    0.0f }
    };

    for (int i = 0; i < 14; ++i) {
        SetPlatform(i + 1, platformPositions[i][0], platformPositions[i][1], 180.0f, 40.0f);
    }
}

void ChunkMap_Update(float dt, float playerX)
{
    (void)playerX;
    gPhaseTimer += dt;
}

void ChunkMap_Draw()
{
    if (!pMeshPlatform) {
        return;
    }

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    for (int i = 0; i < GET_PLATFORM_INSTANCE_NUM; ++i) {
        if (gPlatforms[i].Current_State == 0) {
            continue;
        }

        AEGfxTextureSet(gPlatforms[i].pTex, 0, 0);

        AEMtx33 scale;
        AEMtx33 rot;
        AEMtx33 trans;
        AEMtx33 result;
        AEMtx33Scale(&scale, gPlatforms[i].scale.x, gPlatforms[i].scale.y);
        AEMtx33Rot(&rot, gPlatforms[i].rotation);
        AEMtx33Trans(&trans, gPlatforms[i].position.x, gPlatforms[i].position.y);
        AEMtx33Concat(&result, &rot, &scale);
        AEMtx33Concat(&result, &trans, &result);

        AEGfxSetTransform(result.m);
        AEGfxMeshDraw(pMeshPlatform, AE_GFX_MDM_TRIANGLES);
    }
}

void ChunkMap_Unload()
{
    if (pMeshPlatform) {
        AEGfxMeshFree(pMeshPlatform);
        pMeshPlatform = nullptr;
    }

    if (pTexPlatform) {
        AEGfxTextureUnload(pTexPlatform);
        pTexPlatform = nullptr;
    }
}

const Platform* ChunkMap_GetPlatforms()
{
    return gPlatforms;
}

int ChunkMap_GetPlatformCount()
{
    return GET_PLATFORM_INSTANCE_NUM;
}

void ChunkMap_GetCollisionRectsNear(const AABB& area, std::vector<AABB>& outRects)
{
    outRects.clear();

    AABB query = area;
    query.min.x -= 200.0f;
    query.max.x += 200.0f;
    query.min.y -= 200.0f;
    query.max.y += 200.0f;

    for (int i = 0; i < GET_PLATFORM_INSTANCE_NUM; ++i) {
        if (gPlatforms[i].Current_State == 0) {
            continue;
        }

        AABB platformAABB = BuildPlatformAABB(gPlatforms[i]);
        if (CollisionIntersection_RectRect(query, platformAABB)) {
            outRects.push_back(platformAABB);
        }
    }
}

bool ChunkMap_GetRandomSpawnPlatformPosition(float* outX, float* outY)
{
    if (!outX || !outY) {
        return false;
    }

    int candidates[GET_PLATFORM_INSTANCE_NUM];
    int candidateCount = 0;

    for (int i = 1; i < GET_PLATFORM_INSTANCE_NUM; ++i) {
        if (gPlatforms[i].Current_State == 0) {
            continue;
        }

        if (gPlatforms[i].scale.y >= 80.0f) {
            continue;
        }

        candidates[candidateCount++] = i;
    }

    if (candidateCount == 0) {
        return false;
    }

    const int chosenIndex = candidates[rand() % candidateCount];
    *outX = gPlatforms[chosenIndex].position.x;
    *outY = gPlatforms[chosenIndex].position.y + 60.0f;
    return true;
}

bool ChunkMap_IsPhaseA()
{
    return gIsPhaseA;
}

float ChunkMap_GetPhaseTimer()
{
    return gPhaseTimer;
}
