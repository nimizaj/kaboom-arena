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
// Purpose:  Draws the "Lives: X" text and "Score: X" to the screen.
// ---------------------------------------------------------------------------
void UI_Draw(Player* pPlayer, bool isDebugMode, bool isFlying, float timeScale, float meteorSpeed);

// ---------------------------------------------------------------------------
// Function: UI_Unload
// Purpose:  Frees the font resource from memory.
// ---------------------------------------------------------------------------
void UI_Unload();

// ===========================================================================
// NEW: FLOATING TEXT SYSTEM
// ===========================================================================

// ---------------------------------------------------------------------------
// Function: UI_SpawnFloatingText
// Purpose:  Creates a new text popup at the specified screen coordinates.
// ---------------------------------------------------------------------------
void UI_SpawnFloatingText(float screenX, float screenY, const char* text, float r, float g, float b);

// ---------------------------------------------------------------------------
// Function: UI_UpdateFloatingTexts
// Purpose:  Updates the position and alpha (fade) of all active popup texts.
//           Must be called every frame in the main Update loop.
// ---------------------------------------------------------------------------
void UI_UpdateFloatingTexts(float dt);