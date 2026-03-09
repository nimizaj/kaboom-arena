#include "Player.hpp"
#include "Environment.hpp"
#include "Collision.hpp"
#include "Hazards.hpp"
#include "Main.hpp"  
#include "Levels.hpp"
#include "SFX.hpp"
#include <math.h> 

// --- Core Physics Settings ---    
// Tweak these values to perfect the platforming feel
#define PLAYER_MAX_SPEED   300.0f  // Standard horizontal speed cap
#define PLAYER_ACCEL       1500.0f // Initial burst of speed
#define PLAYER_FRICTION    1000.0f // Deceleration rate
#define PLAYER_JUMP_FORCE  650.0f  // Vertical leap power
#define PLAYER_GRAVITY    -1500.0f // Downward acceleration
#define PLAYER_SIZE        50.0f   // Base dimensions of the character
#define PLAYER_DASH_SPEED  1200.0f // Horizontal velocity during shift-dash
#define PLAYER_MAX_FALL   -2500.0f // Maximum downward speed to prevent clipping through floors

Player hamster;

void Player_Load(Player* pPlayer)
{
    // Construct the graphical representation of the player
    AEGfxMeshStart();

    // First Half (Bottom Left, Bottom Right, Top Left)
    AEGfxTriAdd(
        -0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 0.0f,
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 1.0f);

    // Second Half (Bottom Right, Top Right, Top Left)
    AEGfxTriAdd(
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 1.0f);

    pPlayer->pMesh = AEGfxMeshEnd();
}

void Player_Init(Player* pPlayer, float startX, float startY)
{
    // Wipe status trackers clean
    pPlayer->footstepTimer = 0.0f;
    pPlayer->justTookDamage = 0;
    pPlayer->wasGroundedLast = 1;

    // Establish spawn coordinates and dimensions
    pPlayer->position.x = startX;
    pPlayer->position.y = startY;
    pPlayer->velocity.x = 0.0f;
    pPlayer->velocity.y = 0.0f;
    pPlayer->scale.x = PLAYER_SIZE;
    pPlayer->scale.y = PLAYER_SIZE;

    // Look right by default
    pPlayer->facingDirection = 1;

    // Reset combat and movement counters
    pPlayer->isGrounded = 0;
    pPlayer->jumpsRemaining = 2;
    pPlayer->lives = 3;
    pPlayer->score = 0.0f;

    // Zero out all cooldowns
    pPlayer->invincibilityTimer = 0.0f;
    pPlayer->coyoteTimer = 0.0f;
    pPlayer->jumpBufferTimer = 0.0f;
    pPlayer->dashTimer = 0.0f;
    pPlayer->dashCooldown = 0.0f;
    pPlayer->squashTimer = 0.0f;
    pPlayer->doubleTapLeft = 0.0f;
    pPlayer->doubleTapRight = 0.0f;

    // Strip previous power-ups
    pPlayer->helmetLives = 0;
    pPlayer->speedMultiplier = 1.0f;
}

void Player_Update(Player* pPlayer)
{
    // --- Developer Tools: Free Cam Mode ---
    if (pPlayer->isFlying) {
        pPlayer->velocity.x = 0;
        pPlayer->velocity.y = 0;

        float flySpeed = 500.0f;

        // Omnidirectional movement bypassing physics
        if (AEInputCheckCurr(AEVK_A) || AEInputCheckCurr(AEVK_LEFT)) pPlayer->velocity.x = -flySpeed;
        if (AEInputCheckCurr(AEVK_D) || AEInputCheckCurr(AEVK_RIGHT)) pPlayer->velocity.x = flySpeed;
        if (AEInputCheckCurr(AEVK_W) || AEInputCheckCurr(AEVK_UP)) pPlayer->velocity.y = flySpeed;
        if (AEInputCheckCurr(AEVK_S) || AEInputCheckCurr(AEVK_DOWN)) pPlayer->velocity.y = -flySpeed;

        pPlayer->position.x += pPlayer->velocity.x * g_dt;
        pPlayer->position.y += pPlayer->velocity.y * g_dt;

        return; // Halt standard logic execution
    }

    float dt = g_dt;

    // --- Tick Down Active Cooldowns ---
    if (pPlayer->invincibilityTimer > 0.0f) pPlayer->invincibilityTimer -= dt;
    if (pPlayer->dashCooldown > 0.0f) pPlayer->dashCooldown -= dt;
    if (pPlayer->dashTimer > 0.0f) pPlayer->dashTimer -= dt;
    if (pPlayer->squashTimer > 0.0f) pPlayer->squashTimer -= dt;
    if (pPlayer->doubleTapLeft > 0.0f) pPlayer->doubleTapLeft -= dt;
    if (pPlayer->doubleTapRight > 0.0f) pPlayer->doubleTapRight -= dt;
    if (pPlayer->footstepTimer > 0.0f) pPlayer->footstepTimer -= dt;

    // --- Poll Movement Keys ---
    bool moveLeft = AEInputCheckCurr(AEVK_A) || AEInputCheckCurr(AEVK_LEFT);
    bool moveRight = AEInputCheckCurr(AEVK_D) || AEInputCheckCurr(AEVK_RIGHT);

    if (moveLeft) pPlayer->facingDirection = -1;
    if (moveRight) pPlayer->facingDirection = 1;

    // --- Evaluate Dash Triggers ---
    bool shouldDash = false;
    if (AEInputCheckTriggered(AEVK_LSHIFT)) shouldDash = true;

    if (AEInputCheckTriggered(AEVK_A) || AEInputCheckTriggered(AEVK_LEFT)) {
        if (pPlayer->doubleTapLeft > 0.0f) { shouldDash = true; pPlayer->facingDirection = -1; }
        else pPlayer->doubleTapLeft = 0.25f;
    }
    if (AEInputCheckTriggered(AEVK_D) || AEInputCheckTriggered(AEVK_RIGHT)) {
        if (pPlayer->doubleTapRight > 0.0f) { shouldDash = true; pPlayer->facingDirection = 1; }
        else pPlayer->doubleTapRight = 0.25f;
    }

    // Execute Dash if available
    if (shouldDash && pPlayer->dashCooldown <= 0.0f)
    {
        pPlayer->dashTimer = 0.15f;
        pPlayer->dashCooldown = 1.0f;
        pPlayer->squashTimer = 0.15f;
        SFX_Play(SFX_DASH);
    }

    // --- Core Kinematics ---
    if (pPlayer->dashTimer > 0.0f)
    {
        // Override standard velocity during dash frames
        pPlayer->velocity.x = PLAYER_DASH_SPEED * (float)pPlayer->facingDirection;
        pPlayer->velocity.y = 0.0f;
    }
    else
    {
        float currentMaxSpeed = PLAYER_MAX_SPEED * pPlayer->speedMultiplier;

        // Snappy horizontal control
        if (moveLeft) pPlayer->velocity.x = -currentMaxSpeed;
        else if (moveRight) pPlayer->velocity.x = currentMaxSpeed;
        else pPlayer->velocity.x = 0.0f;

        // Dynamic Gravity Application
        float gravityScale = 1.0f;
        if (pPlayer->velocity.y < 0.0f)
        {
            gravityScale = 2.0f; // Heavier feel on the descent
        }

        pPlayer->velocity.y += (PLAYER_GRAVITY * gravityScale) * dt;

        // --- Terminal Velocity Clamp ---
        if (pPlayer->velocity.y < PLAYER_MAX_FALL)
        {
            pPlayer->velocity.y = PLAYER_MAX_FALL;
        }

        // Trigger walking sound effects based on rhythm
        if (pPlayer->isGrounded && (moveLeft || moveRight)) {
            if (pPlayer->footstepTimer <= 0.0f) {
                SFX_Play(SFX_FOOTSTEPS, 0.4f);
                pPlayer->footstepTimer = 0.35f;
            }
        }
    }

    // --- Vertical Actions (Jumping & Pounding) ---
    // Slam downward if 'S' is pressed mid-air
    if (!pPlayer->isGrounded && (AEInputCheckTriggered(AEVK_S) || AEInputCheckTriggered(AEVK_DOWN)))
    {
        pPlayer->velocity.y = -2000.0f;
        pPlayer->dashTimer = 0.0f;
    }

    // Leniency timer for walking off edges
    if (pPlayer->isGrounded) pPlayer->coyoteTimer = 0.1f;
    else pPlayer->coyoteTimer -= dt;

    // Store early jump inputs
    static bool wasSpaceHeld = false;
    bool isSpaceHeld = AEInputCheckCurr(AEVK_SPACE);
    if (isSpaceHeld && !wasSpaceHeld) pPlayer->jumpBufferTimer = 0.15f;
    else pPlayer->jumpBufferTimer -= dt;
    wasSpaceHeld = isSpaceHeld;

    // Process Jump request
    if (pPlayer->jumpBufferTimer > 0.0f) {
        if (pPlayer->coyoteTimer > 0.0f || pPlayer->jumpsRemaining > 0) {
            pPlayer->velocity.y = PLAYER_JUMP_FORCE;
            if (pPlayer->coyoteTimer <= 0.0f) pPlayer->jumpsRemaining--;

            // Consume timers post-jump
            pPlayer->jumpBufferTimer = 0.0f;
            pPlayer->coyoteTimer = 0.0f;
            pPlayer->isGrounded = 0;
            pPlayer->dashTimer = 0.0f;
            SFX_Play(SFX_JUMP);
        }
    }

    // Cut upward momentum if key is released prematurely
    if (!isSpaceHeld && pPlayer->velocity.y > 0.0f) pPlayer->velocity.y *= 0.5f;

    // Integrate velocity into spatial position
    pPlayer->position.x += pPlayer->velocity.x * dt;
    pPlayer->position.y += pPlayer->velocity.y * dt;

    // --- Collision Verification ---
    int wasGroundedBeforeCollision = pPlayer->isGrounded;
    pPlayer->isGrounded = 0;

    // Generate Hitbox
    AABB playerAABB;
    playerAABB.min.x = pPlayer->position.x - (PLAYER_SIZE / 2.0f);
    playerAABB.max.x = pPlayer->position.x + (PLAYER_SIZE / 2.0f);
    playerAABB.min.y = pPlayer->position.y - (PLAYER_SIZE / 2.0f);
    playerAABB.max.y = pPlayer->position.y + (PLAYER_SIZE / 2.0f);

    // Evaluate against environment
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
            // Compute penetration depth
            float overlapLeft = playerAABB.max.x - platAABB.min.x;
            float overlapRight = platAABB.max.x - playerAABB.min.x;
            float overlapTop = playerAABB.max.y - platAABB.min.y;
            float overlapBottom = platAABB.max.y - playerAABB.min.y;

            // Find the path of least resistance
            float minOverlap = overlapLeft;
            int resolveDirection = 0;

            if (overlapRight < minOverlap) { minOverlap = overlapRight;  resolveDirection = 1; }
            if (overlapTop < minOverlap) { minOverlap = overlapTop;    resolveDirection = 2; }
            if (overlapBottom < minOverlap) { minOverlap = overlapBottom; resolveDirection = 3; }

            // Push the player out
            if (resolveDirection == 0) { pPlayer->position.x -= overlapLeft; pPlayer->velocity.x = 0; }
            else if (resolveDirection == 1) { pPlayer->position.x += overlapRight; pPlayer->velocity.x = 0; }
            else if (resolveDirection == 2) { pPlayer->position.y -= overlapTop; if (pPlayer->velocity.y > 0) pPlayer->velocity.y = 0; }
            else if (resolveDirection == 3) {
                pPlayer->position.y += overlapBottom;
                pPlayer->velocity.y = 0;
                pPlayer->isGrounded = 1;
                pPlayer->jumpsRemaining = 2;

                if (wasGroundedBeforeCollision == 0) SFX_Play(SFX_LAND, 0.7f);
            }

            // Keep AABB in sync for subsequent checks in the loop
            playerAABB.min.x = pPlayer->position.x - (PLAYER_SIZE / 2.0f);
            playerAABB.max.x = pPlayer->position.x + (PLAYER_SIZE / 2.0f);
            playerAABB.min.y = pPlayer->position.y - (PLAYER_SIZE / 2.0f);
            playerAABB.max.y = pPlayer->position.y + (PLAYER_SIZE / 2.0f);
        }
    }

    // Trigger visual squish upon landing
    if (wasGroundedBeforeCollision == 0 && pPlayer->isGrounded == 1) pPlayer->squashTimer = 0.15f;
}

void Player_Draw(Player* pPlayer)
{
    if (!pPlayer->pMesh) return;

    // I-frame stutter effect
    if (pPlayer->invincibilityTimer > 0.0f) {
        int blinkCycle = (int)(pPlayer->invincibilityTimer * 15.0f);
        if (blinkCycle % 2 == 0) return;
    }

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);

    // Apply active status color palettes
    if (pPlayer->helmetLives > 0 && pPlayer->speedMultiplier > 1.0f) AEGfxSetColorToAdd(0.8f, 0.0f, 1.0f, 0.0f);
    else if (pPlayer->helmetLives > 0) AEGfxSetColorToAdd(0.8f, 0.7f, 0.0f, 0.0f);
    else if (pPlayer->speedMultiplier > 1.0f) AEGfxSetColorToAdd(0.0f, 0.5f, 1.0f, 0.0f);
    else AEGfxSetColorToAdd(0.0f, 1.0f, 0.0f, 1.0f);

    float drawWidth = PLAYER_SIZE;
    float drawHeight = PLAYER_SIZE;

    // Procedural Animation Scaling
    if (pPlayer->squashTimer > 0.0f)
    {
        // Flatten geometry post-landing or during dash
        drawWidth = PLAYER_SIZE * 1.5f;
        drawHeight = PLAYER_SIZE * 0.6f;
    }
    else if (!pPlayer->isGrounded)
    {
        // Elongate geometry based on vertical momentum
        float stretchFactor = fabsf(pPlayer->velocity.y) * 0.015f;
        if (stretchFactor > 20.0f) stretchFactor = 20.0f;

        drawHeight = PLAYER_SIZE + stretchFactor;
        drawWidth = PLAYER_SIZE - (stretchFactor * 0.5f);
    }
    else
    {   
        // If not moving and grounded, apply a gentle sine wave to the height
        if (pPlayer->velocity.x == 0.0f)
        {
            // Use time multiplied by a speed factor
            static float idleTime = 0.0f;
            idleTime += g_dt;

            // Expand up to 4 pixels taller and shorter
            float breathOffset = sinf(idleTime * 5.0f) * 4.0f;
            drawHeight = PLAYER_SIZE + breathOffset;
        }
    }

    // Compute and execute final matrix transform
    AEMtx33 scale, trans, result;
    AEMtx33Scale(&scale, drawWidth, drawHeight);
    AEMtx33Trans(&trans, pPlayer->position.x, pPlayer->position.y);

    AEMtx33Concat(&result, &trans, &scale);
    AEGfxSetTransform(result.m);
    AEGfxMeshDraw(pPlayer->pMesh, AE_GFX_MDM_TRIANGLES);
}

void Player_Free(Player* pPlayer)
{
    // Detach mesh from VRAM
    if (pPlayer->pMesh)
    {
        AEGfxMeshFree(pPlayer->pMesh);
        pPlayer->pMesh = 0;
    }
}