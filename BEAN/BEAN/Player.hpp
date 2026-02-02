#pragma once
#include "AEEngine.h" // Required for AEVec2 and AEGfxVertexList

struct Player
{
    // Physics & Transform
    AEVec2 position;
    AEVec2 velocity;
    AEVec2 scale;
    float direction; // 1.0f = Right, -1.0f = Left

    // Logic State
    int isGrounded;  // 1 = Can Jump, 0 = In Air

    int jumpsRemaining; //Tracks if we can double jump

    // Rendering
    AEGfxVertexList* pMesh; 
    u32 color;              // Optional, for tinting
};

// Function Declarations
void Player_Load(Player* pPlayer);

// Updated to match your .cpp (usually needs start positions)
void Player_Init(Player* pPlayer, float startX, float startY);

void Player_Update(Player* pPlayer);
void Player_Draw(Player* pPlayer);
void Player_Free(Player* pPlayer);