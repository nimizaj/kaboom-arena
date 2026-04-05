//Afif, Yun Xi
#pragma once

// Start Screen (Splash) Lifecycle

// Handles the initial loading of the splash screen assets.
// This triggers the creation of the logo meshes and loads the 
// specific textures for the Studio and Engine branding.
void start_init();

// Processes the timing logic for the splash sequence.
// Monitors a countdown timer or a "Press Any Key" input to 
// automatically transition the engine to the Main Menu state.
void start_update();

// Renders the opening visual sequence.
// Draws the fading-in studio logo and any "Made with Alpha Engine" 
// credits before the game fully initializes.
void start_draw();