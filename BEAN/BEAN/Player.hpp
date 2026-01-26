#pragma once

#include "AEEngine.h"

// Constants for fine tuning
const float PLAYER_GRAVITY = -1500.0f;
const float PLAYER_JUMP_FORCE = 600.0f;
const float PLAYER_MOVE_SPEED = 300.0f;
const float PLAYER_SIZE = 50.0f;

struct Player
{
    float x, y;
    float velX, velY;
    bool  isGrounded;
    AEGfxVertexList* pMesh;
};

// Functions for Player
void Player_Load(Player* pPlayer);
void Player_Init(Player* pPlayer, float startX, float startY);
void Player_Update(Player* pPlayer, float dt);
void Player_Draw(Player* pPlayer);
void Player_Free(Player* pPlayer);