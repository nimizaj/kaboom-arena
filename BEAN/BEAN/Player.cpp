#include "Player.hpp"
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

void Player_Update(Player* pPlayer, float dt)
{
    // Inputs (WASD and Arrow Keys)

    // Move Left (A or Left Arrow Key)
    if (AEInputCheckCurr(AEVK_A) || AEInputCheckCurr(AEVK_LEFT))
        pPlayer->velX = -PLAYER_MOVE_SPEED;

    // Move Right (D or Right Arrow Key)
    else if (AEInputCheckCurr(AEVK_D) || AEInputCheckCurr(AEVK_RIGHT))
        pPlayer->velX = PLAYER_MOVE_SPEED;

    // Stop if no keys pressed
    else
        pPlayer->velX = 0.0f;

    // Jump (Space or W or Up Arrow Key) - Only if player is on the ground
    if (pPlayer->isGrounded &&
        (AEInputCheckTriggered(AEVK_SPACE) || AEInputCheckTriggered(AEVK_W) || AEInputCheckTriggered(AEVK_UP)))
    {
        pPlayer->velY = PLAYER_JUMP_FORCE;
        pPlayer->isGrounded = false;
    }

    // Player Physics

    pPlayer->velY += PLAYER_GRAVITY * dt;

    pPlayer->x += pPlayer->velX * dt;
    pPlayer->y += pPlayer->velY * dt;

    // Collision (Visual Floor Match)

    // Visual floor is at Y = -150.
    // Player is size 50. Half-height is 25.
    // Collision point = -150 + 25 = -125.0f

    if (pPlayer->y < -125.0f)
    {
        pPlayer->y = -125.0f; // Player snaps to top of floor
        pPlayer->velY = 0.0f; // Player stops falling
        pPlayer->isGrounded = true;
    }
    else
    {
        pPlayer->isGrounded = false;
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