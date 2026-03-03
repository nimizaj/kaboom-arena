#pragma once
#include "AEEngine.h"
#include <vector>

enum PowerUpType {
    PU_SNEAKER, // Speed Boost
    PU_HELMET,   // Extra Hit Protection
    PU_HOURGLASS // Resets Level Difficulty!
};
    
struct PowerUp {
    PowerUpType type;
    float x, y;
    float size;
    bool active;
};

void PowerUp_Load();
void PowerUp_Init();
void PowerUp_Update(float dt);
void PowerUp_Draw();
void PowerUp_Unload();
void PowerUp_Spawn(float x, float y, PowerUpType type);

std::vector<PowerUp>& GetPowerUps();