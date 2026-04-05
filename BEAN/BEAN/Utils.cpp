//Afif, Yun Xi, Yuan Ning, Nichelle
#include "Main.hpp" 
#include <crtdbg.h> 
#include <math.h>
#include <stdio.h> 
#include "AEEngine.h"
#include "AEInput.h"
#include "AEMath.h"

// Global UI Constants

// Base colors for the standard UI button theme
extern const unsigned int normalCol = 0xFFBD4AA8;
extern const unsigned int hoverCol = 0xFFF272DF;

// Default dimensions for standard rectangular buttons
extern const float buttonWidth = 250.f;
extern const float buttonHeight = 70.f;

// Standardized layout anchors to keep UI text consistent across different screens
extern const float UITitleY = 0.70f;
extern const float UIBackTextY = -0.60f;
extern const float UILineSpacing = -0.07f;
extern const float UIStartX = -0.15f;

// Mesh Generation

// Generates a simple 1x1 quad mesh with a solid vertex color.
// We build it exactly at 1x1 size so we can easily scale it to any width/height 
// using transformation matrices during the draw call.
AEGfxVertexList* sqrMesh(unsigned int colour) {
    AEGfxMeshStart();

    // Triangle 1
    AEGfxTriAdd(
        -0.5f, -0.5f, colour, 0.0f, 1.0f,
        0.5f, -0.5f, colour, 1.0f, 1.0f,
        -0.5f, 0.5f, colour, 0.0f, 0.0f
    );
    // Triangle 2
    AEGfxTriAdd(
        0.5f, -0.5f, colour, 1.0f, 1.0f,
        0.5f, 0.5f, colour, 1.0f, 0.0f,
        -0.5f, 0.5f, colour, 0.0f, 0.0f
    );

    return AEGfxMeshEnd();
}

// Drawing Utilities

// Applies standard transformation matrices and draws a 1x1 mesh at the desired scale
void DrawMesh(AEGfxVertexList* mesh, AEVec2 position, float w, float h) {
    if (!mesh) return;

    AEMtx33 S, T, M;
    AEMtx33Scale(&S, w, h);
    AEMtx33Trans(&T, position.x, position.y);

    // Matrix multiplication order is critical: Scale first, then Translate
    AEMtx33Concat(&M, &T, &S);

    AEGfxSetTransform(M.m);
    AEGfxMeshDraw(mesh, AE_GFX_MDM_TRIANGLES);
}

// UI Helpers

// Basic AABB (Axis-Aligned Bounding Box) point collision check
bool PointInRect(AEVec2 p, AEVec2 rectCenter, float w, float h) {
    return (p.x > rectCenter.x - w * 0.5f && p.x < rectCenter.x + w * 0.5f
        && p.y > rectCenter.y - h * 0.5f && p.y < rectCenter.y + h * 0.5f);
}

// Converts raw OS mouse coordinates into game world coordinates.
// The game engine assumes the center of the screen is (0,0), while OS mouse
// coordinates usually assume the top-left corner is (0,0).
AEVec2 GetCursorPosition() {
    s32 mx, my;
    AEInputGetCursorPosition(&mx, &my);
    AEVec2 cursor;

    // Offset by half the screen dimensions (assuming 1600x900) to map to Cartesian space.
    // We invert Y because OS screens go down for positive Y, while math/games go up.
    cursor.x = (float)(mx - 800.f);
    cursor.y = (float)(450.f - my);

    return cursor;
}

// Wrapper around the engine's font printer with default fallback colors (grey)
void PrintText(s8 font, const char* text, float x, float y, float r = 0.4f, float g = 0.4f, float b = 0.4f, float a = 1.f) {
    if (font >= 0) {
        AEGfxPrint(font, text, x, y, 1.f, r, g, b, a);
    }
}

bool IsHover(AEVec2 cursor, AEVec2 pos, float width, float height) {
    return PointInRect(cursor, pos, width, height);
}

void DrawButton(AEGfxVertexList* normalMesh, AEGfxVertexList* hoverMesh, AEVec2 pos, bool isHovered, float width, float height) {
    // Swap out the underlying mesh depending on the hover state for visual feedback
    if (isHovered && hoverMesh) {
        DrawMesh(hoverMesh, pos, width, height);
    }
    else if (normalMesh) {
        DrawMesh(normalMesh, pos, width, height);
    }
}

// Draws multiple lines of text, automatically handling the vertical offsets
void PrintTextGroup(s8 font, const char** textArray, int textCount, float startX, float startY, float lineSpacing) {
    if (font < 0 || !textArray) return;

    for (int i = 0; i < textCount; i++) {
        // Multiply the spacing by 'i' so each subsequent line moves down automatically
        PrintText(font, textArray[i], startX, startY + (i * lineSpacing));
    }
}

// Handles the math for draggable horizontal sliders (like volume bars)
bool UpdateSlider(AEVec2 cursor, bool click, AEVec2 sliderPos, float width, float height, float& currentValue)
{
    float left = sliderPos.x - width * 0.5f;
    float right = sliderPos.x + width * 0.5f;
    float top = sliderPos.y + height;
    float bottom = sliderPos.y - height;

    bool isHovering = (cursor.x > left && cursor.x < right && cursor.y > bottom && cursor.y < top);

    // If the user clicks inside the slider's bounding box
    if (isHovering && click)
    {
        // Interpolate to find what percentage (0.0 to 1.0) along the track the user clicked
        float t = (cursor.x - left) / width;

        // Clamp to bounds so they can't drag values into the negatives or past 100%
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;

        // Directly modify the referenced variable (e.g., the global volume multiplier)
        currentValue = t;

        return true;
    }

    return false;
}

// Global State Management

// Intercepts the Escape key during standard gameplay loops to act as a pause menu
void goToSettings(GameState curr) {
    bool keyIsDown = AEInputCheckTriggered(AEVK_ESCAPE);

    if (keyIsDown && (curr != GS_SETTINGS)) {
        // Cache the current state so the engine knows exactly where to return 
        // when the Settings menu is closed
        prevState = curr;
        nextState = GS_SETTINGS;
        printf("Entered Settings\n");
    }
}

// Allows exiting the Settings menu via the Escape key
void outOfSettings() {
    bool keyIsDown = AEInputCheckTriggered(AEVK_ESCAPE);

    if (keyIsDown && (currentState == GS_SETTINGS)) {
        nextState = prevState;
        printf("Exited Settings\n");
    }
}