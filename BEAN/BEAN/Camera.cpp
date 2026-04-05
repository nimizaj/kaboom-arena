//Afif
#include "Camera.hpp"
#include "Player.hpp"
#include <math.h>
#include <stdlib.h>

// Internal State

// We keep these in an anonymous namespace so they are completely 
// private to this file and won't clash with other global variables.
namespace
{
    // Actual mathematical position of the camera
    float gCamX = 0.0f;
    float gCamY = 0.0f;

    // Pixel-snapped position used for drawing (prevents sprite tearing)
    float gRenderX = 0.0f;
    float gRenderY = 0.0f;

    float gScreenShakeTimer = 0.0f;

    // Lerp (Linear Interpolation) factors. 
    // 1.0 = instant snap, 0.01 = very sluggish. 0.1 gives a nice smooth follow.
    const float FOLLOW_SPEED_X = 0.10f;
    const float FOLLOW_SPEED_Y = 0.10f;

    // We let the camera scroll right endlessly, but we clamp the Y-axis 
    // so the player can't see the void above the ceiling or below the kill floor.
    const float CLAMP_Y = 150.0f;

    // How violently the screen shakes in pixels
    const int SHAKE_POWER = 15;
}

// System Functions

void Camera_Init(float startX, float startY)
{
    // Wipe all previous momentum and snap directly to the start
    gCamX = startX;
    gCamY = startY;
    gRenderX = startX;
    gRenderY = startY;
    gScreenShakeTimer = 0.0f;
}

void Camera_SetPosition(float x, float y)
{
    // Useful for forcing the camera to origin (0,0) during menus or Game Over screens
    gCamX = x;
    gCamY = y;
    gRenderX = x;
    gRenderY = y;
}

void Camera_AddShake(float duration)
{
    // Only overwrite the timer if the new shake is longer than what's currently left.
    // This prevents a big explosion from getting cut short by a tiny explosion.
    if (duration > gScreenShakeTimer) {
        gScreenShakeTimer = duration;
    }
}

void Camera_Update(const Player* pPlayer, float dt)
{
    // Safety check: If the player died or despawned, freeze the camera in place
    if (!pPlayer) {
        gRenderX = gCamX;
        gRenderY = gCamY;
        return;
    }

    // Get where the camera *wants* to be (usually slightly ahead of the hamster)
    Vec2 target = Player_GetCameraTarget(const_cast<Player*>(pPlayer));

    // Smoothly drag the camera towards the target using lerp
    gCamX += (target.x - gCamX) * FOLLOW_SPEED_X;
    gCamY += (target.y - gCamY) * FOLLOW_SPEED_Y;

    // Restrict vertical movement
    if (gCamY > CLAMP_Y) gCamY = CLAMP_Y;
    if (gCamY < -CLAMP_Y) gCamY = -CLAMP_Y;

    // Pixel Snapping
    // If we render textures at decimal coordinates (e.g., 100.4), the engine tries to 
    // blend pixels, making everything look blurry. Rounding to whole numbers fixes this.
    gRenderX = floorf(gCamX + 0.5f);
    gRenderY = floorf(gCamY + 0.5f);

    // Screen Shake Logic
    if (gScreenShakeTimer > 0.0f) {
        gScreenShakeTimer -= dt;

        if (gScreenShakeTimer < 0.0f) {
            gScreenShakeTimer = 0.0f;
        }

        // Generate a random offset between -SHAKE_POWER and +SHAKE_POWER
        const float offsetX = (float)((rand() % (SHAKE_POWER * 2)) - SHAKE_POWER);
        const float offsetY = (float)((rand() % (SHAKE_POWER * 2)) - SHAKE_POWER);

        // Apply the shake only to the Render coordinates!
        // We don't touch gCamX/Y so the actual mathematical camera stays stable.
        gRenderX += offsetX;
        gRenderY += offsetY;
    }
}

// Getters

// The rest of the game should always use these to draw things, 
// so everything shakes together and stays pixel-perfect.

float Camera_GetX()
{
    return gRenderX;
}

float Camera_GetY()
{
    return gRenderY;
}