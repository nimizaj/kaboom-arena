#include "Hazards.hpp"
#include "Utils.hpp" // For random numbers/mesh
#include <stdlib.h>  // For rand()

static std::vector<Meteor> meteorList;
static AEGfxVertexList* meteorMesh = nullptr;
static float spawnTimer = 0.0f;
static float SPAWN_RATE = 1.5f; // Spawn every 1.5 seconds

void Hazard_Init() {
    meteorList.clear();
    // Create a Red Square for meteors
    meteorMesh = sqrMesh(0xFFFF0000); // ARGB Red
    spawnTimer = 0.0f;
}

void Hazard_Update(float dt) {
    // 1. Spawning Logic
    spawnTimer -= dt;
    if (spawnTimer <= 0.0f) {
        Meteor m;
        // Random X position between -600 and 600
        m.x = (float)((rand() % 1200) - 600);
        m.y = 500.0f; // Start above screen
        m.velocityY = -200.0f; // Fall speed
        m.size = 40.0f;
        m.active = true;
        meteorList.push_back(m);

        spawnTimer = SPAWN_RATE; // Reset timer
    }

    // 2. Movement Logic
    for (int i = 0; i < meteorList.size(); ++i) {
        if (!meteorList[i].active) continue;

        meteorList[i].y += meteorList[i].velocityY * dt;

        // Despawn if below screen
        if (meteorList[i].y < -500.0f) {
            meteorList[i].active = false;
        }
    }
}

void Hazard_Draw() {
    for (int i = 0; i < meteorList.size(); ++i) {
        if (meteorList[i].active) {
            AEVec2 pos = { meteorList[i].x, meteorList[i].y };
            DrawMesh(meteorMesh, pos, meteorList[i].size, meteorList[i].size);
        }
    }
}

void Hazard_Free() {
    if (meteorMesh) {
        AEGfxMeshFree(meteorMesh);
        meteorMesh = nullptr;
    }
    meteorList.clear();
}

std::vector<Meteor>& GetMeteors() {
    return meteorList;
}