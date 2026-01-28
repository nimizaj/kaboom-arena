#include <crtdbg.h> // To check for memory leaks
#include "AEEngine.h"
#include "AEInput.h"
#include "AEGraphics.h"
#include "Utils.hpp"
#include "Main.hpp"

extern GameState currentState;
extern int gGameRunning;
s8 gFont = -1;

//mesh, pointers to shapes drawn
AEGfxVertexList* normalButton = 0;
AEGfxVertexList* hoverButton = 0;

//size and positionings for buttons
AEVec2 startButtonPos, howToPlayButtonPos, settingsButtonPos;
float buttonWidth = 200.0f;
float buttonHeight = 75.0f;

//button colours
static unsigned int normalCol = 0xFFBD4AA8;
static unsigned int hoverCol = 0xFFF272DF;

//print text
void printText(s8 font, const char* text, AEVec2 pos) {
	AEGfxPrint(font, text, pos.x, pos.y, 1.f, 1.f, 1.f, 1.f, 1.f);
}

bool isHover(AEVec2 p, AEVec2 c) {
	return PointInRect(p, c, buttonWidth, buttonHeight);
}

void drawButton(AEVec2 pos, bool hover) {
	if (hover) {
		DrawMesh(hoverButton, pos, buttonWidth, buttonHeight);
	}
	else {
		DrawMesh(normalButton, pos, buttonWidth, buttonHeight);
	}
}

void mainmmenu_init() {
	normalButton = sqrMesh(normalCol);
	hoverButton = sqrMesh(hoverCol);

	gFont = AEGfxCreateFont("Assets/buggy-font.ttf", 23);

	if (!normalButton || !hoverButton || gFont < 0) {
		printf("Failed to create mesh");
		gGameRunning = 0;
	}

	startButtonPos = { 0, 100.f };
	howToPlayButtonPos = { 0, 0.f };
	settingsButtonPos = { 0, -100.f };
}

void mainmenu_update() {
	//get position of players cursor
	s32 cX, cY;
	AEInputGetCursorPosition(&cX, &cY);
	AEVec2 cursor;
	cursor.x = (float)cX;
	cursor.y = (float)cY;

	bool startHover = isHover(cursor, startButtonPos);
	bool howToPlayHover = isHover(cursor, howToPlayButtonPos);
	bool settingsHover = isHover(cursor, settingsButtonPos);

	if (AEInputCheckTriggered(AEVK_LBUTTON)) {
		if (startHover) currentState = Playing;
		if (howToPlayHover) currentState = HowToPlay;
		if (settingsHover) currentState = Settings;
	}
}

void mainmenu_draw() {
	AEGfxSetBackgroundColor(0.18f, 0.97f, 1.f);

	//get position of players cursor
	s32 cX, cY;
	AEInputGetCursorPosition(&cX, &cY);
	AEVec2 cursor;
	cursor.x = (float)cX;
	cursor.y = (float)cY;

	drawButton(startButtonPos, isHover(cursor, startButtonPos));
	printText(gFont, "Play", {-0.05f, startButtonPos.y/400});
	drawButton(howToPlayButtonPos, isHover(cursor, howToPlayButtonPos));
	printText(gFont, "How To Play", {-0.15f, 0.f});
	drawButton(settingsButtonPos, isHover(cursor, settingsButtonPos));
	printText(gFont, "Settings", {-0.124f, settingsButtonPos.y/400});
}

void mainmenu_free() {
	if (normalButton) AEGfxMeshFree(normalButton);
	if (hoverButton) AEGfxMeshFree(hoverButton);
	if (gFont >= 0) AEGfxDestroyFont(gFont);
}

void gameover_draw() {

}