#include "Collision.hpp"
#include <math.h>

bool CheckAABB(float x1, float y1, float w1, float h1,
    float x2, float y2, float w2, float h2)
{
    // Calculate half-widths and half-heights
    float halfW1 = w1 / 2.0f;
    float halfH1 = h1 / 2.0f;
    float halfW2 = w2 / 2.0f;
    float halfH2 = h2 / 2.0f;

    // Standard AABB Intersection Check
    // 1. Is the Right side of Obj1 to the left of the Left side of Obj2?
    if (x1 + halfW1 < x2 - halfW2) return false;

    // 2. Is the Left side of Obj1 to the right of the Right side of Obj2?
    if (x1 - halfW1 > x2 + halfW2) return false;

    // 3. Is the Top of Obj1 below the Bottom of Obj2?
    if (y1 + halfH1 < y2 - halfH2) return false;

    // 4. Is the Bottom of Obj1 above the Top of Obj2?
    if (y1 - halfH1 > y2 + halfH2) return false;

    // If none of the above, they are overlapping
    return true;
}