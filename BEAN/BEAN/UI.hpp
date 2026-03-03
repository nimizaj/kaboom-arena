#pragma once
#include "AEEngine.h"
#include "Player.hpp"

// ---------------------------------------------------------------------------
// Function: UI_Load
// Purpose:  Loads the font resource used for the HUD text.
//           Must be called once when the level loads.
// ---------------------------------------------------------------------------
void UI_Load();

// ---------------------------------------------------------------------------
// Function: UI_Draw
// Purpose:  Draws the "Lives: X" text and "Score: X" to the screen .
// Input:    lives - The current number of lives the player has.
//			 score - The player's score, proportional to survival time.
// ---------------------------------------------------------------------------
void UI_Draw(Player* pPlayer, bool isDebugMode, bool isFlying, float timeScale, float meteorSpeed);

// ---------------------------------------------------------------------------
// Function: UI_Unload
// Purpose:  Frees the font resource from memory.
//           Must be called when the level unloads.
// ---------------------------------------------------------------------------
void UI_Unload();