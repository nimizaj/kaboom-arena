//Yun Xi, Yuan Ning
#pragma once

#include "AEEngine.h"
#include "Collision.hpp"
#include <vector>

// Map Structures

typedef struct Platform
{
    // Rendering and Physics
    AEVec2 position;
    AEVec2 scale;
    float rotation;
    int Current_State;  // 1 for Active, 0 for Inactive
    AEGfxTexture* pTex;
    u32 color;

    // Floor-Is-Lava Runtime State
    // These track how long a player has stood on a platform before it 
    // collapses and how long it takes to reappear.
    float standTimer;
    float respawnTimer;
    int isCollapsed;
    int isTimedPlatform; // If 0, the platform is permanent
} Platform;

// System Lifecycle

void ChunkMap_Load();

void ChunkMap_Init();

void ChunkMap_Update(float dt, float playerX);

void ChunkMap_Draw();

void ChunkMap_Unload();

// Data Accessors

// Returns a pointer to the internal array of active platforms for rendering or logic
const Platform* ChunkMap_GetPlatforms();

int ChunkMap_GetPlatformCount();

// populates a vector with AABB hitboxes that are within range of the player 
// to optimize collision detection.
void ChunkMap_GetCollisionRectsNear(const AABB& area, std::vector<AABB>& outRects);

// Query Functions

// Finds a valid coordinate on top of a random platform for spawning items or power-ups
bool ChunkMap_GetRandomSpawnPlatformPosition(float* outX, float* outY);

// Returns a random X-coordinate aligned with a map column for dropping hazards
bool ChunkMap_GetRandomHazardSpawnX(float* outX);

// Finds a safe starting position for the player when a level or checkpoint loads
bool ChunkMap_GetPlayerSpawnPosition(float* outX, float* outY);

// Phase Management

// Instantly swaps the map layout between Phase A and Phase B (used for debugging or respawns)
void ChunkMap_ForcePhase(bool usePhaseA);

bool ChunkMap_IsPhaseA();

// Returns true if the map is currently blinking/warning about an upcoming shift
bool ChunkMap_IsPhaseWarning();

// Returns true if the platforms are currently sliding/lerping between layouts
bool ChunkMap_IsPhaseTransition();

// Timing & Progress

float ChunkMap_GetPhaseTimer();

float ChunkMap_GetPhaseWarningTimeRemaining();

// Returns a value from 0.0 to 1.0 representing how far the lerp transition has progressed
float ChunkMap_GetPhaseTransitionProgress();