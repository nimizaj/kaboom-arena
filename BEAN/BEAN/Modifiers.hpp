//Afif, Yuan Ning
#pragma once

// Game Modifiers Screen Lifecycle

// Handles the initial loading of modifier-specific assets.
// This triggers the creation of the checkbox meshes and initializes 
// the specific fonts used for the modifier labels and descriptions.
void Modifiers_Load();

// Resets the selection state when the user enters the screen.
// Ensures all modifier toggles match the current 'activeMods' global 
// and resets the hover/animation timers for the UI elements.
void Modifiers_Init();

// Processes input for the modifier selection hub.
// Monitors the mouse for clicks on various gameplay toggles (e.g., Moon Gravity, 
// Fragile Mode) and updates the 'activeMods' struct in real-time.
void Modifiers_Update();

// Renders the visual layout of the Modifiers menu.
// Draws the list of available game-altering rules, their current 
// enabled/disabled status, and the "Start Game" button at the bottom.
void Modifiers_Draw();

// Performs per-frame cleanup of modifier-specific variables.
// Standard part of the GSM structure used to reset temporary 
// state data before the next frame begins.
void Modifiers_Free();