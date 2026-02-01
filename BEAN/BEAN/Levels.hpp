#pragma once

// Initializes level data (timer, difficulty)
void Level_Init(int levelNumber);

// Updates the timer and checks win condition
void Level_Update(float dt);

// Draws the Timer (using Window Title for simplicity in Alpha Engine)
void Level_Draw();

// State checks
bool IsGameOver();
bool IsLevelWon();
void TriggerPlayerDeath();