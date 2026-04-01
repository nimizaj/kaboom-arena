#include "Main.hpp" 
#include <crtdbg.h> 
#include <math.h>
#include <stdio.h> // <--- CHANGE 1: Added for printf
#include "AEEngine.h"
#include "AEInput.h"
#include "AEMath.h"

// --- UI Constants Definition ---
extern const unsigned int normalCol = 0xFFBD4AA8;
extern const unsigned int hoverCol = 0xFFF272DF;
extern const float buttonWidth = 250.f;
extern const float buttonHeight = 70.f;

extern const float UITitleY = 0.70f;
extern const float UIBackTextY = -0.60f;
extern const float UILineSpacing = -0.07f;
extern const float UIStartX = -0.15f;

// --- MESH CREATION ---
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

// --- DRAW MESH ---
void DrawMesh(AEGfxVertexList* mesh, AEVec2 position, float w, float h) {
    if (!mesh) return;

    AEMtx33 S, T, M;
    AEMtx33Scale(&S, w, h);
    AEMtx33Trans(&T, position.x, position.y);
    AEMtx33Concat(&M, &T, &S); // Scale then Translate

    // CHANGE 2: Pass the address of the Matrix struct (&M), not the array (M.m)
    AEGfxSetTransform(M.m);

    AEGfxMeshDraw(mesh, AE_GFX_MDM_TRIANGLES);
}

// --- UI HELPER ---
bool PointInRect(AEVec2 p, AEVec2 rectCenter, float w, float h) {
    return (p.x > rectCenter.x - w * 0.5f && p.x < rectCenter.x + w * 0.5f
        && p.y > rectCenter.y - h * 0.5f && p.y < rectCenter.y + h * 0.5f);
}

AEVec2 GetCursorPosition() {
    s32 mx, my;
    AEInputGetCursorPosition(&mx, &my);
    AEVec2 cursor;

    cursor.x = (float)(mx - 800.f); // -800 is start of screen X
    cursor.y = (float)(450.f - my); // 450 is start of screen Y

    /*cursor.x = (float)(mx);
    cursor.y = (float)(my);*/
    return cursor;
}

void PrintText(s8 font, const char* text, float x, float y, float r = 1.0f, float g = 1.0f, float b = 1.0f, float a = 1.f) {
    if (font >= 0) {
        // We replace the hardcoded 1.f values with the variables r, g, b, a
        AEGfxPrint(font, text, x, y, 1.f, r, g, b, a);
    }
}

bool IsHover(AEVec2 cursor, AEVec2 pos, float width, float height) {
    return PointInRect(cursor, pos, width, height);
}

void DrawButton(AEGfxVertexList* normalMesh, AEGfxVertexList* hoverMesh, AEVec2 pos, bool isHovered, float width, float height) {
    if (isHovered && hoverMesh) {
        DrawMesh(hoverMesh, pos, width, height);
    }
    else if (normalMesh) {
        DrawMesh(normalMesh, pos, width, height);
    }
}

void PrintTextGroup(s8 font, const char** textArray, int textCount, float startX, float startY, float lineSpacing) {
    if (font < 0 || !textArray) return;

    for (int i = 0; i < textCount; i++) {
        // Multiply the spacing by 'i' so each line moves down automatically
        PrintText(font, textArray[i], startX, startY + (i * lineSpacing));
    }
}

bool UpdateSlider(AEVec2 cursor, bool click, AEVec2 sliderPos, float width, float height, float& currentValue)
{
    float left = sliderPos.x - width * 0.5f;
    float right = sliderPos.x + width * 0.5f;
    float top = sliderPos.y + height;
    float bottom = sliderPos.y - height;

    bool isHovering = (cursor.x > left && cursor.x < right && cursor.y > bottom && cursor.y < top);

    if (isHovering && click)
    {
        // Calculate the percentage (0.0 to 1.0) based on mouse position
        float t = (cursor.x - left) / width;

        // Clamp the values so it doesn't go below 0 or above 1
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;

        // Update the actual variable that was passed in
        currentValue = t;

        return true;
    }

    return false;
}

// --- SETTINGS STATE LOGIC ---

// Define the global variable declared in Utils.hpp
//static bool isEscPressed = false; // "Debounce" variable

void goToSettings(GameState curr) {
    bool keyIsDown = AEInputCheckTriggered(AEVK_ESCAPE);

    if (keyIsDown && (curr != GS_SETTINGS)) {
        prevState = curr;
        nextState = GS_SETTINGS;
        printf("Entered Settings\n");
    }
}

void outOfSettings() {
    bool keyIsDown = AEInputCheckTriggered(AEVK_ESCAPE);

    if (keyIsDown && (currentState == GS_SETTINGS)) {
        nextState = prevState;
        printf("Exited Settings\n");
    }
}