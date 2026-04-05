//Nichelle
#pragma once

#include "AEEngine.h"

// Settings Screen Lifecycle

// Handles the initial loading of menu-specific UI assets.
// This triggers the creation of the slider track meshes and initializes 
// the fonts used for the "Volume" and "Display" labels.
void Settings_Load();

// Resets the UI state when the user enters the settings menu.
// Synchronizes the slider positions with the current global volume 
// variables and resets the "Back" button hover animation.
void Settings_Init();

// Processes input for the settings configuration.
// Manages the dragging logic for volume sliders and monitors for 
// clicks on the "Back" button to return to the previous state.
void Settings_Update();

// Renders the visual layout of the Settings menu.
// Draws the background tint, the labeled sliders for Master/BGM/SFX, 
// and the interactive "Back" button.
void Settings_Draw();

// Safely releases all resources used by the settings state.
// Frees the slider and button meshes and destroys font pointers 
// to ensure no memory leaks occur.
void Settings_Unload();