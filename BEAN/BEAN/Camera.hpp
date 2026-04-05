//Afif
#pragma once

struct Player;

void Camera_Init(float startX, float startY);
void Camera_SetPosition(float x, float y);
void Camera_Update(const Player* pPlayer, float dt);
void Camera_AddShake(float duration);
float Camera_GetX();
float Camera_GetY();
