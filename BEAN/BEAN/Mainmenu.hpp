//Afif, Nichelle
#pragma once

// Main Menu Screen Lifecycle

// Handles the heavy lifting of loading UI assets into memory.
// This triggers the creation of the rounded button meshes and initializes 
// the specific fonts used for the game title and menu options.
void MainMenu_Load();

// Resets the menu state when the user enters the screen.
// Initializes the animation timers for the "Bobbing" effect and 
// sets the starting coordinates for the Play, Settings, and Quit buttons.
void MainMenu_Init();

// Processes input for the main menu navigation.
// Monitors the mouse cursor for hover highlights and detects clicks 
// to trigger state transitions (e.g., GS_MODIFIERS or GS_QUIT).
void MainMenu_Update();

// Renders the visual layout of the Main Menu.
// Draws the background tint, the game title logo, and the interactive 
// buttons with their respective text labels and hover animations.
void MainMenu_Draw();

// Performs per-frame cleanup of menu-specific variables.
// Part of the standard GSM structure used to reset temporary 
// state data before the next frame begins.
void MainMenu_Free();