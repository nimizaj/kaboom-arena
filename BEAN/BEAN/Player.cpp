#include "Player.hpp"
#include "Environment.hpp"
#include "Collision.hpp"
#include "Hazards.hpp"
#include "GameConfig.hpp"  
#include "Levels.hpp"
#include "SFX.hpp"
#include <math.h> 

// ========================================================
//                 CORE PHYSICS SETTINGS
// ========================================================
#define PLAYER_MAX_SPEED   300.0f  
#define PLAYER_ACCEL       1500.0f 
#define PLAYER_FRICTION    1000.0f 
#define PLAYER_JUMP_FORCE  650.0f  
#define PLAYER_GRAVITY    -1500.0f 
#define PLAYER_SIZE        70.0f   
#define PLAYER_DASH_SPEED  1200.0f 
#define PLAYER_MAX_FALL   -2500.0f 
#define PLAYER_TERMINAL_VEL -1000.0f

Player hamster;

// ========================================================
//                 ANIMATION SETTINGS
// ========================================================
const int WALK_FRAMES = 6;     // Total frames in the sprite sheet
const float FRAME_TIME = 0.1f; // Seconds per frame of animation

// ========================================================
//                 LIFECYCLE FUNCTIONS
// ========================================================

void Player_Load(Player* pPlayer)
{
    float u = 0.5f;
    float v = 0.33f;

    // --- Create Walking/Running Mesh ---
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, v,
        0.5f, -0.5f, 0xFFFFFFFF, u, v,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, u, v,
        0.5f, 0.5f, 0xFFFFFFFF, u, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pPlayer->pMeshWalk = AEGfxMeshEnd();

    // --- Create Standing Idle Mesh ---
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f,
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pPlayer->pMeshStand = AEGfxMeshEnd();

    // --- Load Textures ---
    pPlayer->pTexWalk = AEGfxTextureLoad("Assets/walkright.png");
    pPlayer->pTexStand = AEGfxTextureLoad("Assets/stand.png");
    pPlayer->pTexRun = AEGfxTextureLoad("Assets/run.png");
    pPlayer->pTexHelmetWalk = AEGfxTextureLoad("Assets/helmetwalk.png");
    pPlayer->pTexHelmetRun = AEGfxTextureLoad("Assets/helmetrun.png");
}

void Player_Init(Player* pPlayer, float startX, float startY)
{
    // Reset core states
    pPlayer->position.x = startX;
    pPlayer->position.y = startY;
    pPlayer->velocity.x = 0.0f;
    pPlayer->velocity.y = 0.0f;
    pPlayer->scale.x = PLAYER_SIZE;
    pPlayer->scale.y = PLAYER_SIZE;

    pPlayer->facingDirection = 1;
    pPlayer->isGrounded = 0;

    // Base jump gives exactly 1 air jump (Double Jump total)
    pPlayer->jumpsRemaining = 1;

    pPlayer->score = 0.0f;

    // [MODIFIER: FRAGILE] Start with 1 life instead of 3
    pPlayer->lives = activeMods.fragile ? 1 : 3;

    // Reset all power-ups and timers
    pPlayer->helmetLives = 0;
    pPlayer->speedMultiplier = 1.0f;
    pPlayer->tripleJumpTimer = 0.0f; // Initialize new timer

    pPlayer->invincibilityTimer = 0.0f;
    pPlayer->coyoteTimer = 0.0f;
    pPlayer->jumpBufferTimer = 0.0f;
    pPlayer->dashTimer = 0.0f;
    pPlayer->dashCooldown = 0.0f;
    pPlayer->squashTimer = 0.0f;
    pPlayer->footstepTimer = 0.0f;
    pPlayer->doubleTapLeft = 0.0f;
    pPlayer->doubleTapRight = 0.0f;

    // Initialize Ghost Trail array to current position
    for (int i = 0; i < 5; i++) {
        pPlayer->ghostPositions[i] = pPlayer->position;
    }
}

void Player_Update(Player* pPlayer)
{
    // --- Debug Flying Mode ---
    if (pPlayer->isFlying) {
        pPlayer->velocity.x = 0;
        pPlayer->velocity.y = 0;
        float flySpeed = 500.0f;
        if (AEInputCheckCurr(AEVK_A) || AEInputCheckCurr(AEVK_LEFT)) pPlayer->velocity.x = -flySpeed;
        if (AEInputCheckCurr(AEVK_D) || AEInputCheckCurr(AEVK_RIGHT)) pPlayer->velocity.x = flySpeed;
        if (AEInputCheckCurr(AEVK_W) || AEInputCheckCurr(AEVK_UP)) pPlayer->velocity.y = flySpeed;
        if (AEInputCheckCurr(AEVK_S) || AEInputCheckCurr(AEVK_DOWN)) pPlayer->velocity.y = -flySpeed;
        pPlayer->position.x += pPlayer->velocity.x * g_dt;
        pPlayer->position.y += pPlayer->velocity.y * g_dt;
        return;
    }

    float dt = g_dt;

    // --- Tick Timers ---
    if (pPlayer->invincibilityTimer > 0.0f) pPlayer->invincibilityTimer -= dt;
    if (pPlayer->dashCooldown > 0.0f) pPlayer->dashCooldown -= dt;
    if (pPlayer->dashTimer > 0.0f) pPlayer->dashTimer -= dt;
    if (pPlayer->squashTimer > 0.0f) pPlayer->squashTimer -= dt;
    if (pPlayer->doubleTapLeft > 0.0f) pPlayer->doubleTapLeft -= dt;
    if (pPlayer->doubleTapRight > 0.0f) pPlayer->doubleTapRight -= dt;
    if (pPlayer->footstepTimer > 0.0f) pPlayer->footstepTimer -= dt;

    // --- NEW: Triple Jump Timer Tick ---
    if (pPlayer->tripleJumpTimer > 0.0f) {
        pPlayer->tripleJumpTimer -= dt;
        // If power-up expires mid-air, take away the extra air jump instantly!
        if (pPlayer->tripleJumpTimer <= 0.0f && pPlayer->jumpsRemaining > 1) {
            pPlayer->jumpsRemaining = 1;
        }
    }

    // --- Input Processing ---
    bool moveLeft = AEInputCheckCurr(AEVK_A) || AEInputCheckCurr(AEVK_LEFT);
    bool moveRight = AEInputCheckCurr(AEVK_D) || AEInputCheckCurr(AEVK_RIGHT);
    static bool wasSpaceHeld = false;
    bool isSpaceHeld = AEInputCheckCurr(AEVK_SPACE) || AEInputCheckCurr(AEVK_W) || AEInputCheckCurr(AEVK_UP);

    if (moveLeft) pPlayer->facingDirection = -1;
    if (moveRight) pPlayer->facingDirection = 1;

    // --- Dash Logic ---
    bool shouldDash = false;
    if (AEInputCheckTriggered(AEVK_LSHIFT)) shouldDash = true;

    // Double tap to dash
    if (AEInputCheckTriggered(AEVK_A) || AEInputCheckTriggered(AEVK_LEFT)) {
        if (pPlayer->doubleTapLeft > 0.0f) { shouldDash = true; pPlayer->facingDirection = -1; }
        else pPlayer->doubleTapLeft = 0.25f;
    }
    if (AEInputCheckTriggered(AEVK_D) || AEInputCheckTriggered(AEVK_RIGHT)) {
        if (pPlayer->doubleTapRight > 0.0f) { shouldDash = true; pPlayer->facingDirection = 1; }
        else pPlayer->doubleTapRight = 0.25f;
    }

    // [MODIFIER: NO DASH]
    if (activeMods.noDash) shouldDash = false;

    // Trigger Dash
    if (shouldDash && pPlayer->dashCooldown <= 0.0f)
    {
        pPlayer->dashTimer = 0.15f;
        pPlayer->dashCooldown = 1.0f;
        pPlayer->squashTimer = 0.15f;
        SFX_Play(SFX_DASH);

        // Snap all ghosts to current pos to prevent drawing lines across screen
        for (int i = 0; i < 5; i++) {
            pPlayer->ghostPositions[i] = pPlayer->position;
        }
    }

    // --- Movement Physics ---
    if (pPlayer->dashTimer > 0.0f)
    {
        pPlayer->velocity.x = PLAYER_DASH_SPEED * (float)pPlayer->facingDirection;
        pPlayer->velocity.y = 0.0f;

        // "Snake" shift the ghost positions down the line
        for (int i = 4; i > 0; i--) {
            pPlayer->ghostPositions[i] = pPlayer->ghostPositions[i - 1];
        }

        // Save current position slightly behind the actual player for the trail
        pPlayer->ghostPositions[0].x = pPlayer->position.x - (pPlayer->velocity.x * g_dt * 0.5f);
        pPlayer->ghostPositions[0].y = pPlayer->position.y;
    }
    else
    {
        float currentMaxSpeed = PLAYER_MAX_SPEED * pPlayer->speedMultiplier;

        // [MODIFIER: SLOW MODE]
        if (activeMods.slowMode) currentMaxSpeed *= 0.6f;

        if (moveLeft) pPlayer->velocity.x = -currentMaxSpeed;
        else if (moveRight) pPlayer->velocity.x = currentMaxSpeed;
        else pPlayer->velocity.x = 0.0f;

        // Apex Hover Integration (Float slightly at jump peak, fall heavy)
        float gravityScale = 1.0f;
        if (fabsf(pPlayer->velocity.y) < 150.0f && isSpaceHeld && !pPlayer->isGrounded) {
            gravityScale = 0.5f;
        }
        else if (pPlayer->velocity.y < 0.0f) {
            gravityScale = 2.0f;
        }

        // [MODIFIER: MOON GRAVITY]
        float currentGravity = PLAYER_GRAVITY;
        if (activeMods.moonGravity) currentGravity *= 0.4f;

        pPlayer->velocity.y += (currentGravity * gravityScale) * dt;

        // Terminal velocity check
        if (pPlayer->velocity.y < PLAYER_MAX_FALL) {
            pPlayer->velocity.y = PLAYER_MAX_FALL;
        }

        if (pPlayer->isGrounded && (moveLeft || moveRight)) {
            if (pPlayer->footstepTimer <= 0.0f) {
                SFX_Play(SFX_FOOTSTEPS, 0.4f);
                pPlayer->footstepTimer = 0.35f;
            }
        }
    }

    // Downward Slam
    if (!pPlayer->isGrounded && (AEInputCheckTriggered(AEVK_S) || AEInputCheckTriggered(AEVK_DOWN)))
    {
        pPlayer->velocity.y = -2200.0f;
        pPlayer->dashTimer = 0.0f;
    }

    // --- Jump & Coyote Time ---
    if (pPlayer->isGrounded) pPlayer->coyoteTimer = 0.1f;
    else pPlayer->coyoteTimer -= dt;

    if (isSpaceHeld && !wasSpaceHeld) pPlayer->jumpBufferTimer = 0.15f;
    else pPlayer->jumpBufferTimer -= dt;
    wasSpaceHeld = isSpaceHeld;

    if (pPlayer->jumpBufferTimer > 0.0f) {
        if (pPlayer->coyoteTimer > 0.0f || pPlayer->jumpsRemaining > 0) {

            float currentJump = PLAYER_JUMP_FORCE;
            // [MODIFIER: HEAVYWEIGHT]
            if (activeMods.heavyweight) currentJump *= 0.65f;

            pPlayer->velocity.y = currentJump;

            if (pPlayer->coyoteTimer <= 0.0f) pPlayer->jumpsRemaining--;

            pPlayer->jumpBufferTimer = 0.0f;
            pPlayer->coyoteTimer = 0.0f;
            pPlayer->isGrounded = 0;
            pPlayer->dashTimer = 0.0f;
            SFX_Play(SFX_JUMP);
        }
    }

    // Variable jump height (let go of space to cut jump short)
    if (!isSpaceHeld && pPlayer->velocity.y > 0.0f) pPlayer->velocity.y *= 0.5f;

    // Apply Velocity
    pPlayer->position.x += pPlayer->velocity.x * dt;
    pPlayer->position.y += pPlayer->velocity.y * dt;

    // ========================================================
    //                 COLLISION VERIFICATION
    // ========================================================
    int wasGroundedBeforeCollision = pPlayer->isGrounded;
    float preCollisionVY = pPlayer->velocity.y;
    pPlayer->isGrounded = 0;

    // [MODIFIER: CHONK MODE]
    float currentSize = PLAYER_SIZE;
    if (activeMods.chonkMode) currentSize *= 1.5f;

    // Build Player AABB
    AABB playerAABB;
    playerAABB.min.x = pPlayer->position.x - (currentSize / 2.0f);
    playerAABB.max.x = pPlayer->position.x + (currentSize / 2.0f);
    playerAABB.min.y = pPlayer->position.y - (currentSize / 2.0f);
    playerAABB.max.y = pPlayer->position.y + (currentSize / 2.0f);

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
            float overlapLeft = playerAABB.max.x - platAABB.min.x;
            float overlapRight = platAABB.max.x - playerAABB.min.x;
            float overlapTop = playerAABB.max.y - platAABB.min.y;
            float overlapBottom = platAABB.max.y - playerAABB.min.y;

            float minOverlap = overlapLeft;
            int resolveDirection = 0;

            if (overlapRight < minOverlap) { minOverlap = overlapRight;  resolveDirection = 1; }
            if (overlapTop < minOverlap) { minOverlap = overlapTop;    resolveDirection = 2; }
            if (overlapBottom < minOverlap) { minOverlap = overlapBottom; resolveDirection = 3; }

            // Resolve Path of Least Resistance
            if (resolveDirection == 0) { pPlayer->position.x -= overlapLeft; pPlayer->velocity.x = 0; }
            else if (resolveDirection == 1) { pPlayer->position.x += overlapRight; pPlayer->velocity.x = 0; }
            else if (resolveDirection == 2) {
                // Corner Cutting Leniency
                if (overlapLeft < 12.0f) pPlayer->position.x -= overlapLeft;
                else if (overlapRight < 12.0f) pPlayer->position.x += overlapRight;
                else {
                    pPlayer->position.y -= overlapTop;
                    if (pPlayer->velocity.y > 0) pPlayer->velocity.y = 0;
                }
            }
            else if (resolveDirection == 3) {
                pPlayer->position.y += overlapBottom;
                pPlayer->velocity.y = 0;
                pPlayer->isGrounded = 1;

                // --- UPDATED JUMP RESET LOGIC ---
                // If the power-up is active, you get 2 air jumps. Otherwise, just 1.
                pPlayer->jumpsRemaining = (pPlayer->tripleJumpTimer > 0.0f) ? 2 : 1;
            }

            // Re-sync AABB for the next platform check
            playerAABB.min.x = pPlayer->position.x - (currentSize / 2.0f);
            playerAABB.max.x = pPlayer->position.x + (currentSize / 2.0f);
            playerAABB.min.y = pPlayer->position.y - (currentSize / 2.0f);
            playerAABB.max.y = pPlayer->position.y + (currentSize / 2.0f);
        }
    }

    // --- Landing Juice ---
    if (wasGroundedBeforeCollision == 0 && pPlayer->isGrounded == 1)
    {
        if (preCollisionVY < -100.0f)
        {
            if (preCollisionVY < -2000.0f) {
                pPlayer->velocity.y = 800.0f;
                pPlayer->isGrounded = 0;
                pPlayer->squashTimer = 0.25f;
                SFX_Play(SFX_LAND, 1.0f);
            }
            else {
                pPlayer->squashTimer = 0.15f;
                SFX_Play(SFX_LAND, 0.7f);
            }
        }
    }

    // --- Animation State Progression ---
    if (fabsf(pPlayer->velocity.x) > 0.1f && pPlayer->isGrounded) {
        pPlayer->frameTimer += g_dt;
        if (pPlayer->frameTimer >= FRAME_TIME) {
            pPlayer->frameTimer = 0.0f;
            pPlayer->currentFrame = (pPlayer->currentFrame + 1) % WALK_FRAMES;
        }
    }
    else {
        pPlayer->currentFrame = 0;
    }
}

void Player_Draw(Player* pPlayer)
{
    if (!pPlayer->pMeshWalk || !pPlayer->pMeshStand) return;

    // ========================================================
    //             1. PROCEDURAL ANIMATION MATH
    // ========================================================
    float baseWidth = PLAYER_SIZE;
    float baseHeight = PLAYER_SIZE;

    // [MODIFIER: CHONK MODE]
    if (activeMods.chonkMode) {
        baseWidth *= 1.5f;
        baseHeight *= 1.5f;
    }

    if (pPlayer->squashTimer > 0.0f) {
        baseWidth *= 1.5f;
        baseHeight *= 0.6f;
    }
    else if (!pPlayer->isGrounded) {
        // Stretch based on momentum
        float stretchFactor = fabsf(pPlayer->velocity.y) * 0.015f;
        if (stretchFactor > 20.0f) stretchFactor = 20.0f;
        baseHeight += stretchFactor;
        baseWidth -= (stretchFactor * 0.5f);
    }
    else {
        // Trigonometry Idle Breathing 
        if (fabsf(pPlayer->velocity.x) < 0.1f) {
            static float idleTime = 0.0f;
            idleTime += g_dt;
            float breathOffset = sinf(idleTime * 5.0f) * 8.0f;
            baseHeight += breathOffset;
            baseWidth -= (breathOffset * 0.2f);
        }
    }

    // Apply Sprite Flipping (Left/Right)
    float drawWidth = baseWidth * (float)pPlayer->facingDirection;
    float drawHeight = baseHeight;

    // Plant the feet so vertical scaling pushes out of the top of the head
    float drawY = pPlayer->position.y;
    if (pPlayer->isGrounded) {
        float heightDifference = baseHeight - PLAYER_SIZE;
        if (activeMods.chonkMode) heightDifference = baseHeight - (PLAYER_SIZE * 1.5f);
        drawY += (heightDifference / 2.0f);
    }

    // ========================================================
    //             2. DETERMINE TEXTURE & MESH
    // ========================================================
    // We figure this out early so the Ghost Trails can use the exact same texture!
    bool isMoving = (fabsf(pPlayer->velocity.x) > 0.1f && pPlayer->isGrounded);
    AEGfxVertexList* currentMesh = nullptr;
    AEGfxTexture* activeTex = nullptr;
    float texU = 0.0f;
    float texV = 0.0f;

    if (isMoving) {
        currentMesh = pPlayer->pMeshWalk;
        if (pPlayer->helmetLives > 0) {
            if (pPlayer->tripleJumpTimer > 0.0f) activeTex = pPlayer->pTexHelmetRun;
            else activeTex = pPlayer->pTexHelmetWalk;
        }
        else {
            if (pPlayer->tripleJumpTimer > 0.0f) activeTex = pPlayer->pTexRun;
            else activeTex = pPlayer->pTexWalk;
        }

        int column = pPlayer->currentFrame % 2;
        int row = pPlayer->currentFrame / 2;
        texU = column * 0.5f;
        texV = row * 0.333f;
    }
    else {
        currentMesh = pPlayer->pMeshStand;
        activeTex = pPlayer->pTexStand;
        texU = 0.0f;
        texV = 0.0f;
    }

    // ========================================================
    //             3. DRAW EFFECTS (DUST)
    // ========================================================
    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    // Faked Particle Dust Effect on landing
    if (pPlayer->squashTimer > 0.0f && pPlayer->isGrounded) {
        AEGfxSetRenderMode(AE_GFX_RM_COLOR);
        float dustRatio = pPlayer->squashTimer / 0.15f;
        AEGfxSetColorToAdd(1.0f, 1.0f, 1.0f, dustRatio);
        AEMtx33 dustScale, dustTrans, dustResult;
        AEMtx33Scale(&dustScale, PLAYER_SIZE * 1.0f * (1.0f - dustRatio + 0.5f), PLAYER_SIZE * 0.1f);
        AEMtx33Trans(&dustTrans, pPlayer->position.x, pPlayer->position.y - (PLAYER_SIZE / 2.0f));
        AEMtx33Concat(&dustResult, &dustTrans, &dustScale);
        AEGfxSetTransform(dustResult.m);
        AEGfxMeshDraw(pPlayer->pMeshWalk, AE_GFX_MDM_TRIANGLES);
    }

    // ========================================================
    //             4. DRAW MIRAGE AFTERIMAGES (DASH)
    // ========================================================
    // Force the engine to draw textures, not solid colors!
    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f); // Clear the dust color
    AEGfxTextureSet(activeTex, texU, texV);     // Apply Hamster Texture

    if (pPlayer->dashTimer > 0.0f && activeMods.shadowHamster == 0) {
        for (int i = 0; i < 5; i++) {
            // Lower alpha for ghosts further back
            float fadeAlpha = 0.6f - (i * 0.1f);

            // Set transparency to make them look like ghosts!
            AEGfxSetTransparency(fadeAlpha);

            // Scale them down slightly as they trail off
            float trailScale = 1.0f - (i * 0.1f);

            AEMtx33 ghostScale, ghostTrans, ghostResult;
            AEMtx33Scale(&ghostScale, drawWidth * trailScale, drawHeight * trailScale);
            AEMtx33Trans(&ghostTrans, pPlayer->ghostPositions[i].x, pPlayer->ghostPositions[i].y);
            AEMtx33Concat(&ghostResult, &ghostTrans, &ghostScale);

            AEGfxSetTransform(ghostResult.m);
            AEGfxMeshDraw(currentMesh, AE_GFX_MDM_TRIANGLES);
        }
    }

    // ========================================================
    //             5. DRAW MAIN PLAYER SPRITE
    // ========================================================
    // Reset transparency to solid for the real hamster
    AEGfxSetTransparency(1.0f);
    AEGfxTextureSet(activeTex, texU, texV);

    // I-Frame Blinking
    bool skipDraw = false;
    if (pPlayer->invincibilityTimer > 0.0f) {
        int blinkCycle = (int)(pPlayer->invincibilityTimer * 15.0f);
        if (blinkCycle % 2 == 0) skipDraw = true;
    }

    if (activeMods.shadowHamster == 0 && !skipDraw) {
        AEMtx33 scale, trans, result;
        AEMtx33Scale(&scale, drawWidth, drawHeight);
        AEMtx33Trans(&trans, pPlayer->position.x, drawY);
        AEMtx33Concat(&result, &trans, &scale);
        AEGfxSetTransform(result.m);

        AEGfxMeshDraw(currentMesh, AE_GFX_MDM_TRIANGLES);
    }

    // ========================================================
    //             6. CLEANUP GRAPHICS STATE
    // ========================================================
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    AEGfxSetTransparency(1.0f);
}

// ========================================================
//                 UTILITY FUNCTIONS
// ========================================================

// Calculates the focal point for the camera to chase
Vec2 Player_GetCameraTarget(Player* pPlayer)
{
    Vec2 target = pPlayer->position;
    float lookAheadX = 150.0f;

    // Push camera further ahead during dash
    if (pPlayer->dashTimer > 0.0f) {
        lookAheadX = 350.0f;
    }

    target.x += lookAheadX * (float)pPlayer->facingDirection;
    return target;
}

// Memory Cleanup
void Player_Free(Player* pPlayer)
{
    if (!pPlayer) return;

    if (pPlayer->pMeshWalk) {
        AEGfxMeshFree(pPlayer->pMeshWalk);
        pPlayer->pMeshWalk = nullptr;
    }
    if (pPlayer->pMeshStand) {
        AEGfxMeshFree(pPlayer->pMeshStand);
        pPlayer->pMeshStand = nullptr;
    }
    if (pPlayer->pTexWalk) {
        AEGfxTextureUnload(pPlayer->pTexWalk);
        pPlayer->pTexWalk = nullptr;
    }
    if (pPlayer->pTexStand) {
        AEGfxTextureUnload(pPlayer->pTexStand);
        pPlayer->pTexStand = nullptr;
    }
    if (pPlayer->pTexHelmetWalk) {
        AEGfxTextureUnload(pPlayer->pTexHelmetWalk);
        pPlayer->pTexHelmetWalk = nullptr;
    }
    if (pPlayer->pTexHelmetRun) {
        AEGfxTextureUnload(pPlayer->pTexHelmetRun);
        pPlayer->pTexHelmetRun = nullptr;
    }
}