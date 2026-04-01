#pragma once

#include "AEEngine.h" 
#include "Main.hpp"   

// global UI theme
extern const unsigned int normalCol;
extern const unsigned int hoverCol;
extern const float buttonWidth;
extern const float buttonHeight;

extern const float UITitleY;
extern const float UIBackTextY;
extern const float UILineSpacing;
extern const float UIStartX;


// --- Mesh Helpers ---
AEGfxVertexList* sqrMesh(unsigned int colour);
void DrawMesh(AEGfxVertexList* mesh, AEVec2 position, float w, float h);

// --- Math/UI Helpers ---
bool PointInRect(AEVec2 p, AEVec2 rectCenter, float w, float h);
AEVec2 GetCursorPosition();
void PrintText(s8 font, const char* text, float x, float y, float r = 0.4f, float g = 0.4f, float b = 0.4f, float a = 1.f);
bool IsHover(AEVec2 cursor, AEVec2 pos, float width = buttonWidth, float height = buttonHeight);
void DrawButton(AEGfxVertexList* normalMesh, AEGfxVertexList* hoverMesh, AEVec2 pos, bool isHovered, float width = buttonWidth, float height = buttonHeight);
void PrintTextGroup(s8 font, const char** textArray, int textCount, float startX, float startY, float lineSpacing);
bool UpdateSlider(AEVec2 cursor, bool click, AEVec2 sliderPos, float width, float height, float& currentValue);

// --- State Helpers ---
void goToSettings(GameState curr);
void outOfSettings();