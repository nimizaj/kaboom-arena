//Yun Xi, Nichelle
#pragma once

#include "AEEngine.h"

// Physics Data Structures

// Axis-Aligned Bounding Box (AABB)
// This is the standard hitbox format used by the Player and Level systems.
// It defines a rectangle by its extreme points rather than center/size 
// to make intersection math faster.
typedef struct AABB
{
    AEVec2 min; // The Bottom-Left corner coordinate
    AEVec2 max; // The Top-Right corner coordinate
} AABB;

// Collision Detection Logic

// Performs a standard AABB vs AABB intersection test.
// Returns 1 if the boxes overlap, 0 if they are separate.
int CollisionIntersection_RectRect(const AABB& aabb1, const AABB& aabb2);

// Legacy helper for checking collisions using raw floats (x, y, width, height).
// Useful for quick checks where an AABB struct hasn't been initialized.
bool CheckAABB(float x1, float y1, float w1, float h1,
    float x2, float y2, float w2, float h2);

// Debug Visualization

// Subsystem functions used to draw red/green/blue outlines around hitboxes 
// to verify physics alignment during testing.

void Debug_Load();

void Debug_DrawAABB(AABB box, float r, float g, float b);

void Debug_Unload();