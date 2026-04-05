#pragma once
#include "AEEngine.h"
#include "Collision.hpp"

// A simple 2D vector struct to hold X and Y coordinates.
struct Vec2 { float x, y; };

// --- State Machine Enum ---
enum PlayerState {
    STATE_IDLE,
    STATE_RUNNING,
    STATE_JUMPING,
    STATE_FALLING,
    STATE_DASHING,
    STATE_HURT,
    STATE_DEAD
};

struct Player
{
    // --- Core Physics & Transform ---
    Vec2 position;          // Where the player is in the world
    Vec2 velocity;          // How fast the player is moving
    Vec2 scale;             // The size of the player (width and height)
    int facingDirection;    // 1 for right, -1 for left

    // --- Debugging ---
    bool isFlying;

    // --- Gameplay Stats ---
    PlayerState currentState;
    int lives;
    int isGrounded;
    int jumpsRemaining;     // Remaining air jumps right now
    int maxAirJumps;        // Base = 1 (double jump total), sneaker = 2 (triple jump total)
    int isSlamming;         // 1 while doing a ground slam until the next landing resolves
    float score;

    // --- Advanced Mobility Timers ---
    float invincibilityTimer;
    float coyoteTimer;
    float jumpBufferTimer;
    float dashTimer;
    float dashCooldown;
    float squashTimer;
    float hitstunTimer;
    float slamJumpGraceTimer;

    // Double-Tap Timers
    float doubleTapLeft;
    float doubleTapRight;

    // --- Active Power-Ups ---
    int helmetLives;        // 1 if wearing a helmet, 0 if not
    float speedMultiplier;  // 1.0 is normal speed

    // --- Checkpoint Respawn ---
    Vec2 respawnPosition;   // Last safe grounded checkpoint in world space
    int hasCheckpoint;      // 1 once a valid checkpoint has been recorded
    int checkpointPhaseIsA; // Phase state to restore on respawn

    // --- Graphics ---
    AEGfxTexture* pTexture;
    AEGfxTexture* pTexWalk;
    AEGfxTexture* pTexStand;
    AEGfxTexture* pTexRun;
    AEGfxTexture* pTexHelmetRun;
    AEGfxTexture* pTexHelmetWalk;
    AEGfxTexture* pTexHelmetStand;
    AEGfxVertexList* pMeshWalk;
    AEGfxVertexList* pMeshStand;

    // --- Animation Data ---
    int currentFrame;
    int totalFrames;
    float frameTimer;
    float frameDuration;

    // --- Audio Control ---
    float footstepTimer;
    int justTookDamage;     // Consumed by Level/UI code for hit-flash/screenshake
    int wasGroundedLast;

    // --- Visual FX Tracking ---
    Vec2 ghostPositions[5];
    int ghostIndex;
};

extern Player hamster;

// --- Lifecycle Functions ---
void Player_Load(Player* pPlayer);
void Player_Init(Player* pPlayer, float startX, float startY);
void Player_Update(Player* pPlayer);
void Player_Draw(Player* pPlayer);
void Player_Free(Player* pPlayer);

// --- Action / Utility Functions ---
void Player_TakeDamage(Player* pPlayer, int damageAmount, float knockbackX);
void Player_Die(Player* pPlayer);
void Player_OnGrounded(Player* pPlayer);
AABB Player_GetAABB(const Player* pPlayer);
Vec2 Player_GetCameraTarget(Player* pPlayer);
