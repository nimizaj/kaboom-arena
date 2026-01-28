#include "AEEngine.h" // Including this here is safer for Alpha Engine
#include <vector>
#include <string>

#ifndef ENVIRONMENT_HPP
#define ENVIRONMENT_HPP

// Structure to hold object data
struct GameObject {
    AEGfxTexture* pTex;
    AEGfxVertexList* pMesh; // Use VertexList directly
    float x, y;
    float scaleX, scaleY;
    float rotation;
};

extern GameObject ground_green; 

// Lifecycle functions
void Environment_Init();
void Environment_Update(float dt);
void Environment_Render();
void Environment_Exit();

// Helper functions - Ensure parameter types match the struct!
void CreateObject(GameObject& obj, const char* texturePath, AEGfxVertexList* mesh, float x, float y, float sx, float sy);
void DrawObject(GameObject& obj);
void UnloadObject(GameObject& obj);

#endif