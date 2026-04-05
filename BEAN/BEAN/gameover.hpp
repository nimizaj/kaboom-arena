//Yun Xi, Nichelle
#pragma once

#include "AEEngine.h"

// Game Over Screen Lifecycle

// Handles the heavy lifting of loading assets into memory.
// It creates the rounded button meshes and initializes the fonts for the title, 
// buttons, and the high-score leaderboard.
void Gameover_Load();

// Resets the screen state when the player loses.
// Sets button coordinates, clears the player name input buffer, and 
// triggers the "Death" sound effect.
void Gameover_Init();

// Processes input for the Game Over screen.
// Manages the player name text entry logic and monitors the mouse for 
// clicks on the "Restart" or "Menu" buttons.
void Gameover_Update();

// Handles all visual rendering.
// Draws the moody tinted background, the pulsating "GAME OVER" title, 
// the interactive buttons with their bobbing animations, and the local leaderboard.
void Gameover_Draw();

// Handles per-frame cleanup if needed.
// Standard part of the Game State Manager (GSM) structure, though currently 
// lightweight for this specific state.
void Gameover_Free();

// Performs a clean shutdown of the Game Over state.
// Frees the allocated vertex meshes and destroys font pointers to prevent 
// memory leaks before the application closes.
void Gameover_Unload();