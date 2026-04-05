//Afif, Yun Xi, Yuan Ning, Nichelle
#pragma once

#include "AEEngine.h"
#include <vector>

struct Player;

// Power-Up Data Structures

// Categorizes the different mechanical buffs available in the game.
enum PowerUpType
{
    PU_SNEAKER = 0, // Movement: Unlocks triple jump
    PU_HELMET,      // Defense: Grants a one-hit shield
    PU_HOURGLASS    // Utility: Resets hazard difficulty/speed
};

// Represents an individual collectible item in the world.
struct PowerUp
{
    PowerUpType type;
    float x;
    float y;
    float size;
    bool active; // If false, the item is removed from the game world
};

// Data packet sent to the Level and UI systems when a pickup occurs.
struct PowerUpCollectEvent
{
    bool collected;   // True if the player touched the item this frame
    PowerUpType type; // Which item was picked up
    float worldX;     // Coordinates for spawning floating text or particles
    float worldY;
};

// System Lifecycle

// Loads all power-up textures (shoes, shields, hourglasses) and 
// initializes the vertex meshes for rendering.
void PowerUp_Load();

// Clears the active item list and resets the spawn timers.
// Called when starting a new level or resetting after a Game Over.
void PowerUp_Init();

// Manually forces a power-up to appear at a specific coordinate.
// Primarily used for debug commands or scripted events.
void PowerUp_Spawn(float x, float y, PowerUpType type);

// Handles the procedural spawning logic, spawn timers, and 
// hovering animations (sine-wave bobbing).
void PowerUp_Update(float dt);

// Renders all active power-ups with their respective textures 
// and visual effects.
void PowerUp_Draw();

// Interaction Logic

// Checks for collisions between the player's AABB and all active power-ups.
// If a collision is found, it applies the buff and populates the outEvent struct.
bool PowerUp_HandlePlayerCollection(Player* pPlayer, PowerUpCollectEvent* outEvent);

// Returns a reference to the internal list of all currently spawned power-ups.
std::vector<PowerUp>& GetPowerUps();

// Safely unloads textures and frees meshes from memory to prevent leaks.
void PowerUp_Unload();