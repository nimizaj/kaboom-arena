// ============================================================
// path: BEAN/BEAN/Score.cpp
// ============================================================
#include "Score.hpp"

namespace
{
    float gSurvivalTime = 0.0f;
    int gCurrentScore = 0;
}

void Score_Init()
{
    gSurvivalTime = 0.0f;
    gCurrentScore = 0;
}

void Score_Reset()
{
    gSurvivalTime = 0.0f;
    gCurrentScore = 0;
}

void Score_Update(float dt)
{
    if (dt < 0.0f) {
        dt = 0.0f;
    }

    gSurvivalTime += dt;
    gCurrentScore = static_cast<int>(gSurvivalTime * 100.0f);
}

int Score_GetCurrent()
{
    return gCurrentScore;
}

float Score_GetSurvivalTime()
{
    return gSurvivalTime;
}