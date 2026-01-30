#include <crtdbg.h> // To check for memory leaks
#include <math.h>
#include "AEEngine.h"
#include "AEInput.h"
#include "AEMath.h"
#include "Main.hpp"


float const gameDt = 1.f / 60.f;

//mesh creation
AEGfxVertexList* sqrMesh(unsigned int colour) {	//square mesh
	AEGfxMeshStart();
	AEGfxTriAdd(
		-0.5f, -0.5f, colour, 0.0f, 1.0f,
		0.5f, -0.5f, colour, 1.0f, 1.0f,
		-0.5f, 0.5f, colour, 0.0f, 0.0f
	);
	AEGfxTriAdd(
		0.5f, -0.5f, colour, 1.0f, 1.0f,
		0.5f, 0.5f, colour, 1.0f, 0.0f,
		-0.5f, 0.5f, colour, 0.0f, 0.0f
	);
	return AEGfxMeshEnd();
}

//draw mesh
void DrawMesh(AEGfxVertexList* mesh, AEVec2 position, float w, float h) {
	if (!mesh) return;

	AEMtx33 S, T, M;
	AEMtx33Scale(&S, w, h);
	AEMtx33Trans(&T, position.x, position.y);
	AEMtx33Concat(&M, &T, &S);
	AEGfxSetTransform(M.m);
	AEGfxMeshDraw(mesh, AE_GFX_MDM_TRIANGLES);
}

//check if cursor in button range
bool PointInRect(AEVec2 p, AEVec2 rectCenter, float w, float h) {
	return (p.x > rectCenter.x - w * 0.5f && p.x < rectCenter.x + w * 0.5f 
		&& p.y > rectCenter.y - h * 0.5f && p.y < rectCenter.y + h * 0.5f);
}

//to go settings and returns to previous state when "esc" key is pressed again (currently half working, need fix AEInputTriggered)
GameState prevState;
void goToSettings(GameState curr) {
	if (AEInputCheckCurr(AEVK_ESCAPE) && (curr != Settings)) {
		prevState = currentState;
		currentState = Settings;
		printf("ESCCCC");
	}
}

//to get out of settings, back to previous state when "esc" is point
void outOfSettings() {
	if (AEInputCheckCurr(AEVK_ESCAPE) /*&& (currentState != Settings)*/) {
		currentState = prevState;
		printf("ESCCCC");
	}
}