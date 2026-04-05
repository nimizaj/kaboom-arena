//Afif,Yuan Ning
#pragma once

#include "AEEngine.h"

// Environment System Lifecycle

// Allocates memory for background and scenery assets.
// Loads background textures (such as space or sky) and creates 
// the large-scale meshes used for the scrolling parallax effects.
void Environment_Load();

// Sets initial positions for background elements.
// Resets parallax scroll offsets and establishes the starting 
// mood/tint of the environment.
void Environment_Init();

// Manages background logic and parallax scrolling.
// Updates positions of background layers based on camera movement 
// to create an illusion of depth and movement.
void Environment_Update();

// Renders the environmental background layers.
// Draws the static and scrolling backdrops before any gameplay 
// elements are drawn to ensure they appear in the far distance.
void Environment_Draw();

// Handles per-frame cleanup of environmental variables.
// Standard part of the GSM structure for resetting temporary 
// state data each frame.
void Environment_Free();

// Performs a clean shutdown of the environment subsystem.
// Unloads all large textures and frees the vertex meshes to 
// prevent memory leaks before exiting the application.
void Environment_Unload();