//Afif, Yun Xi, Yuan Ning, Nichelle
#pragma once

#include "GameConfig.hpp"

// Global Game State Management

// Tracks the current active state of the engine (e.g., GS_MENU, GS_PLAYING).
// This is used by Update and Draw functions to determine which logic to execute.
extern GameState currentState;

// The target state the engine will switch to at the end of the current frame.
// Changing this value triggers the Unload/Load sequence for the next screen.
extern GameState nextState;

// Stores the state the player was in before entering a menu or pause screen.
// This allows the "Back" button or "Escape" key to return the user exactly where they were.
extern GameState prevState;

// Global Delta Time

// Represents the time (in seconds) elapsed since the last frame.
// This is critical for frame-rate independent physics, ensuring that 
// the hamster moves at the same speed regardless of the PC's performance.
extern float g_dt;