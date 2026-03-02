#include "Player.hpp"
#include "Environment.hpp"
#include "Collision.hpp"
#include "Hazards.hpp"
#include "Main.hpp"  
#include "Levels.hpp"
#include <math.h> 

// --- Physics Tuning Constants ---
#define PLAYER_MAX_SPEED  300.0f  // The absolute fastest the player can run normally
#define PLAYER_ACCEL      1500.0f // How fast the player builds up speed from 0
#define PLAYER_FRICTION   1000.0f // How fast the player slides to a stop when keys are released
#define PLAYER_JUMP_FORCE 650.0f  // How high the player jumps
#define PLAYER_GRAVITY   -1500.0f // How strong the downward pull is
#define PLAYER_SIZE       50.0f   // The width/height of the player square
#define PLAYER_DASH_SPEED 1200.0f // How fast the dash shoots the player forward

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
    // Set starting position, stop movement, set scale
    pPlayer->position.x = startX;
    pPlayer->position.y = startY;
    pPlayer->velocity.x = 0.0f;
    pPlayer->velocity.y = 0.0f;
    pPlayer->scale.x = PLAYER_SIZE;
    pPlayer->scale.y = PLAYER_SIZE;
    pPlayer->facingDirection = 1; // Default to facing right

    // Reset gameplay states for a fresh life
    pPlayer->isGrounded = 0;
    pPlayer->jumpsRemaining = 2; // Give back both double jumps
    pPlayer->lives = 3;
    pPlayer->score = 0.0f;

    // Reset timers to 0
    pPlayer->invincibilityTimer = 0.0f;
    pPlayer->coyoteTimer = 0.0f;
    pPlayer->jumpBufferTimer = 0.0f;
    pPlayer->dashTimer = 0.0f;
    pPlayer->dashCooldown = 0.0f;
    pPlayer->squashTimer = 0.0f;

    // Clear double tap tracking
    pPlayer->doubleTapLeft = 0.0f;
    pPlayer->doubleTapRight = 0.0f;

    // Reset Buffs
    pPlayer->helmetLives = 0;
    pPlayer->speedMultiplier = 1.0f;
}

void Player_Update(Player* pPlayer)
{
    float dt = g_dt; // Time passed since last frame

    // --- Update All Timers ---
    // Count down all active timers. Prevent them from going below 0.
    if (pPlayer->invincibilityTimer > 0.0f) pPlayer->invincibilityTimer -= dt;
    if (pPlayer->dashCooldown > 0.0f) pPlayer->dashCooldown -= dt;
    if (pPlayer->dashTimer > 0.0f) pPlayer->dashTimer -= dt;
    if (pPlayer->squashTimer > 0.0f) pPlayer->squashTimer -= dt;
    if (pPlayer->doubleTapLeft > 0.0f) pPlayer->doubleTapLeft -= dt;
    if (pPlayer->doubleTapRight > 0.0f) pPlayer->doubleTapRight -= dt;

    // --- Input Detection (Horizontal) ---
    bool moveLeft = AEInputCheckCurr(AEVK_A) || AEInputCheckCurr(AEVK_LEFT);
    bool moveRight = AEInputCheckCurr(AEVK_D) || AEInputCheckCurr(AEVK_RIGHT);

    // Update facing direction so the game knows which way to dash
    if (moveLeft) pPlayer->facingDirection = -1;
    if (moveRight) pPlayer->facingDirection = 1;

    // --- Meteor Dash Triggers (Shift OR Double-Tap) ---
    bool shouldDash = false;

    // Trigger A: Standard Shift Key
    if (AEInputCheckTriggered(AEVK_LSHIFT)) shouldDash = true;

    // Trigger B: Double-Tap Left
    if (AEInputCheckTriggered(AEVK_A) || AEInputCheckTriggered(AEVK_LEFT)) {
        if (pPlayer->doubleTapLeft > 0.0f) {
            // Window was open! Dash!
            shouldDash = true;
            pPlayer->facingDirection = -1;
        }
        else {
            // First tap: Open the listening window for 1/4 second
            pPlayer->doubleTapLeft = 0.25f;
        }
    }

    // Trigger C: Double-Tap Right
    if (AEInputCheckTriggered(AEVK_D) || AEInputCheckTriggered(AEVK_RIGHT)) {
        if (pPlayer->doubleTapRight > 0.0f) {
            shouldDash = true;
            pPlayer->facingDirection = 1;
        }
        else {
            pPlayer->doubleTapRight = 0.25f;
        }
    }

    // Activate the dash if triggered AND cooled down
    if (shouldDash && pPlayer->dashCooldown <= 0.0f)
    {
        pPlayer->dashTimer = 0.15f;    // Dash lasts 0.15 seconds
        pPlayer->dashCooldown = 1.0f;  // Cannot dash again for 1 second
        pPlayer->squashTimer = 0.15f;  // Add visual squash effect for the dash
    }

    // --- Movement Physics (Dash vs Normal) ---
    if (pPlayer->dashTimer > 0.0f)
    {
        // Dash State: Override normal physics. High speed, no gravity.
        pPlayer->velocity.x = PLAYER_DASH_SPEED * pPlayer->facingDirection;
        pPlayer->velocity.y = 0.0f; // Defy gravity while dashing
    }
    else
    {
        // Normal State: Acceleration, Friction, and Gravity
        float currentMaxSpeed = PLAYER_MAX_SPEED * pPlayer->speedMultiplier; // Factor in power-ups

        if (moveLeft) {
            pPlayer->velocity.x -= PLAYER_ACCEL * dt; // Speed up left
        }
        else if (moveRight) {
            pPlayer->velocity.x += PLAYER_ACCEL * dt; // Speed up right
        }
        else {
            // Apply Friction (Slide to a stop when no keys pressed)
            if (pPlayer->velocity.x > 0.0f) {
                pPlayer->velocity.x -= PLAYER_FRICTION * dt;
                if (pPlayer->velocity.x < 0.0f) pPlayer->velocity.x = 0.0f;
            }
            else if (pPlayer->velocity.x < 0.0f) {
                pPlayer->velocity.x += PLAYER_FRICTION * dt;
                if (pPlayer->velocity.x > 0.0f) pPlayer->velocity.x = 0.0f;
            }
        }

        // Apply Speed Cap
        if (pPlayer->velocity.x > currentMaxSpeed) pPlayer->velocity.x = currentMaxSpeed;
        if (pPlayer->velocity.x < -currentMaxSpeed) pPlayer->velocity.x = -currentMaxSpeed;

        // Apply Gravity
        pPlayer->velocity.y += PLAYER_GRAVITY * dt;
    }

    // --- Ground Pound ---
    // If in the air and player presses S or DOWN, shoot straight to the ground
    if (!pPlayer->isGrounded && (AEInputCheckTriggered(AEVK_S) || AEInputCheckTriggered(AEVK_DOWN)))
    {
        pPlayer->velocity.y = -2000.0f; // Extremely fast downward force
        pPlayer->dashTimer = 0.0f;      // Cancel a dash if we ground pound
    }

    // --- Jump Logic (Coyote Time & Buffering) ---
    // Coyote Time: Grace period to jump after falling off an edge
    if (pPlayer->isGrounded) pPlayer->coyoteTimer = 0.1f;
    else pPlayer->coyoteTimer -= dt;

    static bool wasSpaceHeld = false;
    bool isSpaceHeld = AEInputCheckCurr(AEVK_SPACE);

    // Jump Buffer: Remember if the player wanted to jump just before hitting the floor
    if (isSpaceHeld && !wasSpaceHeld) pPlayer->jumpBufferTimer = 0.15f;
    else pPlayer->jumpBufferTimer -= dt;
    wasSpaceHeld = isSpaceHeld;

    // Execute the jump
    if (pPlayer->jumpBufferTimer > 0.0f) {
        if (pPlayer->coyoteTimer > 0.0f || pPlayer->jumpsRemaining > 0) {
            pPlayer->velocity.y = PLAYER_JUMP_FORCE; // Apply upward force

            // If Coyote Time ran out, we jumped mid-air, so consume a double jump charge.
            if (pPlayer->coyoteTimer <= 0.0f) pPlayer->jumpsRemaining--;

            // Reset jump timers to prevent double-triggering
            pPlayer->jumpBufferTimer = 0.0f;
            pPlayer->coyoteTimer = 0.0f;
            pPlayer->isGrounded = 0;
            pPlayer->dashTimer = 0.0f; // Cancel dash if jumping
        }
    }

    // Variable Jump Height: If the player lets go of spacebar while still going UP, cut their speed in half.
    if (!isSpaceHeld && pPlayer->velocity.y > 0.0f) {
        pPlayer->velocity.y *= 0.5f;
    }

    // --- Apply Velocity To Position ---
    pPlayer->position.x += pPlayer->velocity.x * dt;
    pPlayer->position.y += pPlayer->velocity.y * dt;

    // --- 4-Way AABB Collision Resolution ---
    int wasGrounded = pPlayer->isGrounded; // Remember if we were on the floor last frame
    pPlayer->isGrounded = 0;               // Assume falling until collision proves otherwise

    // Create a bounding box (AABB) around the player's current position
    AABB playerAABB;
    playerAABB.min.x = pPlayer->position.x - (PLAYER_SIZE / 2.0f);
    playerAABB.max.x = pPlayer->position.x + (PLAYER_SIZE / 2.0f);
    playerAABB.min.y = pPlayer->position.y - (PLAYER_SIZE / 2.0f);
    playerAABB.max.y = pPlayer->position.y + (PLAYER_SIZE / 2.0f);

    for (int i = 0; i < GET_PLATFORM_INSTANCE_NUM; ++i)
    {
        if (Platforms[i].Current_State == 0) continue;

        // Create bounding box for platform
        AABB platAABB;
        platAABB.min.x = Platforms[i].position.x - (Platforms[i].scale.x / 2.0f);
        platAABB.max.x = Platforms[i].position.x + (Platforms[i].scale.x / 2.0f);
        platAABB.min.y = Platforms[i].position.y - (Platforms[i].scale.y / 2.0f);
        platAABB.max.y = Platforms[i].position.y + (Platforms[i].scale.y / 2.0f);

        // Check if player and platform overlap
        if (CollisionIntersection_RectRect(playerAABB, platAABB))
        {
            // Calculate exactly how deep the player is inside the platform from all 4 sides
            float overlapLeft = playerAABB.max.x - platAABB.min.x;
            float overlapRight = platAABB.max.x - playerAABB.min.x;
            float overlapTop = playerAABB.max.y - platAABB.min.y;
            float overlapBottom = platAABB.max.y - playerAABB.min.y;

            // Find the SMALLEST overlap (the shortest path to push the player out)
            float minOverlap = overlapLeft;
            int resolveDirection = 0; // 0=Left, 1=Right, 2=Top, 3=Bottom

            if (overlapRight < minOverlap) { minOverlap = overlapRight; resolveDirection = 1; }
            if (overlapTop < minOverlap) { minOverlap = overlapTop; resolveDirection = 2; }
            if (overlapBottom < minOverlap) { minOverlap = overlapBottom; resolveDirection = 3; }

            // Push character out of geometry
            if (resolveDirection == 0) {
                pPlayer->position.x -= overlapLeft; // Hit right wall
                pPlayer->velocity.x = 0;
            }
            else if (resolveDirection == 1) {
                pPlayer->position.x += overlapRight; // Hit left wall
                pPlayer->velocity.x = 0;
            }
            else if (resolveDirection == 2) {
                pPlayer->position.y -= overlapTop; // Hit ceiling
                if (pPlayer->velocity.y > 0) pPlayer->velocity.y = 0;
            }
            else if (resolveDirection == 3) {
                pPlayer->position.y += overlapBottom; // Landed on floor
                pPlayer->velocity.y = 0;
                pPlayer->isGrounded = 1;
                pPlayer->jumpsRemaining = 2; // Reload jumps
            }

            // Update player's bounding box immediately so we don't snag on adjacent tiles
            playerAABB.min.x = pPlayer->position.x - (PLAYER_SIZE / 2.0f);
            playerAABB.max.x = pPlayer->position.x + (PLAYER_SIZE / 2.0f);
            playerAABB.min.y = pPlayer->position.y - (PLAYER_SIZE / 2.0f);
            playerAABB.max.y = pPlayer->position.y + (PLAYER_SIZE / 2.0f);
        }
    }

    // --- Squash And Stretch Trigger ---
    // If we were falling last frame, but we are grounded NOW, trigger the landing bounce!
    if (wasGrounded == 0 && pPlayer->isGrounded == 1) {
        pPlayer->squashTimer = 0.15f;
    }

    // --- Lose Condition ---
    if (pPlayer->position.y < -400.0f) {
        nextState = GS_RESTART;
    }
}

void Player_Draw(Player* pPlayer)
{
    if (!pPlayer->pMesh) return;

    // --- Invincibility Blinking Effect ---
    // Multiply timer by 15. If the number is even, skip drawing. This creates a rapid flicker.
    if (pPlayer->invincibilityTimer > 0.0f) {
        int blinkCycle = (int)(pPlayer->invincibilityTimer * 15.0f);
        if (blinkCycle % 2 == 0) return;
    }

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);

    // --- Tint Colour Based On Powerups ---
    if (pPlayer->helmetLives > 0 && pPlayer->speedMultiplier > 1.0f) AEGfxSetColorToAdd(0.8f, 0.0f, 1.0f, 0.0f); // Purple
    else if (pPlayer->helmetLives > 0) AEGfxSetColorToAdd(0.8f, 0.7f, 0.0f, 0.0f); // Gold
    else if (pPlayer->speedMultiplier > 1.0f) AEGfxSetColorToAdd(0.0f, 0.5f, 1.0f, 0.0f); // Blue
    else AEGfxSetColorToAdd(0.0f, 1.0f, 0.0f, 1.0f); // Green (Default)

    // --- Squash And Stretch Math ---
    // Instead of always drawing a 50x50 square, dynamically change shape based on movement
    float drawWidth = PLAYER_SIZE;
    float drawHeight = PLAYER_SIZE;

    if (pPlayer->squashTimer > 0.0f)
    {
        // Landing Bounce (Squash flat like a pancake)
        drawWidth = PLAYER_SIZE * 1.5f;   // 50% wider
        drawHeight = PLAYER_SIZE * 0.6f;  // 40% shorter
    }
    else if (!pPlayer->isGrounded)
    {
        // Air Stretch (Stretch out based on how fast you are falling)
        float stretchFactor = abs(pPlayer->velocity.y) * 0.015f;
        if (stretchFactor > 20.0f) stretchFactor = 20.0f; // Cap stretch to prevent looking like spaghetti

        drawHeight = PLAYER_SIZE + stretchFactor;         // Taller
        drawWidth = PLAYER_SIZE - (stretchFactor * 0.5f); // Thinner
    }

    // --- Matrix Transformation ---
    AEMtx33 scale, trans, result;
    AEMtx33Scale(&scale, drawWidth, drawHeight); // Apply the dynamic width and height                 
    AEMtx33Trans(&trans, pPlayer->position.x, pPlayer->position.y); // Move to X/Y

    AEMtx33Concat(&result, &trans, &scale); // Combine (Scale first, then Translate)

    AEGfxSetTransform(result.m);
    AEGfxMeshDraw(pPlayer->pMesh, AE_GFX_MDM_TRIANGLES);
}

void Player_Free(Player* pPlayer)
{
    // Clean up GPU memory to prevent memory leaks when changing game states
    if (pPlayer->pMesh)
    {
        AEGfxMeshFree(pPlayer->pMesh);
        pPlayer->pMesh = 0;
    }
}