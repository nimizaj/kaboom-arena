//Yun Xi
#pragma once

#include "AEEngine.h"
#include <vector>

struct Player;

// Collectible Data Structures

// Represents an individual hamster ball collectible in the world.
struct HamsterBall
{
    float x;
    float y;
    float size;
    bool active; // If false, the ball is hidden and cannot be collected
};

// Data packet used to communicate collection details to other systems (e.g., UI or Score).
struct HamsterBallCollectEvent
{
    bool collected; // True if a collision occurred this frame
    float worldX;   // The X position where the collection happened (for particles/text)
    float worldY;   // The Y position where the collection happened
    int points;     // The score value assigned to this specific ball
};

// System Lifecycle

// Loads the hamster ball sprite texture and generates the square mesh used for rendering.
void HamsterBall_Load();

// Clears the active ball list and resets the collection memory. 
// Called when starting or restarting a level.
void HamsterBall_Init();

// Manages ball animations (hovering) and synchronizes ball positions with 
// the shifting platforms in the ChunkMap.
void HamsterBall_Update(float dt);

// Renders all active hamster balls to the screen with a bobbing sine-wave effect.
void HamsterBall_Draw();

// Interaction Logic

// Checks for collisions between the player and any active balls.
// If a ball is touched, it marks it as collected and populates the outEvent struct.
bool HamsterBall_HandlePlayerCollection(Player* pPlayer, HamsterBallCollectEvent* outEvent);

// Returns a reference to the internal list of all spawned hamster balls.
std::vector<HamsterBall>& GetHamsterBalls();

// Unloads the ball texture and frees the vertex mesh from memory to prevent leaks.
void HamsterBall_Unload();