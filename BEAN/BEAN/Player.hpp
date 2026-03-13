#pragma once
#include "AEEngine.h"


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
    Vec2 position;      // Where the player is in the world
    Vec2 velocity;      // How fast the player is moving (X = left/right, Y = up/down)
    Vec2 scale;         // The size of the player (width and height)
    int facingDirection; // 1 for right, -1 for left (Used for the Dash mechanic)

    // --- Debugging ---
    bool isFlying;

    // --- Gameplay Stats ---
    PlayerState currentState; // Current state tracker
    int lives;          // How many times the player can die
    int isGrounded;     // 1 if touching the floor, 0 if in the air
    int jumpsRemaining; // Used for double jumping (2 = full, 1 = one jump left, 0 = empty)
    float score;        // Current player score

    // --- Advanced Mobility Timers ---
    float invincibilityTimer; // How long until the player can be hurt again
    float coyoteTimer;        // Grace period to jump AFTER walking off a ledge
    float jumpBufferTimer;    // Remembers a jump input if pressed just before hitting the ground
    float dashTimer;          // How long the current dash lasts
    float dashCooldown;       // How long until the player can dash again
    float squashTimer;        // How long the landing "squash" animation lasts
    float hitstunTimer;       // Freezes input during knockback

    // Double-Tap Timers
    float doubleTapLeft;      // Window to press 'A' or 'LEFT' a second time
    float doubleTapRight;     // Window to press 'D' or 'RIGHT' a second time

    // --- Active Power-Ups ---
    int helmetLives;          // 1 if wearing a helmet (extra hit), 0 if not
    float speedMultiplier;    // 1.0 is normal speed, 1.5 makes the player 50% faster

    // --- Graphics ---
    //AEGfxVertexList* pMesh;   // The geometric shape drawn by the GPU
    AEGfxTexture* pTexture;   // The image/spritesheet used for the player
    AEGfxTexture* pTexWalk;
    AEGfxTexture* pTexStand;
    AEGfxTexture* pTexRun;
    AEGfxTexture* pTexHelmetRun;
    AEGfxTexture* pTexHelmetWalk;
    AEGfxVertexList* pMeshWalk;      // Renamed or used for Walk
    AEGfxVertexList* pMeshStand; // New mesh for idle/standing

    // --- Animation Data ---
    int currentFrame;         // Current frame of the animation
    int totalFrames;          // Total frames in the current animation loop
    float frameTimer;         // Ticks up every frame
    float frameDuration;      // How long each frame stays on screen

    // --- Audio Control ---
    float footstepTimer;    // Cooldown so footsteps don't overlap every frame
    int justTookDamage;     // Flag (1 or 0) to trigger the hit sound once
    int wasGroundedLast;    // Stores previous frame state to detect landing

    // --- Visual FX Tracking ---
    Vec2 ghostPositions[5]; // Stores previous positions for dash trails
    int ghostIndex;         // Tracks which ghost we are updating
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
Vec2 Player_GetCameraTarget(Player* pPlayer);