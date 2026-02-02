#pragma once

// Game States
// We use "GS_" prefix to match the Levels.cpp code
enum GameState {
	GS_MENU,
	GS_PLAYING,   // The Game / Level 1
	HowToPlay,
	GS_RESTART,   // Logic to reset the level
	GS_GAMEOVER,
	Settings,
	GS_QUIT
};

// Globals
extern GameState currentState;	
extern GameState nextState;
extern float g_dt; // Global Delta Time