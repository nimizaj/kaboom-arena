#pragma once
#include "AEEngine.h"

struct Vec2 { float x, y; };

struct Player
{
    // Core physical attributes
    Vec2 position;
    Vec2 velocity;
    Vec2 scale;

    // Status tracking
    int lives;
    int isGrounded;
    int jumpsRemaining;
    float score;

    // Advanced platformer mechanics timers
    float invincibilityTimer;
    float coyoteTimer;
    float jumpBufferTimer;

    // Active power-up states
    int helmetLives;
    float speedMultiplier;

    // Graphical representation
    AEGfxVertexList* pMesh;
};

extern Player hamster;

// Function prototypes for lifecycle management
void Player_Load(Player* pPlayer);
void Player_Init(Player* pPlayer, float startX, float startY);
void Player_Update(Player* pPlayer);
void Player_Draw(Player* pPlayer);
void Player_Free(Player* pPlayer);