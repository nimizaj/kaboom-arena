//Afif, Yun Xi, Yuan Ning, Nichelle
#pragma once

#include "AEEngine.h" 
#include "Main.hpp"   

// Global UI Theme Constants
// These externs reference the standardized aesthetic values (colors and spacing)
// defined in Utils.cpp to ensure visual consistency across all menus.
extern const unsigned int normalCol;
extern const unsigned int hoverCol;
extern const float buttonWidth;
extern const float buttonHeight;
extern const float UITitleY;
extern const float UIBackTextY;
extern const float UILineSpacing;
extern const float UIStartX;

// Mesh Helpers

// Generates a 1x1 colored quad. This is used as the base "primitive" 
// for all buttons, sliders, and background panels.
AEGfxVertexList* sqrMesh(unsigned int colour);

// Applies a transformation matrix (Scale -> Translate) to a mesh and draws it.
void DrawMesh(AEGfxVertexList* mesh, AEVec2 position, float w, float h);

// Math & UI Logic

// Standard AABB-style check to see if a specific point (like the mouse) 
// is inside a defined rectangular area.
bool PointInRect(AEVec2 p, AEVec2 rectCenter, float w, float h);

// Converts OS-space cursor coordinates into the engine's Cartesian world space.
AEVec2 GetCursorPosition();

// A wrapper for AEGfxPrint that allows for easier color and alpha overrides.
void PrintText(s8 font, const char* text, float x, float y, float r = 0.4f, float g = 0.4f, float b = 0.4f, float a = 1.f);

// Returns true if the cursor is currently over a button's hit-area.
bool IsHover(AEVec2 cursor, AEVec2 pos, float width = buttonWidth, float height = buttonHeight);

// Selects and renders either the 'Normal' or 'Hover' mesh based on the 
// player's mouse interaction.
void DrawButton(AEGfxVertexList* normalMesh, AEGfxVertexList* hoverMesh, AEVec2 pos, bool isHovered, float width = buttonWidth, float height = buttonHeight);

// Iterates through an array of strings and prints them with consistent vertical spacing.
void PrintTextGroup(s8 font, const char** textArray, int textCount, float startX, float startY, float lineSpacing);

// Logic for interactive sliders. Updates the 'currentValue' (0.0 to 1.0) 
// based on where the user clicks along the horizontal width.
bool UpdateSlider(AEVec2 cursor, bool click, AEVec2 sliderPos, float width, float height, float& currentValue);

// State Management Helpers

// Triggers a transition to the Settings menu while caching the previous state 
// for an easy return path.
void goToSettings(GameState curr);

// Returns the engine to the state it was in before the Settings menu was opened.
void outOfSettings();