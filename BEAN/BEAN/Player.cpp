//Afif, Yuan Ning, Yun Xi
#include "Player.hpp"
#include "ChunkMap.hpp"
#include "Hazards.hpp"
#include "GameConfig.hpp"
#include "Levels.hpp"
#include "Main.hpp"
#include "SFX.hpp"
#include "Camera.hpp"
#include <math.h>
#include <vector>

// Core Physics Settings
#define PLAYER_MAX_SPEED    300.0f
#define PLAYER_ACCEL        1500.0f
#define PLAYER_FRICTION     1000.0f
#define PLAYER_JUMP_FORCE   650.0f
#define PLAYER_GRAVITY     -1500.0f
#define PLAYER_SIZE         70.0f
#define PLAYER_DASH_SPEED   1200.0f
#define PLAYER_MAX_FALL    -2500.0f
#define PLAYER_TERMINAL_VEL -1000.0f

Player hamster;

// Animation Settings
const int WALK_FRAMES = 6;
const float FRAME_TIME = 0.1f;

// Internal Helpers
namespace
{
    void Player_SetCheckpoint(Player* pPlayer, float checkpointX, float checkpointY)
    {
        if (!pPlayer) return;

        pPlayer->respawnPosition.x = checkpointX;
        pPlayer->respawnPosition.y = checkpointY;
        pPlayer->hasCheckpoint = 1;
        pPlayer->checkpointPhaseIsA = ChunkMap_IsPhaseA() ? 1 : 0;
    }

    void Player_SaveCheckpointIfSafe(Player* pPlayer)
    {
        if (!pPlayer) return;

        // We only save checkpoints when the player is safely touching solid ground.
        // This prevents respawning in mid-air over a bottomless pit.
        if (!pPlayer->isGrounded) return;

        Player_SetCheckpoint(pPlayer, pPlayer->position.x, pPlayer->position.y);
    }
}

// Lifecycle Functions

void Player_Load(Player* pPlayer)
{
    float u = 0.5f;
    float v = 0.33f;

    // Create Walking/Running Mesh (Sprite Sheet setup)
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, v,
        0.5f, -0.5f, 0xFFFFFFFF, u, v,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, u, v,
        0.5f, 0.5f, 0xFFFFFFFF, u, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pPlayer->pMeshWalk = AEGfxMeshEnd();

    // Create Standing Idle Mesh (Static Image setup)
    AEGfxMeshStart();
    AEGfxTriAdd(-0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f,
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pPlayer->pMeshStand = AEGfxMeshEnd();

    pPlayer->pTexWalk = AEGfxTextureLoad("Assets/walkright.png");
    pPlayer->pTexStand = AEGfxTextureLoad("Assets/stand.png");
    pPlayer->pTexRun = AEGfxTextureLoad("Assets/run.png");
    pPlayer->pTexHelmetWalk = AEGfxTextureLoad("Assets/helmetwalk.png");
    pPlayer->pTexHelmetRun = AEGfxTextureLoad("Assets/helmetrun.png");
    pPlayer->pTexHelmetStand = AEGfxTextureLoad("Assets/standhelmet.png");
}

void Player_Init(Player* pPlayer, float startX, float startY)
{
    pPlayer->position.x = startX;
    pPlayer->position.y = startY;
    pPlayer->velocity.x = 0.0f;
    pPlayer->velocity.y = 0.0f;
    pPlayer->scale.x = PLAYER_SIZE;
    pPlayer->scale.y = PLAYER_SIZE;

    pPlayer->facingDirection = 1;
    pPlayer->isFlying = false;
    pPlayer->isGrounded = 0;
    pPlayer->currentState = STATE_IDLE;

    // Base design: one ground jump + one air jump = double jump total.
    pPlayer->maxAirJumps = 1;
    pPlayer->jumpsRemaining = pPlayer->maxAirJumps;
    pPlayer->isSlamming = 0;

    pPlayer->score = 0.0f;

    // Modifiers
    pPlayer->lives = activeMods.fragile ? 1 : 3;

    // Reset all power-ups and timers
    pPlayer->helmetLives = 0;
    pPlayer->speedMultiplier = 1.0f;

    pPlayer->invincibilityTimer = 0.0f;
    pPlayer->coyoteTimer = 0.0f;
    pPlayer->jumpBufferTimer = 0.0f;
    pPlayer->dashTimer = 0.0f;
    pPlayer->dashCooldown = 0.0f;
    pPlayer->squashTimer = 0.0f;
    pPlayer->hitstunTimer = 0.0f;
    pPlayer->slamJumpGraceTimer = 0.0f;
    pPlayer->footstepTimer = 0.0f;
    pPlayer->doubleTapLeft = 0.0f;
    pPlayer->doubleTapRight = 0.0f;

    pPlayer->currentFrame = 0;
    pPlayer->totalFrames = WALK_FRAMES;
    pPlayer->frameTimer = 0.0f;
    pPlayer->frameDuration = FRAME_TIME;

    pPlayer->justTookDamage = 0;
    pPlayer->wasGroundedLast = 0;
    pPlayer->ghostIndex = 0;

    pPlayer->respawnPosition.x = startX;
    pPlayer->respawnPosition.y = startY;
    pPlayer->hasCheckpoint = 0;
    pPlayer->checkpointPhaseIsA = ChunkMap_IsPhaseA() ? 1 : 0;
    Player_SetCheckpoint(pPlayer, startX, startY);

    for (int i = 0; i < 5; i++) {
        pPlayer->ghostPositions[i] = pPlayer->position;
    }
}

void Player_OnGrounded(Player* pPlayer)
{
    pPlayer->isGrounded = 1;
    pPlayer->jumpsRemaining = pPlayer->maxAirJumps;
    pPlayer->slamJumpGraceTimer = 0.0f;
}

AABB Player_GetAABB(const Player* pPlayer)
{
    float currentSize = PLAYER_SIZE;
    if (activeMods.chonkMode) {
        currentSize *= 1.5f;
    }

    AABB playerAABB;
    playerAABB.min.x = pPlayer->position.x - (currentSize / 2.0f);
    playerAABB.max.x = pPlayer->position.x + (currentSize / 2.0f);
    playerAABB.min.y = pPlayer->position.y - (currentSize / 2.0f);
    playerAABB.max.y = pPlayer->position.y + (currentSize / 2.0f);
    return playerAABB;
}

void Player_Update(Player* pPlayer)
{
    // Debug Flying Mode
    if (pPlayer->isFlying) {
        pPlayer->velocity.x = 0.0f;
        pPlayer->velocity.y = 0.0f;

        const float flySpeed = 500.0f;
        if (AEInputCheckCurr(AEVK_A) || AEInputCheckCurr(AEVK_LEFT))  pPlayer->velocity.x = -flySpeed;
        if (AEInputCheckCurr(AEVK_D) || AEInputCheckCurr(AEVK_RIGHT)) pPlayer->velocity.x = flySpeed;
        if (AEInputCheckCurr(AEVK_W) || AEInputCheckCurr(AEVK_UP))    pPlayer->velocity.y = flySpeed;
        if (AEInputCheckCurr(AEVK_S) || AEInputCheckCurr(AEVK_DOWN))  pPlayer->velocity.y = -flySpeed;

        pPlayer->position.x += pPlayer->velocity.x * g_dt;
        pPlayer->position.y += pPlayer->velocity.y * g_dt;
        return;
    }

    const float dt = g_dt;

    // Tick Timers
    if (pPlayer->invincibilityTimer > 0.0f) pPlayer->invincibilityTimer -= dt;
    if (pPlayer->dashCooldown > 0.0f)       pPlayer->dashCooldown -= dt;
    if (pPlayer->dashTimer > 0.0f)          pPlayer->dashTimer -= dt;
    if (pPlayer->squashTimer > 0.0f)        pPlayer->squashTimer -= dt;
    if (pPlayer->doubleTapLeft > 0.0f)      pPlayer->doubleTapLeft -= dt;
    if (pPlayer->doubleTapRight > 0.0f)     pPlayer->doubleTapRight -= dt;
    if (pPlayer->footstepTimer > 0.0f)      pPlayer->footstepTimer -= dt;
    if (pPlayer->slamJumpGraceTimer > 0.0f) pPlayer->slamJumpGraceTimer -= dt;

    // Input Processing
    const bool moveLeft = AEInputCheckCurr(AEVK_A) || AEInputCheckCurr(AEVK_LEFT);
    const bool moveRight = AEInputCheckCurr(AEVK_D) || AEInputCheckCurr(AEVK_RIGHT);

    // We track `wasSpaceHeld` to ensure the player must re-press jump rather than holding it down
    static bool wasSpaceHeld = false;
    const bool isSpaceHeld = AEInputCheckCurr(AEVK_SPACE) || AEInputCheckCurr(AEVK_W) || AEInputCheckCurr(AEVK_UP);

    if (moveLeft)  pPlayer->facingDirection = -1;
    if (moveRight) pPlayer->facingDirection = 1;

    // Dash Logic
    bool shouldDash = false;
    if (AEInputCheckTriggered(AEVK_LSHIFT)) shouldDash = true;

    // Double tap to dash detection
    if (AEInputCheckTriggered(AEVK_A) || AEInputCheckTriggered(AEVK_LEFT)) {
        if (pPlayer->doubleTapLeft > 0.0f) {
            shouldDash = true;
            pPlayer->facingDirection = -1;
        }
        else {
            pPlayer->doubleTapLeft = 0.25f; // User has 0.25s to tap again
        }
    }

    if (AEInputCheckTriggered(AEVK_D) || AEInputCheckTriggered(AEVK_RIGHT)) {
        if (pPlayer->doubleTapRight > 0.0f) {
            shouldDash = true;
            pPlayer->facingDirection = 1;
        }
        else {
            pPlayer->doubleTapRight = 0.25f;
        }
    }

    if (activeMods.noDash) shouldDash = false;

    // Trigger Dash
    if (shouldDash && pPlayer->dashCooldown <= 0.0f)
    {
        pPlayer->dashTimer = 0.15f;
        pPlayer->dashCooldown = 1.0f;
        pPlayer->squashTimer = 0.15f; // Adds a burst of speed visual juice
        SFX_Play(SFX_DASH);

        // Reset the visual ghost trail immediately to the starting point
        for (int i = 0; i < 5; i++) {
            pPlayer->ghostPositions[i] = pPlayer->position;
        }
    }

    // Movement Physics
    if (pPlayer->dashTimer > 0.0f)
    {
        // While dashing, ignore gravity and user input, lock horizontal speed
        pPlayer->velocity.x = PLAYER_DASH_SPEED * (float)pPlayer->facingDirection;
        pPlayer->velocity.y = 0.0f;

        // Shift ghost trail positions backwards
        for (int i = 4; i > 0; i--) {
            pPlayer->ghostPositions[i] = pPlayer->ghostPositions[i - 1];
        }
        pPlayer->ghostPositions[0].x = pPlayer->position.x - (pPlayer->velocity.x * g_dt * 0.5f);
        pPlayer->ghostPositions[0].y = pPlayer->position.y;
    }
    else
    {
        float currentMaxSpeed = PLAYER_MAX_SPEED * pPlayer->speedMultiplier;
        if (activeMods.slowMode) currentMaxSpeed *= 0.6f;

        if (moveLeft)       pPlayer->velocity.x = -currentMaxSpeed;
        else if (moveRight) pPlayer->velocity.x = currentMaxSpeed;
        else                pPlayer->velocity.x = 0.0f;

        // Gravity Scaling for better platforming feel
        float gravityScale = 1.0f;

        // Apex Hover: If moving slow vertically near the top of a jump, lower gravity to hang in air
        if (fabsf(pPlayer->velocity.y) < 150.0f && isSpaceHeld && !pPlayer->isGrounded) {
            gravityScale = 0.5f;
        }
        // Fall Faster: Gravity pulls harder when falling than when rising
        else if (pPlayer->velocity.y < 0.0f) {
            gravityScale = 2.0f;
        }

        float currentGravity = PLAYER_GRAVITY;
        if (activeMods.moonGravity) currentGravity *= 0.4f;

        pPlayer->velocity.y += (currentGravity * gravityScale) * dt;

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
        pPlayer->velocity.y = -2200.0f; // Instant fast-fall
        pPlayer->dashTimer = 0.0f; // Cancel horizontal dash if active
        pPlayer->isSlamming = 1;
    }

    // Jump Logic & Tolerances
    // Coyote Time: Let the player jump a few frames *after* walking off a ledge
    if (pPlayer->isGrounded) pPlayer->coyoteTimer = 0.1f;
    else                     pPlayer->coyoteTimer -= dt;

    // Jump Buffering: If they press jump a few frames *before* landing, execute it instantly on landing
    if (isSpaceHeld && !wasSpaceHeld) pPlayer->jumpBufferTimer = 0.15f;
    else                              pPlayer->jumpBufferTimer -= dt;

    wasSpaceHeld = isSpaceHeld;

    // Execute Jump
    if (pPlayer->jumpBufferTimer > 0.0f) {
        if (pPlayer->coyoteTimer > 0.0f || pPlayer->jumpsRemaining > 0) {

            float currentJump = PLAYER_JUMP_FORCE;
            if (activeMods.heavyweight) currentJump *= 0.65f;

            pPlayer->velocity.y = currentJump;

            const int usedSlamJumpGrace = (pPlayer->slamJumpGraceTimer > 0.0f);

            // Only consume an air jump if we aren't using Coyote Time or Slam Grace
            if (pPlayer->coyoteTimer <= 0.0f && !usedSlamJumpGrace) {
                pPlayer->jumpsRemaining--;
            }

            pPlayer->slamJumpGraceTimer = 0.0f;
            pPlayer->jumpBufferTimer = 0.0f;
            pPlayer->coyoteTimer = 0.0f;
            pPlayer->isGrounded = 0;
            pPlayer->dashTimer = 0.0f;
            SFX_Play(SFX_JUMP);
        }
    }

    // Variable jump height: releasing space early cuts upward velocity in half
    if (!isSpaceHeld && pPlayer->velocity.y > 0.0f) {
        pPlayer->velocity.y *= 0.5f;
    }

    // Apply velocity.
    pPlayer->position.x += pPlayer->velocity.x * dt;
    pPlayer->position.y += pPlayer->velocity.y * dt;

    // Collision Verification
    const int wasGroundedBeforeCollision = pPlayer->isGrounded;
    const float preCollisionVY = pPlayer->velocity.y;
    pPlayer->isGrounded = 0;

    AABB playerAABB = Player_GetAABB(pPlayer);
    std::vector<AABB> collisionRects;
    ChunkMap_GetCollisionRectsNear(playerAABB, collisionRects);

    for (size_t i = 0; i < collisionRects.size(); ++i)
    {
        const AABB& platAABB = collisionRects[i];

        if (CollisionIntersection_RectRect(playerAABB, platAABB))
        {
            const float overlapLeft = playerAABB.max.x - platAABB.min.x;
            const float overlapRight = platAABB.max.x - playerAABB.min.x;
            const float overlapTop = playerAABB.max.y - platAABB.min.y;
            const float overlapBottom = platAABB.max.y - playerAABB.min.y;

            // Find the axis of least penetration to resolve the collision smoothly
            float minOverlap = overlapLeft;
            int resolveDirection = 0;

            if (overlapRight < minOverlap) { minOverlap = overlapRight; resolveDirection = 1; }
            if (overlapTop < minOverlap) { minOverlap = overlapTop; resolveDirection = 2; }
            if (overlapBottom < minOverlap) { minOverlap = overlapBottom; resolveDirection = 3; }

            if (resolveDirection == 0) { // Resolve Left
                pPlayer->position.x -= overlapLeft;
                pPlayer->velocity.x = 0.0f;
            }
            else if (resolveDirection == 1) { // Resolve Right
                pPlayer->position.x += overlapRight;
                pPlayer->velocity.x = 0.0f;
            }
            else if (resolveDirection == 2) { // Resolve Top (Hit ceiling)
                // If clipping into a corner, prefer sliding sideways rather than bouncing down
                if (overlapLeft < 12.0f)       pPlayer->position.x -= overlapLeft;
                else if (overlapRight < 12.0f) pPlayer->position.x += overlapRight;
                else {
                    pPlayer->position.y -= overlapTop;
                    if (pPlayer->velocity.y > 0.0f) pPlayer->velocity.y = 0.0f;
                }
            }
            else if (resolveDirection == 3) { // Resolve Bottom (Landed on ground)
                pPlayer->position.y += overlapBottom;
                pPlayer->velocity.y = 0.0f;
                Player_OnGrounded(pPlayer);
            }

            // Must update AABB after every resolution so subsequent rect checks are accurate
            playerAABB = Player_GetAABB(pPlayer);
        }
    }

    // Landing Visual Juice
    if (wasGroundedBeforeCollision == 0 && pPlayer->isGrounded == 1)
    {
        const int landedFromSlam = pPlayer->isSlamming;

        // If we hit the ground fast enough, apply a visual squash
        if (preCollisionVY < -100.0f)
        {
            // If we hit the ground REALLY fast, bounce slightly
            if (preCollisionVY < -2000.0f) {
                pPlayer->velocity.y = 800.0f;
                pPlayer->isGrounded = 0;
                pPlayer->squashTimer = 0.25f;

                if (landedFromSlam) {
                    // Grace period so slamming into the ground still gives a jump opportunity
                    pPlayer->coyoteTimer = 0.18f;
                    pPlayer->slamJumpGraceTimer = 0.18f;
                }
            }
            else {
                pPlayer->squashTimer = 0.15f;
            }
        }

        if (landedFromSlam) {
            pPlayer->jumpsRemaining = pPlayer->maxAirJumps;
            pPlayer->isSlamming = 0;
        }
    }

    if (pPlayer->isGrounded) {
        Player_SaveCheckpointIfSafe(pPlayer);
    }

    // Animation State Progression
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

// Gameplay Interaction

void Player_TakeDamage(Player* pPlayer, int damageAmount, float knockbackX)
{
    (void)damageAmount;
    (void)knockbackX;

    if (pPlayer->invincibilityTimer > 0.0f)
        return;

    // The Helmet powerup acts as a 1-hit shield
    if (pPlayer->helmetLives > 0) {
        pPlayer->helmetLives--;
        pPlayer->invincibilityTimer = 1.0f;
        return;
    }

    Player_Die(pPlayer);
}

void Player_Die(Player* pPlayer)
{
    pPlayer->lives--;
    pPlayer->justTookDamage = 1;

    // If lives remain, trigger the checkpoint respawn flow
    if (pPlayer->lives > 0)
    {
        float respawnX = pPlayer->position.x;
        float respawnY = pPlayer->position.y;

        if (pPlayer->hasCheckpoint) {
            // Restore the map phase so platforms align with the checkpoint
            ChunkMap_ForcePhase(pPlayer->checkpointPhaseIsA != 0);
            respawnX = pPlayer->respawnPosition.x;
            respawnY = pPlayer->respawnPosition.y;
        }
        else if (!ChunkMap_GetPlayerSpawnPosition(&respawnX, &respawnY)) {
            // Absolute fallback if map generation fails completely
            respawnX = -200.0f;
            respawnY = 0.0f;
        }

        pPlayer->position.x = respawnX;
        pPlayer->position.y = respawnY;
        pPlayer->velocity.x = 0.0f;
        pPlayer->velocity.y = 0.0f;

        // Reset buffs on death
        pPlayer->speedMultiplier = 1.0f;
        pPlayer->helmetLives = 0;
        pPlayer->maxAirJumps = 1;
        pPlayer->jumpsRemaining = pPlayer->maxAirJumps;
        pPlayer->isSlamming = 0;

        // Reset state flags
        pPlayer->isGrounded = 0;
        pPlayer->coyoteTimer = 0.0f;
        pPlayer->jumpBufferTimer = 0.0f;
        pPlayer->dashTimer = 0.0f;
        pPlayer->dashCooldown = 0.0f;
        pPlayer->slamJumpGraceTimer = 0.0f;
        pPlayer->footstepTimer = 0.0f;

        // Give them a moment to breathe
        pPlayer->invincibilityTimer = 2.0f;

        Camera_SetPosition(respawnX, respawnY);
        Player_SetCheckpoint(pPlayer, respawnX, respawnY);
    }
    else
    {
        nextState = GS_GAMEOVER;
    }
}

// Rendering

void Player_Draw(Player* pPlayer)
{
    if (!pPlayer->pMeshWalk || !pPlayer->pMeshStand) return;

    float baseWidth = PLAYER_SIZE;
    float baseHeight = PLAYER_SIZE;

    if (activeMods.chonkMode) {
        baseWidth *= 1.5f;
        baseHeight *= 1.5f;
    }

    // Dynamic Squash and Stretch (Visual Juice)
    if (pPlayer->squashTimer > 0.0f) {
        baseWidth *= 1.5f;
        baseHeight *= 0.6f;
    }
    else if (!pPlayer->isGrounded) {
        // Stretch vertically depending on fall speed
        float stretchFactor = fabsf(pPlayer->velocity.y) * 0.015f;
        if (stretchFactor > 20.0f) stretchFactor = 20.0f;
        baseHeight += stretchFactor;
        baseWidth -= (stretchFactor * 0.5f);
    }
    else {
        // Idle breathing animation
        if (fabsf(pPlayer->velocity.x) < 0.1f) {
            static float idleTime = 0.0f;
            idleTime += g_dt;
            float breathOffset = sinf(idleTime * 5.0f) * 8.0f;
            baseHeight += breathOffset;
            baseWidth -= (breathOffset * 0.2f);
        }
    }

    float drawWidth = baseWidth * (float)pPlayer->facingDirection; // Negative width flips the sprite
    float drawHeight = baseHeight;

    float drawY = pPlayer->position.y;

    // When squashing/stretching, we must offset the Y position so the feet stay planted on the floor
    if (pPlayer->isGrounded) {
        float heightDifference = baseHeight - PLAYER_SIZE;
        if (activeMods.chonkMode) heightDifference = baseHeight - (PLAYER_SIZE * 1.5f);
        drawY += (heightDifference / 2.0f);
    }

    const bool isMoving = (fabsf(pPlayer->velocity.x) > 0.1f && pPlayer->isGrounded);
    AEGfxVertexList* currentMesh = nullptr;
    AEGfxTexture* activeTex = nullptr;
    float texU = 0.0f;
    float texV = 0.0f;

    // Sprite Sheet selection
    if (isMoving) {
        currentMesh = pPlayer->pMeshWalk;

        if (pPlayer->helmetLives > 0) {
            if (pPlayer->maxAirJumps > 1) activeTex = pPlayer->pTexHelmetRun;
            else                          activeTex = pPlayer->pTexHelmetWalk;
        }
        else {
            if (pPlayer->maxAirJumps > 1) activeTex = pPlayer->pTexRun;
            else                          activeTex = pPlayer->pTexWalk;
        }

        const int column = pPlayer->currentFrame % 2;
        const int row = pPlayer->currentFrame / 2;
        texU = column * 0.5f;
        texV = row * 0.333f;
    }
    else {
        currentMesh = pPlayer->pMeshStand;

        if (pPlayer->helmetLives > 0) {
            activeTex = pPlayer->pTexHelmetStand;
        }
        else {
            activeTex = pPlayer->pTexStand;
        }

        texU = 0.0f;
        texV = 0.0f;
    }

    AEGfxSetBlendMode(AE_GFX_BM_BLEND);

    // Draw little dust clouds while the squash timer is active (Dash or heavy landing)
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

    AEGfxSetRenderMode(AE_GFX_RM_TEXTURE);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    AEGfxTextureSet(activeTex, texU, texV);

    // Draw fading ghost trails during dash
    if (pPlayer->dashTimer > 0.0f && activeMods.shadowHamster == 0) {
        for (int i = 0; i < 5; i++) {
            const float fadeAlpha = 0.6f - (i * 0.1f);
            AEGfxSetTransparency(fadeAlpha);

            const float trailScale = 1.0f - (i * 0.1f);

            AEMtx33 ghostScale, ghostTrans, ghostResult;
            AEMtx33Scale(&ghostScale, drawWidth * trailScale, drawHeight * trailScale);
            AEMtx33Trans(&ghostTrans, pPlayer->ghostPositions[i].x, pPlayer->ghostPositions[i].y);
            AEMtx33Concat(&ghostResult, &ghostTrans, &ghostScale);

            AEGfxSetTransform(ghostResult.m);
            AEGfxMeshDraw(currentMesh, AE_GFX_MDM_TRIANGLES);
        }
    }

    AEGfxSetTransparency(1.0f);
    AEGfxTextureSet(activeTex, texU, texV);

    // Blinking effect for Invincibility Frames
    bool skipDraw = false;
    if (pPlayer->invincibilityTimer > 0.0f) {
        const int blinkCycle = (int)(pPlayer->invincibilityTimer * 15.0f);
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

    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);
    AEGfxSetTransparency(1.0f);
}

Vec2 Player_GetCameraTarget(Player* pPlayer)
{
    Vec2 target = pPlayer->position;

    // We want the camera to look slightly ahead of the hamster so the player can see what's coming
    float lookAheadX = 150.0f;
    if (pPlayer->dashTimer > 0.0f) {
        lookAheadX = 350.0f;
    }

    target.x += lookAheadX * (float)pPlayer->facingDirection;
    return target;
}

void Player_Free(Player* pPlayer)
{
    if (!pPlayer) return;

    if (pPlayer->pMeshWalk) { AEGfxMeshFree(pPlayer->pMeshWalk); pPlayer->pMeshWalk = nullptr; }
    if (pPlayer->pMeshStand) { AEGfxMeshFree(pPlayer->pMeshStand); pPlayer->pMeshStand = nullptr; }
    if (pPlayer->pTexWalk) { AEGfxTextureUnload(pPlayer->pTexWalk); pPlayer->pTexWalk = nullptr; }
    if (pPlayer->pTexStand) { AEGfxTextureUnload(pPlayer->pTexStand); pPlayer->pTexStand = nullptr; }
    if (pPlayer->pTexRun) { AEGfxTextureUnload(pPlayer->pTexRun); pPlayer->pTexRun = nullptr; }
    if (pPlayer->pTexHelmetWalk) { AEGfxTextureUnload(pPlayer->pTexHelmetWalk); pPlayer->pTexHelmetWalk = nullptr; }
    if (pPlayer->pTexHelmetRun) { AEGfxTextureUnload(pPlayer->pTexHelmetRun); pPlayer->pTexHelmetRun = nullptr; }
}