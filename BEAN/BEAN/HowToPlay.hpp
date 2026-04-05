//Yuan Ning, Nichelle
#pragma once

// How To Play Screen Lifecycle

// Handles the initial loading of instructional assets.
// This includes the control scheme diagrams, tutorial text fonts, 
// and the rounded button meshes for navigation.
void HowToPlay_Load();

// Processes input for the tutorial screen.
// Monitors for the "Back" button click or the "Escape" key 
// to return the player to the Main Menu.
void HowToPlay_Update();

// Renders the instructional layout.
// Draws the keyboard/mouse control guide, explains the "Phase Shift" 
// mechanic, and displays the interactive "Back" button.
void HowToPlay_Draw();

// Safely releases all resources used by the tutorial state.
// Frees the vertex meshes and destroys font pointers to 
// prevent memory leaks before exiting.
void HowToPlay_Unload();