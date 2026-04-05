// path: BEAN/BEAN/GameConfig.hpp
#pragma once
#include "AETypes.h"

enum GameState
{
	GS_START,
	GS_MENU,
	GS_MODIFIERS,
	GS_PLAYING,
	GS_HOWTOPLAY,
	GS_CREDITS,
	GS_RESTART,
	GS_GAMEOVER,
	GS_SETTINGS,
	GS_QUIT
};

struct GameModifiers
{
	bool moonGravity;
	bool shadowHamster;
	bool fragile;
	bool slowMode;
	bool noDash;
	bool chonkMode;
	bool armageddon;
	bool itemDrought;
	bool heavyweight;
	f32 scoreMultiplier;
}; // <- this semicolon is required

extern GameModifiers activeMods;