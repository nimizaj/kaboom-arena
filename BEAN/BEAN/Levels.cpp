#include "Levels.hpp"
#include "Main.hpp"
#include "Collision.hpp"
#include "Player.hpp"
#include "Hazards.hpp"
#include "Environment.hpp"

// Global instances
Player gPlayer;

// External reference to the mesh variable (Assuming it is defined in Main.cpp or Utils.cpp)
// If you get a linker error, change "extern" to "AEGfxVertexList* pMeshSquare = 0;"
extern AEGfxVertexList* pMeshSquare;

void Level1_Load()
{
    // --- CHANGE 1: CREATE THE MESH ---
    // The player is invisible because the "Square" shape didn't exist in memory.
    // We must define the 2 triangles that make up the square.

    AEGfxMeshStart();

    // Triangle 1
    AEGfxTriAdd(
        -0.5f, -0.5f, 0xFFFFFFFF, 0.0f, 1.0f,
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);

    // Triangle 2
    AEGfxTriAdd(
        0.5f, -0.5f, 0xFFFFFFFF, 1.0f, 1.0f,
        0.5f, 0.5f, 0xFFFFFFFF, 1.0f, 0.0f,
        -0.5f, 0.5f, 0xFFFFFFFF, 0.0f, 0.0f);

    // Save the shape to the pointer
    pMeshSquare = AEGfxMeshEnd();

    // --- END CHANGE 1 ---

    Player_Load(&gPlayer);
    Environment_Load();
    Hazard_Load();
}

void Level1_Init()
{
    Player_Init(&gPlayer, -200.0f, 0.0f);
    Environment_Init();
    Hazard_Init();
}

void Level1_Update()
{
    // 1. Update Player Physics (Gravity/Input)
    Player_Update(&gPlayer);

    // 2. Update Environment (Moving platforms, etc.)
    Environment_Update();

    //3. Update Hazards (Meteor)
    Hazard_Update(g_dt);

    // 2. CHECK COLLISIONS (Player vs Meteors)
    std::vector<Meteor>& meteors = GetMeteors();
    for (int i = 0; i < (int)meteors.size(); ++i) {
        if (!meteors[i].active) continue;

        // Simple Distance Check
        // If distance between Player and Meteor is small -> GAME OVER
        float dx = gPlayer.position.x - meteors[i].x;
        float dy = gPlayer.position.y - meteors[i].y;
        float dist = sqrt(dx * dx + dy * dy);

        // 40.0f is a rough hit radius
        if (dist < 40.0f) {
            printf("HIT BY METEOR!\n");
            nextState = GS_RESTART; // Restart Level
        }
    }
    // --- CHANGE 2: COLLISION LOGIC ---

    // Reset Grounded State (Assume falling until we hit a floor)
    gPlayer.isGrounded = 0;

    // Define Player AABB
    AABB playerAABB;
    playerAABB.min.x = gPlayer.position.x - (gPlayer.scale.x / 2.0f);
    playerAABB.max.x = gPlayer.position.x + (gPlayer.scale.x / 2.0f);
    playerAABB.min.y = gPlayer.position.y - (gPlayer.scale.y / 2.0f);
    playerAABB.max.y = gPlayer.position.y + (gPlayer.scale.y / 2.0f);

    // Check collision against all platforms
    for (int i = 0; i < GET_PLATFORM_INSTANCE_NUM; ++i)
    {
        // Skip inactive platforms
        if (Platforms[i].Current_State == 0) continue;

        // Define Platform AABB
        AABB platformAABB;
        platformAABB.min.x = Platforms[i].position.x - (Platforms[i].scale.x / 2.0f);
        platformAABB.max.x = Platforms[i].position.x + (Platforms[i].scale.x / 2.0f);
        platformAABB.min.y = Platforms[i].position.y - (Platforms[i].scale.y / 2.0f);
        platformAABB.max.y = Platforms[i].position.y + (Platforms[i].scale.y / 2.0f);

        // Check Intersection
        if (CollisionIntersection_RectRect(playerAABB, platformAABB))
        {
            // Landing Logic:
            // Only land if falling (velocity <= 0) AND player is physically above the platform.
            if (gPlayer.velocity.y <= 0 && gPlayer.position.y > Platforms[i].position.y)
            {
                // Calculate the top surface of the platform
                float platformTop = Platforms[i].position.y + (Platforms[i].scale.y / 2.0f);
                float playerHalfHeight = gPlayer.scale.y / 2.0f;

                // Snap Player to sit exactly on top
                gPlayer.position.y = platformTop + playerHalfHeight;

                // Stop falling
                gPlayer.velocity.y = 0;

                // Allow Jumping again
                gPlayer.isGrounded = 1;
            }
        }
    }
    // --- END CHANGE 2 ---

    // Lose Condition: Falling off screen
    if (gPlayer.position.y < -400.0f)
    {
        nextState = GS_RESTART;
    }

    // Quit manually
    if (AEInputCheckTriggered(AEVK_ESCAPE))
    {
        nextState = GS_QUIT;
    }
}

void Level1_Draw()
{
    // Set a background color so we can see the player (White on White = Invisible)
    AEGfxSetBackgroundColor(0.0f, 0.0f, 0.0f); // Black

    AEGfxSetRenderMode(AE_GFX_RM_COLOR);
    AEGfxSetColorToMultiply(1.0f, 1.0f, 1.0f, 1.0f);
    AEGfxSetColorToAdd(0.0f, 0.0f, 0.0f, 0.0f);

    Environment_Draw();
    Hazard_Draw();
    Player_Draw(&gPlayer);
}

void Level1_Free()
{
    // Free level specific resources
}

void Level1_Unload()
{
    // --- CHANGE 3: CLEANUP ---
    // Free the mesh from the GPU
    if (pMeshSquare) {
        AEGfxMeshFree(pMeshSquare);
        pMeshSquare = 0; // Reset pointer to be safe
    }
    Environment_Unload();
    Hazard_Unload();
    // --- END CHANGE 3 ---
}

bool IsGameOver() {
    // Return true if player position is below screen
    return (gPlayer.position.y < -450.0f);
}

bool IsLevelWon() {
    // Placeholder: Return false for now (or implement timer logic)
    return false;
}