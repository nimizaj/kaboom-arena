//Yun Xi
#pragma once

#include "AETypes.h"

// System States

// Defines all possible screens and runtime modes for the game engine's state machine.
enum GameState
{
	GS_START,      // Initial splash screen/logos
	GS_MENU,       // Main navigation hub
	GS_MODIFIERS,  // Character/Game rule selection screen
	GS_PLAYING,    // Main gameplay loop
	GS_HOWTOPLAY,  // Instructions and controls guide
	GS_CREDITS,    // Development team and attribution list
	GS_RESTART,    // Intermediary state to wipe and re-init the level
	GS_GAMEOVER,   // Result screen after losing all lives
	GS_SETTINGS,   // Volume and UI configuration
	GS_QUIT        // Trigger to safely shut down the engine
};

// Gameplay Modifiers

// A collection of toggleable flags that alter physics, player stats, or level rules.
struct GameModifiers
{
	bool moonGravity;    // Significantly reduces downward acceleration
	bool shadowHamster;  // Visual effect: hides the player's primary sprite
	bool fragile;        // Hardcore mode: player dies in one hit
	bool slowMode;       // Reduces player movement speed
	bool noDash;         // Disables the L-Shift dash ability
	bool chonkMode;      // Increases player sprite size and hitbox
	bool armageddon;     // Increases frequency/speed of environmental hazards
	bool itemDrought;    // Disables power-up spawns on platforms
	bool heavyweight;    // Reduces jump height/force
	f32 scoreMultiplier; // Passive bonus applied to the survival timer score
};

// Globally accessible instance of the current active game rules.
extern GameModifiers activeMods;