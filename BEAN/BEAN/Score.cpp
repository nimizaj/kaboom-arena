//Yun Xi
#include "Score.hpp"

// Internal State

namespace
{
    // Tracks the exact raw seconds the player has been alive
    float gSurvivalTime = 0.0f;

    // The calculated integer score displayed to the player
    int gCurrentScore = 0;
}

// System Functions

void Score_Init()
{
    gSurvivalTime = 0.0f;
    gCurrentScore = 0;
}

void Score_Reset()
{
    // Functionally identical to Init, but kept separate in case we 
    // ever need to persist high scores across retries in the future.
    gSurvivalTime = 0.0f;
    gCurrentScore = 0;
}

void Score_Update(float dt)
{
    // Safety check: Prevent time from flowing backwards if the engine 
    // hits a massive lag spike and passes a negative delta time.
    if (dt < 0.0f) {
        dt = 0.0f;
    }

    gSurvivalTime += dt;

    // Convert raw survival seconds into an arcade-style score.
    // Multiplying by 100 makes the numbers tick up rapidly, which 
    // feels much more rewarding to the player than just seeing "15 seconds".
    gCurrentScore = static_cast<int>(gSurvivalTime * 100.0f);
}

// Getters

int Score_GetCurrent()
{
    return gCurrentScore;
}

float Score_GetSurvivalTime()
{
    return gSurvivalTime;
}