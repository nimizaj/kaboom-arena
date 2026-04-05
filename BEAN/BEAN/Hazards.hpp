//Afif, Yun Xi, Yuan Ning
#pragma once

#include "AEEngine.h"
#include "Collision.hpp"
#include <vector>

// Hazard Data Structures

// Represents a falling object that can damage the player.
// This supports multiple visual types (Meteors or Toilet Paper) 
// using the same physics logic.
struct Meteor
{
    float x;
    float y;
    float velocityY;
    float size;
    float speed;
    float flickerTimer; // Used for visual feedback when spawning
    bool active;

    // Hazard Type: 0 = Meteor (Standard), 1 = Toilet Paper (Special/Thematic)
    int type;
};

// Represents the "Warning" beam that appears on the ground/track
// before a hazard actually falls, giving the player time to react.
struct Telegraph
{
    float x;
    float timer;
    bool active;
};

// System Lifecycle

// Loads the hazard textures and creates the vertex meshes for 
// both the projectiles and the warning telegraphs.
void Hazard_Load();

// Resets the hazard manager. Clears all active projectiles 
// and resets the difficulty scaling to the baseline.
void Hazard_Init();

// Manages the spawning logic, gravity, and difficulty ramping.
// The longer the game runs, the faster and more frequent these become.
void Hazard_Update(float dt);

// Renders the active hazards and telegraphs.
void Hazard_Draw();

// Renders environmental effects (like screen darkening or heat haze) 
// relative to the player's current position.
void Hazard_DrawOverlay(float playerX, float playerY);

// Difficulty & Logic Management

// Returns the current falling speed (used by the UI to show difficulty).
float Hazard_GetMeteorSpeed();

// Resets the spawn rates and speeds (usually called on Level Restart).
void Hazard_ResetDifficulty();

// Power-up Hook: Instantly lowers the hazard speed back to the minimum.
void Hazard_ApplyHourglassReset();

// Interaction & Debugging

// Checks if the player's hitbox is overlapping with any active falling hazard.
bool Hazard_CheckPlayerCollision(const AABB& playerAABB);

// Populates a list of hitboxes for the debug renderer to draw red outlines.
void Hazard_GetDebugAABBs(std::vector<AABB>& outAABBs);

// Instantly removes all hazards from the screen (used for cheats or transitions).
void Hazard_ClearAll();

// Safely releases textures and meshes from memory.
void Hazard_Unload();

// Data Accessors

// Returns a reference to the internal list of all active/inactive meteors.
std::vector<Meteor>& GetMeteors();