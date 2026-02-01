#pragma once

#include "AEEngine.h"

// Generic AABB check
// Takes center positions (x,y) and total width/height (w,h) of two objects
bool CheckAABB(float x1, float y1, float w1, float h1,
    float x2, float y2, float w2, float h2);