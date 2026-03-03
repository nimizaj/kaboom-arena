#include "Hazards.hpp"
#include <stdlib.h> 

static std::vector<Meteor> meteorList;
static AEGfxVertexList* pMeshMeteor = nullptr;

// --- DIFFICULTY & LIGHTS OUT VARIABLES ---
static float survivalTime = 0.0f;
static float spawnTimer = 0.0f;

// Lights Out Logic
static bool isDarknessActive = false;
static float darknessTimer = 0.0f;       // How long the darkness lasts
static float timeUntilDarkness = 0.0f;   // Cooldown until next darkness

// Constants
const float DARKNESS_DURATION = 5.0f;    // Lasts 5 seconds
const float BASE_DARKNESS_COOLDOWN = 15.0f; // Happens every 15s initially

// Meteor Stats
const float START_SPAWN_RATE = 1.5f;
const float MAX_SPAWN_RATE = 0.2f;
const float START_SPEED = -200.0f;
const float MAX_SPEED = -800.0f;

void Hazard_Load() {
    // Create Mesh (Unit Square)
    AEGfxMeshStart();
    AEGfxTriAdd(
        -0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f,
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    AEGfxTriAdd(
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);
    pMeshMeteor = AEGfxMeshEnd();
}

void Hazard_Init() {
    meteorList.clear();
    spawnTimer = 0.0f;
    survivalTime = 0.0f;

    // Reset Darkness
    isDarknessActive = false;
    timeUntilDarkness = BASE_DARKNESS_COOLDOWN;
    darknessTimer = 0.0f;
}

void Hazard_Update(float dt) {
    // 1. Difficulty Scaling
    survivalTime += dt;

    // --- LIGHTS OUT LOGIC ---
    if (isDarknessActive) {
        // Count down the duration
        darknessTimer -= dt;
        if (darknessTimer <= 0.0f) {
            isDarknessActive = false;

            // Schedule next one: Cooldown gets shorter as you survive!
            float nextCooldown = BASE_DARKNESS_COOLDOWN - (survivalTime * 0.1f);

            // Manual Clamp: Ensure it never goes below 5 seconds
            if (nextCooldown < 5.0f) nextCooldown = 5.0f;

            timeUntilDarkness = nextCooldown;
        }
    }
    else {
        // Count down to start
        timeUntilDarkness -= dt;
        if (timeUntilDarkness <= 0.0f) {
            isDarknessActive = true;
            darknessTimer = DARKNESS_DURATION;
        }
    }
    // ------------------------

    // 2. Meteor Difficulty
    // Formula: Rate decreases by 0.05s every second
    float currentSpawnRate = START_SPAWN_RATE - (survivalTime * 0.05f);

    // Manual Clamp: Ensure it never goes below MAX_SPAWN_RATE (0.2)
    if (currentSpawnRate < MAX_SPAWN_RATE) currentSpawnRate = MAX_SPAWN_RATE;

    // Formula: Speed increases by 15 units every second
    float currentSpeed = START_SPEED - (survivalTime * 15.0f);

    // Manual Clamp: Ensure it never exceeds MAX_SPEED (-800)
    // (Note: Since speed is negative, "exceeds" means being smaller than -800)
    if (currentSpeed < MAX_SPEED) currentSpeed = MAX_SPEED;


    // 3. Spawning
    spawnTimer -= dt;
    if (spawnTimer <= 0.0f) {
        Meteor m;
        m.x = (float)((rand() % 1600) - 800);
        m.y = 550.0f;
        m.velocityY = currentSpeed;
        m.size = 80.0f;
        m.active = true;
        meteorList.push_back(m);
        spawnTimer = currentSpawnRate;
    }

    // 4. Movement
    for (int i = 0; i < (int)meteorList.size(); ++i) {
        if (!meteorList[i].active) continue;
        meteorList[i].y += meteorList[i].velocityY * dt;
        if (meteorList[i].y < -550.0f) meteorList[i].active = false;
    }
}

void Hazard_Draw() {
    if (!pMeshMeteor) return;

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    // Red Meteors
    AEGfxSetColorToMultiply(1.0f, 0.0f, 0.0f, 1.0f);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);

    for (int i = 0; i < (int)meteorList.size(); ++i) {
        if (!meteorList[i].active) continue;

        AEMtx33 scale, trans, result;
        AEMtx33Scale(&scale, meteorList[i].size, meteorList[i].size);
        AEMtx33Trans(&trans, meteorList[i].x, meteorList[i].y);
        AEMtx33Concat(&result, &trans, &scale);

        AEGfxSetTransform(result.m);
        AEGfxMeshDraw(pMeshMeteor, AE_GFX_MDM_TRIANGLES);
    }
}

// --- Draw Overlay ---
void Hazard_DrawOverlay(float playerX, float playerY)
{
    if (!isDarknessActive || !pMeshMeteor) return;

    // Use Color Mode (Black)
    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    AEGfxSetColorToMultiply(0.0f, 0.0f, 0.0f, 1.0f); // BLACK
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);

    // We draw 4 giant rectangles around the player to create a "Window"
    // Hole Radius: 150 pixels (300x300 box)
    float holeRad = 300.0f;
    float bigSize = 2000.0f; // Large enough to cover screen

    AEMtx33 scale, trans, m;

    // 1. TOP BLOCK
    AEMtx33Scale(&scale, bigSize * 2, bigSize);
    AEMtx33Trans(&trans, playerX, playerY + holeRad + (bigSize / 2));
    AEMtx33Concat(&m, &trans, &scale);
    AEGfxSetTransform(m.m);
    AEGfxMeshDraw(pMeshMeteor, AE_GFX_MDM_TRIANGLES);

    // 2. BOTTOM BLOCK
    AEMtx33Trans(&trans, playerX, playerY - holeRad - (bigSize / 2));
    AEMtx33Concat(&m, &trans, &scale);
    AEGfxSetTransform(m.m);
    AEGfxMeshDraw(pMeshMeteor, AE_GFX_MDM_TRIANGLES);

    // 3. LEFT BLOCK (Fill the side gap)
    AEMtx33Scale(&scale, bigSize, holeRad * 2); // Height matches the hole height
    AEMtx33Trans(&trans, playerX - holeRad - (bigSize / 2), playerY);
    AEMtx33Concat(&m, &trans, &scale);
    AEGfxSetTransform(m.m);
    AEGfxMeshDraw(pMeshMeteor, AE_GFX_MDM_TRIANGLES);

    // 4. RIGHT BLOCK
    AEMtx33Trans(&trans, playerX + holeRad + (bigSize / 2), playerY);
    AEMtx33Concat(&m, &trans, &scale);
    AEGfxSetTransform(m.m);
    AEGfxMeshDraw(pMeshMeteor, AE_GFX_MDM_TRIANGLES);
}

// definition for timer reset for hourglass item
void Hazard_ResetDifficulty() {
    survivalTime = 0.0f; // Resets meteor speed and spawn rate to base level.
}

// function to track meteor speed based on game timer
float Hazard_GetMeteorSpeed() {
    // check the current speed
    float currentSpeed = START_SPEED - (survivalTime * 15.0f);

    // max speed clamp
    if (currentSpeed < MAX_SPEED) {
        currentSpeed = MAX_SPEED;
    }

    return currentSpeed;
}

void Hazard_Unload() {
    if (pMeshMeteor) {
        AEGfxMeshFree(pMeshMeteor);
        pMeshMeteor = nullptr;
    }
    meteorList.clear();
}

std::vector<Meteor>& GetMeteors() {
    return meteorList;
}