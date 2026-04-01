#pragma once
#include "AEEngine.h"
#include <vector>

struct Meteor
{
    float x;
    float y;
    float velocityY;
    float size;
    float speed;
    float flickerTimer;
    bool active;
};

struct Telegraph
{
    float x;
    float timer;
    bool active;
};

void Hazard_Load();
void Hazard_Init();
void Hazard_Update(float dt);
void Hazard_Draw();
void Hazard_DrawOverlay(float playerX, float playerY);
void Hazard_ResetDifficulty();
void Hazard_ApplyHourglassReset();
float Hazard_GetMeteorSpeed();
void Hazard_Unload();

std::vector<Meteor>& GetMeteors();
