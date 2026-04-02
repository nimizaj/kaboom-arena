#pragma once
#include "AEEngine.h"
#include <vector>

struct Player;

enum PowerUpType
{
    PU_SNEAKER = 0,
    PU_HELMET,
    PU_HOURGLASS
};

struct PowerUp
{
    PowerUpType type;
    float x;
    float y;
    float size;
    bool active;
};

struct PowerUpCollectEvent
{
    bool collected;
    PowerUpType type;
    float worldX;
    float worldY;
};

void PowerUp_Load();
void PowerUp_Init();
void PowerUp_Spawn(float x, float y, PowerUpType type);
void PowerUp_Update(float dt);
void PowerUp_Draw();
bool PowerUp_HandlePlayerCollection(Player* pPlayer, PowerUpCollectEvent* outEvent);
std::vector<PowerUp>& GetPowerUps();
void PowerUp_Unload();
