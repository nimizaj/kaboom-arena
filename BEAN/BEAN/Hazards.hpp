#pragma once
#include "AEEngine.h"
#include <vector>

struct Meteor {
    float x, y;
    float velocityY;
    float size;
    float speed;
    bool active;
    float flickerTimer; // Added for sprite effects
};

// NEW: Telegraph struct for the warning signs
struct Telegraph {
    float x;
    float timer;
    bool active;
};

// Lifecycle
void Hazard_Load();
void Hazard_Init();
void Hazard_Update(float dt);
void Hazard_Draw();
void Hazard_DrawOverlay(float playerX, float playerY);
void Hazard_Unload();

// new reset difficulty function for hourglass item
void Hazard_ResetDifficulty();

// Get the list of meteors so Player can check collision
std::vector<Meteor>& GetMeteors();

// track meteor falling speed
float Hazard_GetMeteorSpeed();