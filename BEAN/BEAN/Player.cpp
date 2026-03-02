#include "Player.hpp"
#include "Environment.hpp"
#include "Collision.hpp"
#include "Hazards.hpp"
#include "Main.hpp"  
#include "Levels.hpp"
#include "SFX.hpp"
#include <math.h> 

// --- Physics Tuning Constants ---
// Adjust these to change how the hamster feels (heavy vs floaty)
#define PLAYER_MAX_SPEED   300.0f  // The absolute fastest the player can run normally
#define PLAYER_ACCEL       1500.0f // How fast the player builds up speed from 0
#define PLAYER_FRICTION    1000.0f // How fast the player slides to a stop when keys are released
#define PLAYER_JUMP_FORCE  650.0f  // How high the player jumps
#define PLAYER_GRAVITY    -1500.0f // How strong the downward pull is
#define PLAYER_SIZE        50.0f   // The width/height of the player square
#define PLAYER_DASH_SPEED  1200.0f // How fast the dash shoots the player forward

Player hamster;

void Player_Load(Player* pPlayer)
{
    // Create a square mesh using two triangles.
    // 0xFFFFFFFF is the color White. We will tint this color dynamically in Player_Draw.
    AEGfxMeshStart();

    // Triangle 1 (Bottom Left, Bottom Right, Top Left)
    AEGfxTriAdd(
        -0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 0.0f,
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 1.0f);

    // Triangle 2 (Bottom Right, Top Right, Top Left)
    AEGfxTriAdd(
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 1.0f);

    pPlayer->pMesh = AEGfxMeshEnd();
}

void Player_Init(Player* pPlayer, float startX, float startY)
{
    // Reset internal behavior flags
    pPlayer->footstepTimer = 0.0f;
    pPlayer->justTookDamage = 0;
    pPlayer->wasGroundedLast = 1;

    // Set starting position and physical scale
    pPlayer->position.x = startX;
    pPlayer->position.y = startY;
    pPlayer->velocity.x = 0.0f;
    pPlayer->velocity.y = 0.0f;
    pPlayer->scale.x = PLAYER_SIZE;
    pPlayer->scale.y = PLAYER_SIZE;

    pPlayer->facingDirection = 1; // 1 for Right, -1 for Left

    // Reset gameplay stats
    pPlayer->isGrounded = 0;
    pPlayer->jumpsRemaining = 2; // Allows for double jumping
    pPlayer->lives = 3;
    pPlayer->score = 0.0f;

    // Reset all utility timers to 0
    pPlayer->invincibilityTimer = 0.0f;
    pPlayer->coyoteTimer = 0.0f;
    pPlayer->jumpBufferTimer = 0.0f;
    pPlayer->dashTimer = 0.0f;
    pPlayer->dashCooldown = 0.0f;
    pPlayer->squashTimer = 0.0f;
    pPlayer->doubleTapLeft = 0.0f;
    pPlayer->doubleTapRight = 0.0f;

    // Clear Power-up states
    pPlayer->helmetLives = 0;
    pPlayer->speedMultiplier = 1.0f;
}

void Player_Update(Player* pPlayer)
{
    float dt = g_dt; // Cache delta time from global

    // --- 1. Timer Countdown Logic ---
    if (pPlayer->invincibilityTimer > 0.0f) pPlayer->invincibilityTimer -= dt;
    if (pPlayer->dashCooldown > 0.0f) pPlayer->dashCooldown -= dt;
    if (pPlayer->dashTimer > 0.0f) pPlayer->dashTimer -= dt;
    if (pPlayer->squashTimer > 0.0f) pPlayer->squashTimer -= dt;
    if (pPlayer->doubleTapLeft > 0.0f) pPlayer->doubleTapLeft -= dt;
    if (pPlayer->doubleTapRight > 0.0f) pPlayer->doubleTapRight -= dt;
    if (pPlayer->footstepTimer > 0.0f) pPlayer->footstepTimer -= dt;

    // --- 2. Input Handling ---
    bool moveLeft = AEInputCheckCurr(AEVK_A) || AEInputCheckCurr(AEVK_LEFT);
    bool moveRight = AEInputCheckCurr(AEVK_D) || AEInputCheckCurr(AEVK_RIGHT);

    if (moveLeft) pPlayer->facingDirection = -1;
    if (moveRight) pPlayer->facingDirection = 1;

    // --- 3. Meteor Dash Logic (Double Tap or Shift) ---
    bool shouldDash = false;
    if (AEInputCheckTriggered(AEVK_LSHIFT)) shouldDash = true;

    // Check for double tap A/Left
    if (AEInputCheckTriggered(AEVK_A) || AEInputCheckTriggered(AEVK_LEFT)) {
        if (pPlayer->doubleTapLeft > 0.0f) { shouldDash = true; pPlayer->facingDirection = -1; }
        else pPlayer->doubleTapLeft = 0.25f;
    }
    // Check for double tap D/Right
    if (AEInputCheckTriggered(AEVK_D) || AEInputCheckTriggered(AEVK_RIGHT)) {
        if (pPlayer->doubleTapRight > 0.0f) { shouldDash = true; pPlayer->facingDirection = 1; }
        else pPlayer->doubleTapRight = 0.25f;
    }

    if (shouldDash && pPlayer->dashCooldown <= 0.0f)
    {
        pPlayer->dashTimer = 0.15f;
        pPlayer->dashCooldown = 1.0f;
        pPlayer->squashTimer = 0.15f;
        SFX_Play(SFX_DASH); // Play dash sound via manager
    }

    // --- 4. Physics Engine (Movement & Gravity) ---
    if (pPlayer->dashTimer > 0.0f)
    {
        // Ignore gravity and standard speed while dashing
        pPlayer->velocity.x = PLAYER_DASH_SPEED * (float)pPlayer->facingDirection;
        pPlayer->velocity.y = 0.0f;
    }
    else
    {
        float currentMaxSpeed = PLAYER_MAX_SPEED * pPlayer->speedMultiplier;

        // Horizontal Acceleration
        if (moveLeft) pPlayer->velocity.x -= PLAYER_ACCEL * dt;
        else if (moveRight) pPlayer->velocity.x += PLAYER_ACCEL * dt;
        else {
            // Friction (Apply only when no keys are pressed)
            if (pPlayer->velocity.x > 0.0f) {
                pPlayer->velocity.x -= PLAYER_FRICTION * dt;
                if (pPlayer->velocity.x < 0.0f) pPlayer->velocity.x = 0.0f;
            }
            else if (pPlayer->velocity.x < 0.0f) {
                pPlayer->velocity.x += PLAYER_FRICTION * dt;
                if (pPlayer->velocity.x > 0.0f) pPlayer->velocity.x = 0.0f;
            }
        }

        // Clamp speed so the player doesn't accelerate infinitely
        if (pPlayer->velocity.x > currentMaxSpeed) pPlayer->velocity.x = currentMaxSpeed;
        if (pPlayer->velocity.x < -currentMaxSpeed) pPlayer->velocity.x = -currentMaxSpeed;

        // Apply Gravity Constant
        pPlayer->velocity.y += PLAYER_GRAVITY * dt;

        // Footstep Audio Logic
        if (pPlayer->isGrounded && (moveLeft || moveRight)) {
            if (pPlayer->footstepTimer <= 0.0f) {
                SFX_Play(SFX_FOOTSTEPS, 0.4f);
                pPlayer->footstepTimer = 0.35f; // Rhythm of the hamster running
            }
        }
    }

    // --- 5. Jump & Ground Pound Logic ---
    // Ground Pound (Press S while in air)
    if (!pPlayer->isGrounded && (AEInputCheckTriggered(AEVK_S) || AEInputCheckTriggered(AEVK_DOWN)))
    {
        pPlayer->velocity.y = -2000.0f; // Rapid descent
        pPlayer->dashTimer = 0.0f;
    }

    // Coyote Time (Allows jumping slightly after walking off a ledge)
    if (pPlayer->isGrounded) pPlayer->coyoteTimer = 0.1f;
    else pPlayer->coyoteTimer -= dt;

    // Jump Buffering (Register a jump press slightly before hitting the ground)
    static bool wasSpaceHeld = false;
    bool isSpaceHeld = AEInputCheckCurr(AEVK_SPACE);
    if (isSpaceHeld && !wasSpaceHeld) pPlayer->jumpBufferTimer = 0.15f;
    else pPlayer->jumpBufferTimer -= dt;
    wasSpaceHeld = isSpaceHeld;

    if (pPlayer->jumpBufferTimer > 0.0f) {
        if (pPlayer->coyoteTimer > 0.0f || pPlayer->jumpsRemaining > 0) {
            pPlayer->velocity.y = PLAYER_JUMP_FORCE;
            if (pPlayer->coyoteTimer <= 0.0f) pPlayer->jumpsRemaining--;

            pPlayer->jumpBufferTimer = 0.0f;
            pPlayer->coyoteTimer = 0.0f;
            pPlayer->isGrounded = 0;
            pPlayer->dashTimer = 0.0f;
            SFX_Play(SFX_JUMP);
        }
    }

    // Variable Jump Height (Lower jump if space is released early)
    if (!isSpaceHeld && pPlayer->velocity.y > 0.0f) pPlayer->velocity.y *= 0.5f;

    // Apply Calculated Velocity to the actual Position
    pPlayer->position.x += pPlayer->velocity.x * dt;
    pPlayer->position.y += pPlayer->velocity.y * dt;

    // --- 6. Collision Resolution (AABB) ---
    int wasGroundedBeforeCollision = pPlayer->isGrounded;
    pPlayer->isGrounded = 0; // Assume in-air until proven otherwise by collision

    // Create current Player AABB
    AABB playerAABB;
    playerAABB.min.x = pPlayer->position.x - (PLAYER_SIZE / 2.0f);
    playerAABB.max.x = pPlayer->position.x + (PLAYER_SIZE / 2.0f);
    playerAABB.min.y = pPlayer->position.y - (PLAYER_SIZE / 2.0f);
    playerAABB.max.y = pPlayer->position.y + (PLAYER_SIZE / 2.0f);

    // Loop through all platforms in the environment
    for (int i = 0; i < GET_PLATFORM_INSTANCE_NUM; ++i)
    {
        if (Platforms[i].Current_State == 0) continue;

        AABB platAABB;
        platAABB.min.x = Platforms[i].position.x - (Platforms[i].scale.x / 2.0f);
        platAABB.max.x = Platforms[i].position.x + (Platforms[i].scale.x / 2.0f);
        platAABB.min.y = Platforms[i].position.y - (Platforms[i].scale.y / 2.0f);
        platAABB.max.y = Platforms[i].position.y + (Platforms[i].scale.y / 2.0f);

        // Check if Player Rect intersects with Platform Rect
        if (CollisionIntersection_RectRect(playerAABB, platAABB))
        {
            // Calculate overlap distances on all 4 sides
            float overlapLeft = playerAABB.max.x - platAABB.min.x;
            float overlapRight = platAABB.max.x - playerAABB.min.x;
            float overlapTop = playerAABB.max.y - platAABB.min.y;
            float overlapBottom = platAABB.max.y - playerAABB.min.y;

            // Determine the direction of the shallowest penetration
            float minOverlap = overlapLeft;
            int resolveDirection = 0; // 0:Left, 1:Right, 2:Top, 3:Bottom

            if (overlapRight < minOverlap) { minOverlap = overlapRight;  resolveDirection = 1; }
            if (overlapTop < minOverlap) { minOverlap = overlapTop;    resolveDirection = 2; }
            if (overlapBottom < minOverlap) { minOverlap = overlapBottom; resolveDirection = 3; }

            // Push the player out of the platform based on the shallowest side
            if (resolveDirection == 0) { pPlayer->position.x -= overlapLeft; pPlayer->velocity.x = 0; }
            else if (resolveDirection == 1) { pPlayer->position.x += overlapRight; pPlayer->velocity.x = 0; }
            else if (resolveDirection == 2) { pPlayer->position.y -= overlapTop; if (pPlayer->velocity.y > 0) pPlayer->velocity.y = 0; }
            else if (resolveDirection == 3) { // Landing on Top
                pPlayer->position.y += overlapBottom;
                pPlayer->velocity.y = 0;
                pPlayer->isGrounded = 1;
                pPlayer->jumpsRemaining = 2; // Reset jump counter

                if (wasGroundedBeforeCollision == 0) SFX_Play(SFX_LAND, 0.7f);
            }

            // Update Player AABB to new resolved position for the next platform check
            playerAABB.min.x = pPlayer->position.x - (PLAYER_SIZE / 2.0f);
            playerAABB.max.x = pPlayer->position.x + (PLAYER_SIZE / 2.0f);
            playerAABB.min.y = pPlayer->position.y - (PLAYER_SIZE / 2.0f);
            playerAABB.max.y = pPlayer->position.y + (PLAYER_SIZE / 2.0f);
        }
    }

    // Squash effect trigger
    if (wasGroundedBeforeCollision == 0 && pPlayer->isGrounded == 1) pPlayer->squashTimer = 0.15f;

    // Death / Kill Plane
    if (pPlayer->position.y < -400.0f) nextState = GS_RESTART;
}

void Player_Draw(Player* pPlayer)
{
    if (!pPlayer->pMesh) return;

    // --- 1. Visual Effects (Flicker) ---
    if (pPlayer->invincibilityTimer > 0.0f) {
        int blinkCycle = (int)(pPlayer->invincibilityTimer * 15.0f);
        if (blinkCycle % 2 == 0) return; // Skip frame to create blinking
    }

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);

    // --- 2. Color Tinting ---
    if (pPlayer->helmetLives > 0 && pPlayer->speedMultiplier > 1.0f) AEGfxSetColorToAdd(0.8f, 0.0f, 1.0f, 0.0f); // Purple
    else if (pPlayer->helmetLives > 0) AEGfxSetColorToAdd(0.8f, 0.7f, 0.0f, 0.0f); // Gold
    else if (pPlayer->speedMultiplier > 1.0f) AEGfxSetColorToAdd(0.0f, 0.5f, 1.0f, 0.0f); // Blue
    else AEGfxSetColorToAdd(0.0f, 1.0f, 0.0f, 1.0f); // Green (Default)

    // --- 3. Squash & Stretch Math ---
    float drawWidth = PLAYER_SIZE;
    float drawHeight = PLAYER_SIZE;

    if (pPlayer->squashTimer > 0.0f)
    {
        drawWidth = PLAYER_SIZE * 1.5f;   // Squish flat
        drawHeight = PLAYER_SIZE * 0.6f;
    }
    else if (!pPlayer->isGrounded)
    {
        // Stretch based on vertical speed
        float stretchFactor = fabsf(pPlayer->velocity.y) * 0.015f;
        if (stretchFactor > 20.0f) stretchFactor = 20.0f;

        drawHeight = PLAYER_SIZE + stretchFactor;
        drawWidth = PLAYER_SIZE - (stretchFactor * 0.5f);
    }

    // --- 4. Matrix Math ---
    AEMtx33 scale, trans, result;
    AEMtx33Scale(&scale, drawWidth, drawHeight);
    AEMtx33Trans(&trans, pPlayer->position.x, pPlayer->position.y);

    // Combine: Translate * Scale (Order matters!)
    AEMtx33Concat(&result, &trans, &scale);
    AEGfxSetTransform(result.m);
    AEGfxMeshDraw(pPlayer->pMesh, AE_GFX_MDM_TRIANGLES);
}

void Player_Free(Player* pPlayer)
{
    // Release Mesh to GPU
    if (pPlayer->pMesh)
    {
        AEGfxMeshFree(pPlayer->pMesh);
        pPlayer->pMesh = 0;
    }
}