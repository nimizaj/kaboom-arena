#pragma once

extern enum GameState {
	Menu,
	Playing,
	HowToPlay,
	Settings,
	GameOver
};

extern GameState currentState;
extern int gGameRunning;