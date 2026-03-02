#include "Player.hpp"
#include "Environment.hpp"
#include "Collision.hpp"
#include "Hazards.hpp"
#include "Main.hpp"  
#include "Levels.hpp"
#include <math.h> 

// Physics tuning variables
#define PLAYER_MAX_SPEED 300.0f
#define PLAYER_ACCEL     1500.0f
#define PLAYER_FRICTION  1000.0f
#define PLAYER_JUMP_FORCE 650.0f 
#define PLAYER_GRAVITY   -1500.0f
#define PLAYER_SIZE       50.0f

Player hamster;

void Player_Load(Player* pPlayer)
{
    // Generate the geometric shape for the character
    AEGfxMeshStart();
    AEGfxTriAdd(
        -0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 0.0f,
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 1.0f);
    AEGfxTriAdd(
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 1.0f);

    pPlayer->pMesh = AEGfxMeshEnd();
}

void Player_Init(Player* pPlayer, float startX, float startY)
{
    // Setup initial spawn values
    pPlayer->position.x = startX;
    pPlayer->position.y = startY;
    pPlayer->velocity.x = 0.0f;
    pPlayer->velocity.y = 0.0f;
    pPlayer->scale.x = PLAYER_SIZE;
    pPlayer->scale.y = PLAYER_SIZE;

    // Reset gameplay states
    pPlayer->isGrounded = 0;
    pPlayer->jumpsRemaining = 2;
    pPlayer->lives = 3;
    pPlayer->score = 0.0f;

    // Reset timers and buffs
    pPlayer->invincibilityTimer = 0.0f;
    pPlayer->coyoteTimer = 0.0f;
    pPlayer->jumpBufferTimer = 0.0f;
    pPlayer->helmetLives = 0;
    pPlayer->speedMultiplier = 1.0f;
}

void Player_Update(Player* pPlayer)
{
    float dt = g_dt;

    // Manage invincibility duration
    if (pPlayer->invincibilityTimer > 0.0f) {
        pPlayer->invincibilityTimer -= dt;
        if (pPlayer->invincibilityTimer < 0.0f) pPlayer->invincibilityTimer = 0.0f;
    }

    // Determine the top speed based on current power-ups
    float currentMaxSpeed = PLAYER_MAX_SPEED * pPlayer->speedMultiplier;

    // Evaluate directional input
    bool moveLeft = AEInputCheckCurr(AEVK_A) || AEInputCheckCurr(AEVK_LEFT);
    bool moveRight = AEInputCheckCurr(AEVK_D) || AEInputCheckCurr(AEVK_RIGHT);

    // Apply smooth acceleration and deceleration (friction)
    if (moveLeft) {
        pPlayer->velocity.x -= PLAYER_ACCEL * dt;
    }
    else if (moveRight) {
        pPlayer->velocity.x += PLAYER_ACCEL * dt;
    }
    else {
        // Apply friction when no movement keys are held
        if (pPlayer->velocity.x > 0.0f) {
            pPlayer->velocity.x -= PLAYER_FRICTION * dt;
            if (pPlayer->velocity.x < 0.0f) pPlayer->velocity.x = 0.0f;
        }
        else if (pPlayer->velocity.x < 0.0f) {
            pPlayer->velocity.x += PLAYER_FRICTION * dt;
            if (pPlayer->velocity.x > 0.0f) pPlayer->velocity.x = 0.0f;
        }
    }

    // Restrict horizontal velocity to the calculated max speed
    if (pPlayer->velocity.x > currentMaxSpeed) pPlayer->velocity.x = currentMaxSpeed;
    if (pPlayer->velocity.x < -currentMaxSpeed) pPlayer->velocity.x = -currentMaxSpeed;

    // Maintain Coyote Time window
    if (pPlayer->isGrounded) {
        pPlayer->coyoteTimer = 0.1f;
    }
    else {
        pPlayer->coyoteTimer -= dt;
    }

    // Detect fresh jump inputs reliably
    static bool wasSpaceHeld = false;
    bool isSpaceHeld = AEInputCheckCurr(AEVK_SPACE);

    if (isSpaceHeld && !wasSpaceHeld) {
        // Record the intent to jump
        pPlayer->jumpBufferTimer = 0.15f;
    }
    else {
        pPlayer->jumpBufferTimer -= dt;
    }
    wasSpaceHeld = isSpaceHeld;

    // Process jump execution
    if (pPlayer->jumpBufferTimer > 0.0f) {
        // Allow jump if within grace period OR if double jumps remain
        if (pPlayer->coyoteTimer > 0.0f || pPlayer->jumpsRemaining > 0) {

            pPlayer->velocity.y = PLAYER_JUMP_FORCE;

            // Deduct a jump charge only if triggered mid-air
            if (pPlayer->coyoteTimer <= 0.0f) {
                pPlayer->jumpsRemaining--;
            }

            // Clear timers upon successful jump
            pPlayer->jumpBufferTimer = 0.0f;
            pPlayer->coyoteTimer = 0.0f;
            pPlayer->isGrounded = 0;
        }
    }

    // Terminate upward momentum early if jump key is released
    if (!isSpaceHeld && pPlayer->velocity.y > 0.0f) {
        pPlayer->velocity.y *= 0.5f;
    }

    // Add gravitational pull
    pPlayer->velocity.y += PLAYER_GRAVITY * dt;

    // Integrate velocity into position
    pPlayer->position.x += pPlayer->velocity.x * dt;
    pPlayer->position.y += pPlayer->velocity.y * dt;

    // Reset grounded status before collision checks
    pPlayer->isGrounded = 0;

    // Construct bounding box for the character
    AABB playerAABB;
    playerAABB.min.x = pPlayer->position.x - (PLAYER_SIZE / 2.0f);
    playerAABB.max.x = pPlayer->position.x + (PLAYER_SIZE / 2.0f);
    playerAABB.min.y = pPlayer->position.y - (PLAYER_SIZE / 2.0f);
    playerAABB.max.y = pPlayer->position.y + (PLAYER_SIZE / 2.0f);

    // Evaluate environmental collisions
    for (int i = 0; i < GET_PLATFORM_INSTANCE_NUM; ++i)
    {
        if (Platforms[i].Current_State == 0) continue;

        AABB platAABB;
        platAABB.min.x = Platforms[i].position.x - (Platforms[i].scale.x / 2.0f);
        platAABB.max.x = Platforms[i].position.x + (Platforms[i].scale.x / 2.0f);
        platAABB.min.y = Platforms[i].position.y - (Platforms[i].scale.y / 2.0f);
        platAABB.max.y = Platforms[i].position.y + (Platforms[i].scale.y / 2.0f);

        if (CollisionIntersection_RectRect(playerAABB, platAABB))
        {
            // Calculate intersection depths on all sides
            float overlapLeft = playerAABB.max.x - platAABB.min.x;
            float overlapRight = platAABB.max.x - playerAABB.min.x;
            float overlapTop = playerAABB.max.y - platAABB.min.y;
            float overlapBottom = platAABB.max.y - playerAABB.min.y;

            // Identify the shallowest axis of penetration
            float minOverlap = overlapLeft;
            int resolveDirection = 0; // 0=Left, 1=Right, 2=Top, 3=Bottom

            if (overlapRight < minOverlap) { minOverlap = overlapRight; resolveDirection = 1; }
            if (overlapTop < minOverlap) { minOverlap = overlapTop; resolveDirection = 2; }
            if (overlapBottom < minOverlap) { minOverlap = overlapBottom; resolveDirection = 3; }

            // Push character out of geometry
            if (resolveDirection == 0) {
                pPlayer->position.x -= overlapLeft;
                pPlayer->velocity.x = 0;
            }
            else if (resolveDirection == 1) {
                pPlayer->position.x += overlapRight;
                pPlayer->velocity.x = 0;
            }
            else if (resolveDirection == 2) {
                pPlayer->position.y -= overlapTop;
                if (pPlayer->velocity.y > 0) pPlayer->velocity.y = 0;
            }
            else if (resolveDirection == 3) {
                // Ground landing verified
                pPlayer->position.y += overlapBottom;
                pPlayer->velocity.y = 0;
                pPlayer->isGrounded = 1;
                pPlayer->jumpsRemaining = 2;
            }

            // Recalculate AABB immediately after a push to prevent snagging on adjacent tiles
            playerAABB.min.x = pPlayer->position.x - (PLAYER_SIZE / 2.0f);
            playerAABB.max.x = pPlayer->position.x + (PLAYER_SIZE / 2.0f);
            playerAABB.min.y = pPlayer->position.y - (PLAYER_SIZE / 2.0f);
            playerAABB.max.y = pPlayer->position.y + (PLAYER_SIZE / 2.0f);
        }
    }

    // Trigger restart upon falling out of bounds
    if (pPlayer->position.y < -400.0f) {
        nextState = GS_RESTART;
    }
}

void Player_Draw(Player* pPlayer)
{
    if (!pPlayer->pMesh) return;

    // Create a blinking effect during invincibility frames
    if (pPlayer->invincibilityTimer > 0.0f) {
        int blinkCycle = (int)(pPlayer->invincibilityTimer * 15.0f);
        if (blinkCycle % 2 == 0) return;
    }

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);

    // Determine visual tint based on active power-ups
    if (pPlayer->helmetLives > 0 && pPlayer->speedMultiplier > 1.0f) {
        AEGfxSetColorToAdd(0.8f, 0.0f, 1.0f, 0.0f);
    }
    else if (pPlayer->helmetLives > 0) {
        AEGfxSetColorToAdd(0.8f, 0.7f, 0.0f, 0.0f);
    }
    else if (pPlayer->speedMultiplier > 1.0f) {
        AEGfxSetColorToAdd(0.0f, 0.5f, 1.0f, 0.0f);
    }
    else {
        AEGfxSetColorToAdd(0.0f, 1.0f, 0.0f, 1.0f);
    }

    // Apply transformations and render
    AEMtx33 scale, trans, result;
    AEMtx33Scale(&scale, PLAYER_SIZE, PLAYER_SIZE);
    AEMtx33Trans(&trans, pPlayer->position.x, pPlayer->position.y);
    AEMtx33Concat(&result, &trans, &scale);

    AEGfxSetTransform(result.m);
    AEGfxMeshDraw(pPlayer->pMesh, AE_GFX_MDM_TRIANGLES);
}

void Player_Free(Player* pPlayer)
{
    // Clean up GPU memory
    if (pPlayer->pMesh)
    {
        AEGfxMeshFree(pPlayer->pMesh);
        pPlayer->pMesh = 0;
    }
}