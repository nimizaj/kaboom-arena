//Afif, Yuan Ning, Yun Xi
#pragma once

#include "AEEngine.h"
#include "Collision.hpp"

// Player Data Structures

// A simple 2D vector struct to hold X and Y coordinates.
struct Vec2 { float x, y; };

// State Machine Enum
// Tracks the player's current behavior to determine which animations 
// and physics rules (like air control vs ground friction) to apply.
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
    // Core Physics & Transform
    Vec2 position;
    Vec2 velocity;
    Vec2 scale;
    int facingDirection;    // 1 for Right, -1 for Left (used to flip the sprite)

    // Debugging
    bool isFlying;          // Toggleable "No-Clip" mode for testing levels

    // --- Gameplay Stats ---
    PlayerState currentState;
    int lives;
    int isGrounded;         // 1 if touching a platform, 0 if in the air
    int jumpsRemaining;
    int maxAirJumps;        // Baseline is 1 (Double Jump), upgraded to 2 via Power-Ups
    int isSlamming;         // True during a fast-fall "Ground Slam" move
    float score;

    // Advanced Mobility Timers
    // These timers handle "Game Feel" mechanics like Coyote Time (jumping off ledges)
    // and Jump Buffering (pressing jump before hitting the ground).
    float invincibilityTimer;
    float coyoteTimer;
    float jumpBufferTimer;
    float dashTimer;
    float dashCooldown;
    float squashTimer;      // Visual "juice" timer for landing impacts
    float hitstunTimer;
    float slamJumpGraceTimer;

    // Double-Tap Timers
    float doubleTapLeft;
    float doubleTapRight;

    // Active Power-Ups
    int helmetLives;
    float speedMultiplier;

    // Checkpoint Respawn
    Vec2 respawnPosition;   // The world-space coordinate to return to after death
    int hasCheckpoint;
    int checkpointPhaseIsA; // Remembers if the map was in Phase A or B when saved

    // raphics & Textures
    AEGfxTexture* pTexture;
    AEGfxTexture* pTexWalk;
    AEGfxTexture* pTexStand;
    AEGfxTexture* pTexRun;
    AEGfxTexture* pTexHelmetRun;
    AEGfxTexture* pTexHelmetWalk;
    AEGfxTexture* pTexHelmetStand;
    AEGfxVertexList* pMeshWalk;
    AEGfxVertexList* pMeshStand;

    // Animation Data
    int currentFrame;
    int totalFrames;
    float frameTimer;
    float frameDuration;

    // Logic Control
    float footstepTimer;
    int justTookDamage;     // Flag used to trigger screenshake and UI flashes
    int wasGroundedLast;

    // Visual FX Tracking
    Vec2 ghostPositions[5]; // Stores historical positions for the dash "After-Image" trail
    int ghostIndex;
};

// Global reference to the main player character.
extern Player hamster;

// Player System Lifecycle

// Loads all character-related textures and generates the vertex meshes.
void Player_Load(Player* pPlayer);

// Resets the player's stats, position, and timers. 
// Called at the start of a level or upon a full restart.
void Player_Init(Player* pPlayer, float startX, float startY);

// The main logic hub: handles input, gravity, jumping, and state transitions.
void Player_Update(Player* pPlayer);

// Renders the player sprite with dynamic squash/stretch and dash trails.
void Player_Draw(Player* pPlayer);

// Frees the vertex meshes and unloads textures from memory.
void Player_Free(Player* pPlayer);

// Action & Utility Functions

// Decrements health and triggers the hurt state/invincibility period.
void Player_TakeDamage(Player* pPlayer, int damageAmount, float knockbackX);

// Handles the death sequence and moves the player back to their last checkpoint.
void Player_Die(Player* pPlayer);

// Resets jump counts and timers when the player successfully lands on a platform.
void Player_OnGrounded(Player* pPlayer);

// Generates an AABB hitbox based on the player's current position and scale.
AABB Player_GetAABB(const Player* pPlayer);

// Returns a coordinate slightly ahead of the player to guide the camera's focus.
Vec2 Player_GetCameraTarget(Player* pPlayer);