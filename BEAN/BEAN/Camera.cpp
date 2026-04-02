#include "Camera.hpp"
#include "Player.hpp"
#include <math.h>
#include <stdlib.h>

namespace
{
    float gCamX = 0.0f;
    float gCamY = 0.0f;
    float gRenderX = 0.0f;
    float gRenderY = 0.0f;
    float gScreenShakeTimer = 0.0f;

    const float FOLLOW_SPEED_X = 0.10f;
    const float FOLLOW_SPEED_Y = 0.10f;

    // Endless corridor support:
    // horizontal clamping is removed so the camera can keep following streamed chunks.
    const float CLAMP_Y = 150.0f;
    const int SHAKE_POWER = 15;
}

void Camera_Init(float startX, float startY)
{
    gCamX = startX;
    gCamY = startY;
    gRenderX = startX;
    gRenderY = startY;
    gScreenShakeTimer = 0.0f;
}

void Camera_SetPosition(float x, float y)
{
    gCamX = x;
    gCamY = y;
    gRenderX = x;
    gRenderY = y;
}

void Camera_AddShake(float duration)
{
    if (duration > gScreenShakeTimer) {
        gScreenShakeTimer = duration;
    }
}

void Camera_Update(const Player* pPlayer, float dt)
{
    if (!pPlayer) {
        gRenderX = gCamX;
        gRenderY = gCamY;
        return;
    }

    Vec2 target = Player_GetCameraTarget(const_cast<Player*>(pPlayer));

    gCamX += (target.x - gCamX) * FOLLOW_SPEED_X;
    gCamY += (target.y - gCamY) * FOLLOW_SPEED_Y;

    // Keep vertical framing stable, but do not clamp horizontally.
    if (gCamY > CLAMP_Y) gCamY = CLAMP_Y;
    if (gCamY < -CLAMP_Y) gCamY = -CLAMP_Y;

    gRenderX = floorf(gCamX + 0.5f);
    gRenderY = floorf(gCamY + 0.5f);

    if (gScreenShakeTimer > 0.0f) {
        gScreenShakeTimer -= dt;
        if (gScreenShakeTimer < 0.0f) {
            gScreenShakeTimer = 0.0f;
        }

        const float offsetX = (float)((rand() % (SHAKE_POWER * 2)) - SHAKE_POWER);
        const float offsetY = (float)((rand() % (SHAKE_POWER * 2)) - SHAKE_POWER);
        gRenderX += offsetX;
        gRenderY += offsetY;
    }
}

float Camera_GetX()
{
    return gRenderX;
}

float Camera_GetY()
{
    return gRenderY;
}
