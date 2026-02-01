#include "Player.hpp"
#include "Environment.hpp"
#include "Collision.hpp"
#include "Hazards.hpp"
#include "Main.hpp"
#include "Levels.hpp"
#include <stdio.h>


void Player_Load(Player* pPlayer)
{
    // Create the "Player" square mesh
    AEGfxMeshStart();
    AEGfxTriAdd(
        -0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 0.0f,
        0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(
        0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 0.0f,
        0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pPlayer->pMesh = AEGfxMeshEnd();
}

void Player_Init(Player* pPlayer, float startX, float startY)
{
    pPlayer->x = startX;
    pPlayer->y = startY;
    pPlayer->velX = 0.0f;
    pPlayer->velY = 0.0f;
    pPlayer->isGrounded = false;
}

//void Player_Update(Player* pPlayer, float dt)
//{
//    // Inputs (WASD and Arrow Keys)
//
//    // Move Left (A or Left Arrow Key)
//    if (AEInputCheckCurr(AEVK_A) || AEInputCheckCurr(AEVK_LEFT))
//        pPlayer->velX = -PLAYER_MOVE_SPEED;
//
//    // Move Right (D or Right Arrow Key)
//    else if (AEInputCheckCurr(AEVK_D) || AEInputCheckCurr(AEVK_RIGHT))
//        pPlayer->velX = PLAYER_MOVE_SPEED;
//
//    // Stop if no keys pressed
//    else
//        pPlayer->velX = 0.0f;
//
//    // Jump (Space or W or Up Arrow Key) - Only if player is on the ground
//    if (pPlayer->isGrounded &&
//        (AEInputCheckTriggered(AEVK_SPACE) || AEInputCheckTriggered(AEVK_W) || AEInputCheckTriggered(AEVK_UP)))
//    {
//        pPlayer->velY = PLAYER_JUMP_FORCE;
//        pPlayer->isGrounded = false;
//    }
//
//    // Player Physics
//
//    pPlayer->velY += PLAYER_GRAVITY * dt;
//
//    pPlayer->x += pPlayer->velX * dt;
//    pPlayer->y += pPlayer->velY * dt;
//
//    // Collision (Visual Floor Match)
//
//    // Visual floor is at Y = -150.
//    // Player is size 50. Half-height is 25.
//    // Collision point = -150 + 25 = -125.0f
//
//    if (pPlayer->y < -125.0f)
//    {
//        pPlayer->y = -125.0f; // Player snaps to top of floor
//        pPlayer->velY = 0.0f; // Player stops falling
//        pPlayer->isGrounded = true;
//    }
//    else
//    {
//        pPlayer->isGrounded = false;
//    }
//}

void Player_Update(Player* pPlayer, float dt)
{
    // 1. Input & Movement (Keep your existing WASD logic)
    if (AEInputCheckCurr(AEVK_A) || AEInputCheckCurr(AEVK_LEFT))
        pPlayer->velX = -PLAYER_MOVE_SPEED;
    else if (AEInputCheckCurr(AEVK_D) || AEInputCheckCurr(AEVK_RIGHT))
        pPlayer->velX = PLAYER_MOVE_SPEED;
    else
        pPlayer->velX = 0.0f; // Basic friction

    // Jump
    if (pPlayer->isGrounded && AEInputCheckTriggered(AEVK_SPACE)) {
        pPlayer->velY = PLAYER_JUMP_FORCE;
        pPlayer->isGrounded = false;
    }

    // 2. Apply Gravity
    pPlayer->velY += PLAYER_GRAVITY * dt;

    // 3. Update Position
    pPlayer->x += pPlayer->velX * dt;
    pPlayer->y += pPlayer->velY * dt;

    // 4. PLATFORM COLLISION (The Fix)
    pPlayer->isGrounded = false; // Assume falling

    std::vector<GameObject>& platforms = GetPlatforms();

    for (auto& plat : platforms) {
        // Check AABB. Player is 50x50. Platform scaleX/scaleY needs to be converted to Width/Height
        // Note: In your Environment.cpp, scaleX acts as width.

        if (CheckAABB(pPlayer->x, pPlayer->y, PLAYER_SIZE, PLAYER_SIZE,
            plat.x, plat.y, plat.scaleX, plat.scaleY))
        {
            // Collision Detected!

            // Check if player is falling DOWN onto the platform
            // (pPlayer->y > plat.y) ensures we are above it
            if (pPlayer->velY < 0 && pPlayer->y > plat.y) {
                // Snap to top
                // Plat Y is center. Top is Y + Height/2. Player Y is center. Player Bottom is Y - Size/2.
                // New Player Y = Plat Y + PlatHeight/2 + PlayerHeight/2
                float newY = plat.y + (plat.scaleY / 2.0f) + (PLAYER_SIZE / 2.0f);

                pPlayer->y = newY;
                pPlayer->velY = 0;
                pPlayer->isGrounded = true;
            }
        }
    }

    // 5. HAZARD COLLISION
    std::vector<Meteor>& meteors = GetMeteors();
    for (auto& m : meteors) {
        if (m.active && CheckAABB(pPlayer->x, pPlayer->y, PLAYER_SIZE, PLAYER_SIZE,
            m.x, m.y, m.size, m.size))
        {
            // Player Hit!
            currentState = GameOver; // Switch state directly
        }
    }

    // 6. Death Pit (Falling off screen)
    if (pPlayer->y < -500.0f) {
        currentState = GameOver;
    }
}

void Player_Draw(Player* pPlayer)
{
    if (!pPlayer->pMesh) return;

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    AEGfxSetColorToMultiply(0.0f, 1.0f, 0.0f, 1.0f); // Green colour for player

    f32 m[3][3];
    m[0][0] = PLAYER_SIZE;  m[0][1] = 0.0f;  m[0][2] = pPlayer->x;
    m[1][0] = 0.0f;         m[1][1] = PLAYER_SIZE; m[1][2] = pPlayer->y;
    m[2][0] = 0.0f;         m[2][1] = 0.0f;  m[2][2] = 1.0f;

    AEGfxSetTransform(m);
    AEGfxMeshDraw(pPlayer->pMesh, AE_GFX_MDM_TRIANGLES);
}

void Player_Free(Player* pPlayer)
{
    if (pPlayer->pMesh)
    {
        AEGfxMeshFree(pPlayer->pMesh);
        pPlayer->pMesh = nullptr;
    }
}