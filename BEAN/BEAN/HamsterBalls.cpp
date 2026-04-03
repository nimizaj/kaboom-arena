// ============================================================
// path: BEAN/BEAN/HamsterBalls.cpp
// ============================================================
#include "HamsterBalls.hpp"
#include "ChunkMap.hpp"
#include "Player.hpp"
#include "Collision.hpp"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <algorithm>

extern Player hamster;

namespace
{
    static std::vector<HamsterBall> hamsterBallList;
    static std::vector<AEVec2> collectedAnchors;
    static AEGfxVertexList* pMeshHamsterBall = nullptr;
    static AEGfxTexture* pTexHamsterBall = nullptr;

    static float totalSessionTime = 0.0f;
    static bool wasPhaseUnstableLastFrame = false;

    static const int BALL_SCORE_VALUE = 100;
    static const float BALL_SIZE = 18.0f;
    static const float BALL_PLATFORM_OFFSET_Y = 45.0f;
    static const float HOVER_SPEED = 3.8f;
    static const float HOVER_AMPLITUDE = 8.0f;
    static const float POSITION_MATCH_EPSILON = 2.0f;

    static bool PositionsMatch(float ax, float ay, float bx, float by)
    {
        return fabsf(ax - bx) <= POSITION_MATCH_EPSILON &&
            fabsf(ay - by) <= POSITION_MATCH_EPSILON;
    }

    static int FindBallIndexByAnchor(float x, float y)
    {
        for (int i = 0; i < (int)hamsterBallList.size(); ++i) {
            if (PositionsMatch(hamsterBallList[i].x, hamsterBallList[i].y, x, y)) {
                return i;
            }
        }
        return -1;
    }

    static bool IsAnchorCollected(float x, float y)
    {
        for (int i = 0; i < (int)collectedAnchors.size(); ++i) {
            if (PositionsMatch(collectedAnchors[i].x, collectedAnchors[i].y, x, y)) {
                return true;
            }
        }
        return false;
    }

    static void MarkAnchorCollected(float x, float y)
    {
        if (IsAnchorCollected(x, y)) {
            return;
        }

        AEVec2 anchor;
        anchor.x = x;
        anchor.y = y;
        collectedAnchors.push_back(anchor);
    }

    static float GetHamsterBallHoverOffset(int index)
    {
        return sinf((totalSessionTime * HOVER_SPEED) + (index * 0.85f)) * HOVER_AMPLITUDE;
    }

    static AABB GetHamsterBallAABB(const HamsterBall& ball, int index)
    {
        const float hoverYOffset = GetHamsterBallHoverOffset(index);
        AABB aabb;
        aabb.min.x = ball.x - (ball.size * 0.5f);
        aabb.max.x = ball.x + (ball.size * 0.5f);
        aabb.min.y = (ball.y + hoverYOffset) - (ball.size * 0.5f);
        aabb.max.y = (ball.y + hoverYOffset) + (ball.size * 0.5f);
        return aabb;
    }

    static AEGfxTexture* TryLoadHamsterBallTexture()
    {
        AEGfxTexture* tex = nullptr;

        tex = AEGfxTextureLoad("Assets/hamster_ball.png");
        if (tex) return tex;

        tex = AEGfxTextureLoad("Assets/hamsterball.png");
        if (tex) return tex;

        tex = AEGfxTextureLoad("Assets/PNG/Items/hamster_ball.png");
        if (tex) return tex;

        tex = AEGfxTextureLoad("Assets/PNG/Items/hamsterball.png");
        return tex;
    }

    static void SyncHamsterBallsToPlatforms()
    {
        const Platform* platforms = ChunkMap_GetPlatforms();
        const int platformCount = ChunkMap_GetPlatformCount();

        if (!platforms || platformCount <= 0) {
            hamsterBallList.clear();
            collectedAnchors.clear();
            return;
        }

        std::vector<AEVec2> currentAnchors;
        currentAnchors.reserve((size_t)platformCount);

        for (int i = 0; i < platformCount; ++i) {
            AEVec2 anchor;
            anchor.x = platforms[i].position.x;
            anchor.y = platforms[i].position.y + (platforms[i].scale.y * 0.5f) + BALL_PLATFORM_OFFSET_Y;
            currentAnchors.push_back(anchor);
        }

        hamsterBallList.erase(
            std::remove_if(hamsterBallList.begin(), hamsterBallList.end(),
                [&](const HamsterBall& ball)
                {
                    for (int i = 0; i < (int)currentAnchors.size(); ++i) {
                        if (PositionsMatch(ball.x, ball.y, currentAnchors[i].x, currentAnchors[i].y)) {
                            return false;
                        }
                    }
                    return true;
                }),
            hamsterBallList.end());

        collectedAnchors.erase(
            std::remove_if(collectedAnchors.begin(), collectedAnchors.end(),
                [&](const AEVec2& anchor)
                {
                    for (int i = 0; i < (int)currentAnchors.size(); ++i) {
                        if (PositionsMatch(anchor.x, anchor.y, currentAnchors[i].x, currentAnchors[i].y)) {
                            return false;
                        }
                    }
                    return true;
                }),
            collectedAnchors.end());

        for (int i = 0; i < platformCount; ++i) {
            const Platform& platform = platforms[i];
            const float anchorX = platform.position.x;
            const float anchorY = platform.position.y + (platform.scale.y * 0.5f) + BALL_PLATFORM_OFFSET_Y;
            const bool platformVisible = (platform.Current_State != 0) && !platform.isCollapsed;

            if (IsAnchorCollected(anchorX, anchorY)) {
                const int existingIndex = FindBallIndexByAnchor(anchorX, anchorY);
                if (existingIndex >= 0) {
                    hamsterBallList[existingIndex].active = false;
                }
                continue;
            }

            const int existingIndex = FindBallIndexByAnchor(anchorX, anchorY);
            if (existingIndex >= 0) {
                hamsterBallList[existingIndex].x = anchorX;
                hamsterBallList[existingIndex].y = anchorY;
                hamsterBallList[existingIndex].size = BALL_SIZE;
                hamsterBallList[existingIndex].active = platformVisible;
            }
            else {
                HamsterBall ball;
                ball.x = anchorX;
                ball.y = anchorY;
                ball.size = BALL_SIZE;
                ball.active = platformVisible;
                hamsterBallList.push_back(ball);
            }
        }
    }
}

void HamsterBall_Load()
{
    AEGfxMeshStart();
    AEGfxTriAdd(-1.0f, -1.0f, 0xFFFFFFFF, 0.0f, 1.0f,
        1.0f, -1.0f, 0xFFFFFFFF, 1.0f, 1.0f,
        -1.0f, 1.0f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(1.0f, -1.0f, 0xFFFFFFFF, 1.0f, 1.0f,
        1.0f, 1.0f, 0xFFFFFFFF, 1.0f, 0.0f,
        -1.0f, 1.0f, 0xFFFFFFFF, 0.0f, 0.0f);
    pMeshHamsterBall = AEGfxMeshEnd();

    pTexHamsterBall = TryLoadHamsterBallTexture();
    if (!pTexHamsterBall) {
        printf("WARNING: Failed to load hamster ball sprite. Using fallback tint.\n");
    }
}

void HamsterBall_Init()
{
    hamsterBallList.clear();
    collectedAnchors.clear();
    totalSessionTime = 0.0f;
    wasPhaseUnstableLastFrame = false;
}

void HamsterBall_Update(float dt)
{
    totalSessionTime += dt;

    const bool phaseUnstable = ChunkMap_IsPhaseWarning() || ChunkMap_IsPhaseTransition();
    if (phaseUnstable) {
        if (!wasPhaseUnstableLastFrame) {
            hamsterBallList.clear();
            collectedAnchors.clear();
        }
        wasPhaseUnstableLastFrame = true;
        return;
    }

    if (wasPhaseUnstableLastFrame) {
        wasPhaseUnstableLastFrame = false;
    }

    SyncHamsterBallsToPlatforms();
}

void HamsterBall_Draw()
{
    if (!pMeshHamsterBall) {
        return;
    }

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);

    for (int i = 0; i < (int)hamsterBallList.size(); ++i) {
        if (!hamsterBallList[i].active) {
            continue;
        }

        if (pTexHamsterBall) {
            AEGfxTextureSet(pTexHamsterBall, 0, 0);
            AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
        }
        else {
            AEGfxTextureSet(nullptr, 0, 0);
            AEGfxSetRenderMode(AE_GFX_RM_COLOR);
            AEGfxSetColorToMultiply(1.0f, 0.9f, 0.35f, 1.0f);
        }

        const float hoverYOffset = GetHamsterBallHoverOffset(i);
        const float finalDrawY = hamsterBallList[i].y + hoverYOffset;

        AEMtx33 scale, trans, final;
        AEMtx33Scale(&scale, hamsterBallList[i].size, hamsterBallList[i].size);
        AEMtx33Trans(&trans, hamsterBallList[i].x, finalDrawY);
        AEMtx33Concat(&final, &trans, &scale);
        AEGfxSetTransform(final.m);
        AEGfxMeshDraw(pMeshHamsterBall, AE_GFX_MDM_TRIANGLES);

        if (!pTexHamsterBall) {
            AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
        }
    }

    AEGfxTextureSet(nullptr, 0, 0);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
}

bool HamsterBall_HandlePlayerCollection(Player* pPlayer, HamsterBallCollectEvent* outEvent)
{
    if (outEvent) {
        outEvent->collected = false;
        outEvent->worldX = 0.0f;
        outEvent->worldY = 0.0f;
        outEvent->points = BALL_SCORE_VALUE;
    }

    if (!pPlayer) {
        return false;
    }

    const AABB playerAABB = Player_GetAABB(pPlayer);

    for (int i = 0; i < (int)hamsterBallList.size(); ++i) {
        if (!hamsterBallList[i].active) {
            continue;
        }

        const AABB ballAABB = GetHamsterBallAABB(hamsterBallList[i], i);
        if (!CollisionIntersection_RectRect(playerAABB, ballAABB)) {
            continue;
        }

        if (outEvent) {
            outEvent->collected = true;
            outEvent->worldX = hamsterBallList[i].x;
            outEvent->worldY = hamsterBallList[i].y + GetHamsterBallHoverOffset(i);
            outEvent->points = BALL_SCORE_VALUE;
        }

        MarkAnchorCollected(hamsterBallList[i].x, hamsterBallList[i].y);
        hamsterBallList[i].active = false;
        return true;
    }

    return false;
}

std::vector<HamsterBall>& GetHamsterBalls()
{
    return hamsterBallList;
}

void HamsterBall_Unload()
{
    hamsterBallList.clear();
    collectedAnchors.clear();

    if (pMeshHamsterBall) {
        AEGfxMeshFree(pMeshHamsterBall);
        pMeshHamsterBall = nullptr;
    }

    if (pTexHamsterBall) {
        AEGfxTextureUnload(pTexHamsterBall);
        pTexHamsterBall = nullptr;
    }
}
