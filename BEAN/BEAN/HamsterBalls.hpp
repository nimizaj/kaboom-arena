#pragma once
#include "AEEngine.h"
#include <vector>

struct Player;

struct HamsterBall
{
    float x;
    float y;
    float size;
    bool active;
};

struct HamsterBallCollectEvent
{
    bool collected;
    float worldX;
    float worldY;
    int points;
};

void HamsterBall_Load();
void HamsterBall_Init();
void HamsterBall_Update(float dt);
void HamsterBall_Draw();
bool HamsterBall_HandlePlayerCollection(Player* pPlayer, HamsterBallCollectEvent* outEvent);
std::vector<HamsterBall>& GetHamsterBalls();
void HamsterBall_Unload();
