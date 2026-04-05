//Yun Xi
#pragma once

// Score System Lifecycle

// Resets the survival timer and score to zero. 
// Typically called when first loading into a level.
void Score_Init();

// Resets the score state. 
// Functionally similar to Init, used to clear data specifically 
// during a quick-restart or death sequence.
void Score_Reset();

// Calculates the player's score based on time survived.
// Converts raw delta time into an arcade-style integer score 
// (e.g., 100 points per second survived).
void Score_Update(float dt);

// Data Accessors

// Returns the current calculated integer score for display on the HUD.
int Score_GetCurrent();

// Returns the raw float value of total seconds the player has been alive 
// in the current session.
float Score_GetSurvivalTime();