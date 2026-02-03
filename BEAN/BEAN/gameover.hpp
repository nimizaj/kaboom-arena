#pragma once
#include "AEEngine.h"

// ---------------------------------------------------------------------------
// Function: Gameover_Load
// Purpose:  Allocates memory for the Game Over screen assets.
//           - Creates the button mesh (square).
//           - Loads the fonts for the title and button text.
//           Should be called once at the start of the application.
// ---------------------------------------------------------------------------
void Gameover_Load();

// ---------------------------------------------------------------------------
// Function: Gameover_Init
// Purpose:  Resets the Game Over screen state.
//           - Sets the initial positions of the Restart and Menu buttons.
//           - Sets the background color (Dark Red).
//           Should be called whenever the state switches to GS_GAMEOVER.
// ---------------------------------------------------------------------------
void Gameover_Init();

// ---------------------------------------------------------------------------
// Function: Gameover_Update
// Purpose:  Handles the logic for the Game Over screen.
//           - Calculates mouse cursor position in world coordinates.
//           - Checks if the mouse is hovering over buttons.
//           - Detects clicks to switch states (GS_RESTART or GS_MENU).
// ---------------------------------------------------------------------------
void Gameover_Update();

// ---------------------------------------------------------------------------
// Function: Gameover_Draw
// Purpose:  Renders the Game Over screen.
//           - Draws the "GAME OVER" title.
//           - Draws the buttons (changing color if hovered).
//           - Draws the text labels on top of the buttons.
// ---------------------------------------------------------------------------
void Gameover_Draw();

// ---------------------------------------------------------------------------
// Function: Gameover_Free
// Purpose:  Resets per-instance logic variables (if any).
//           Currently unused but kept for standard GSM structure.
// ---------------------------------------------------------------------------
void Gameover_Free();

// ---------------------------------------------------------------------------
// Function: Gameover_Unload
// Purpose:  Frees all assets loaded in Gameover_Load.
//           - Destroys the fonts.
//           - Frees the button mesh.
//           Should be called once when the application exits.
// ---------------------------------------------------------------------------
void Gameover_Unload();