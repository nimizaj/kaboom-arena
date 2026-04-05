//Yun Xi, Yuan Ning
#pragma once

// Level 1 (Main Gameplay) Lifecycle

// Allocates and loads all required game assets into memory.
// This triggers the Load functions for every sub-system: Player, ChunkMap, 
// Hazards, UI, Power-Ups, and Hamster Balls.
void Level1_Load();

// Initializes the gameplay state.
// Resets the score, determines the player's starting position based on the 
// generated map, and triggers the "Iris In" screen transition.
void Level1_Init();

// The core gameplay loop.
// Processes all physics, collisions, and logic for the world. 
// Handles time-scaling (slow-mo), debug inputs, and monitors the player's 
// life count for the Game Over transition.
void Level1_Update();

// Renders the entire game world in the correct depth order.
// Layers: Environment -> Map -> Hazards/Items -> Player -> UI -> Transitions.
// Also handles the drawing of debug hitboxes if enabled.
void Level1_Draw();

// Performs per-frame cleanup of level-specific variables.
// Standard part of the GSM structure for resetting temporary 
// state data before the next frame begins.
void Level1_Free();

// Safely releases all assets loaded in Level1_Load.
// Unloads textures and frees meshes for all sub-systems to ensure 
// a clean transition back to the Menu or for application shutdown.
void Level1_Unload();

// Win/Loss Condition Stubs

// Returns true if the player has lost all lives or fallen off the map.
bool IsGameOver();

// Returns true if the player has reached the end-goal (if applicable).
bool IsLevelWon();