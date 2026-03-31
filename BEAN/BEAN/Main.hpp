#pragma once

// Game States
enum GameState {
	GS_START,
	GS_MENU,
	GS_MODIFIERS,
	GS_PLAYING,
	GS_HOWTOPLAY,
	GS_RESTART,
	GS_GAMEOVER,
	GS_SETTINGS,
	GS_QUIT
};

// --- MODIFIER SYSTEM ---
struct GameModifiers {
    // Using bool for toggles (true = ON, false = OFF)
    bool moonGravity;
    bool shadowHamster;
    bool fragile;
    bool slowMode;
    bool noDash;
    bool chonkMode;
    bool armageddon;
    bool itemDrought;
    bool heavyweight;

    float scoreMultiplier; // Total bonus (e.g., 1.5x)

    // Constructor to set default values (All OFF, Multiplier 1.0x)
    GameModifiers() :
        moonGravity(false), shadowHamster(false), fragile(false),
        slowMode(false), noDash(false), chonkMode(false),
        armageddon(false), itemDrought(false), heavyweight(false),
        scoreMultiplier(1.0f) {
    }
};

// Expose the modifiers to the whole game
extern GameModifiers activeMods;

// Modifier System
//struct GameModifiers {
//	int moonGravity;      // 1 = On, 0 = Off
//	int shadowHamster;    // Invisible player model
//	int fragile;          // Start with 1 life
//	int slowMode;        // 0.5x speed
//	int noDash;           // Disables dash
//	int chonkMode;        // Double player size
//	int armageddon;       // Faster meteors
//	int itemDrought;      // No itmes spawn
//	int heavyweight;      // Player is heavier, falls faster
//	float scoreMultiplier; // Calculates final bonus
//};

// Globals
extern GameState currentState;
extern GameState nextState;
extern GameState prevState;
extern float g_dt;
//extern GameModifiers activeMods; // Expose the modifiers to the whole game