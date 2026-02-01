#include "Levels.hpp"
#include "AEEngine.h"
#include <stdio.h> // For sprintf

static float survivalTimer = 0.0f;
static bool playerDead = false;
static int currentLevel = 1;

void Level_Init(int levelNumber) {
    currentLevel = levelNumber;
    playerDead = false;

    // Set difficulty based on level
    if (currentLevel == 1) survivalTimer = 30.0f;
    else survivalTimer = 60.0f;
}

void Level_Update(float dt) {
    // Only count down if alive and time remains
    if (!playerDead && survivalTimer > 0.0f) {
        survivalTimer -= dt;
    }
}

void Level_Draw() {
    // Alpha Engine simple text output via Window Title
    char buffer[100];
    if (playerDead) {
        sprintf_s(buffer, "GAME OVER! Press 'R' to Restart");
    }
    else if (IsLevelWon()) {
        sprintf_s(buffer, "LEVEL COMPLETE! Surviving...");
    }
    else {
        sprintf_s(buffer, "Kaboom Arena - Time: %.2f - Level: %d", survivalTimer, currentLevel);
    }
    AESysSetWindowTitle(buffer);
}

bool IsGameOver() { return playerDead; }
bool IsLevelWon() { return survivalTimer <= 0.0f && !playerDead; }
void TriggerPlayerDeath() { playerDead = true; }