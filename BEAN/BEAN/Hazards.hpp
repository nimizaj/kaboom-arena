#pragma once
#include "AEEngine.h"
#include "Collision.hpp"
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

    // --- Hazard Type ---
    int type; // 0 = Meteor, 1 = ToiletPaper, 2 = Iron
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
float Hazard_GetMeteorSpeed();
void Hazard_ResetDifficulty();
void Hazard_ApplyHourglassReset();
bool Hazard_CheckPlayerCollision(const AABB& playerAABB);
void Hazard_GetDebugAABBs(std::vector<AABB>& outAABBs);
void Hazard_ClearAll();
void Hazard_Unload();

std::vector<Meteor>& GetMeteors();