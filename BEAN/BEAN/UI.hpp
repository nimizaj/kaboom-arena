//Afif, Yun Xi, Yuan Ning, Nichelle
#pragma once

#include "AEEngine.h"
#include "Player.hpp"

// HUD & UI Lifecycle

// Handles the heavy lifting of loading UI assets.
// This triggers the creation of the heart sprite meshes and 
// initializes the TTF font resources for the HUD and debug overlay.
void UI_Load();

// Renders the entire heads-up display.
// Draws the player's life icons (UV-shifted hearts), the current score, 
// active phase warnings, and the real-time debug statistics.
void UI_Draw(Player* pPlayer, bool isDebugMode, bool isFlying, float timeScale, float meteorSpeed);

// Safely releases UI resources from memory.
// Destroys the font pointers and frees the vertex meshes to 
// prevent memory leaks during state transitions.
void UI_Unload();

// Floating Combat Text (FCT) System

// Spawns a non-intrusive text popup at a specific screen coordinate.
// Primarily used for "Life Gained," "Speed Up," or score milestones 
// directly over the player's head.
void UI_SpawnFloatingText(float screenX, float screenY, const char* text, float r, float g, float b);

// Manages the logic for active floating text.
// Handles the upward "drift" animation and calculates the alpha 
// transparency for a smooth fade-out effect over time.
void UI_UpdateFloatingTexts(float dt);