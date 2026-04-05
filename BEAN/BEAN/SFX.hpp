//Afif, Yuan Ning, Nichelle
#pragma once
#include "AEEngine.h"

// Sound ID List
// Using an enum makes playing sounds super easy and prevents typos.
// SFX_MAX automatically equals the total number of sounds in the list!
enum SoundID
{
    SFX_JUMP = 0,       // Jumping sound
    SFX_FOOTSTEPS,      // Walking sound
    SFX_DASH,           // Meteor dash swoosh
    SFX_LAND,           // Heavy thud for ground pound/landing
    SFX_HIT,            // Hit impact sound (meteor/rocket/player collision)
    SFX_POWERUP,        // Collecting a helmet/speed boost
    SFX_HAMSTER_BALL,   // Collecting a hamster ball for score
    SFX_DAMAGED,        // Hamster falling off screen or getting hit
    SFX_DEATH,          // When all lives are used
    SFX_HOVER,          // When user is hovering on a button
    BGM_GAMEPLAY,       // Background music
    SFX_WIN,            // When user makes it onto the leaderboard
    SFX_PICKUP,         // When hamster ball is picked
    SFX_MAX             // Automatically count how many items are in an enum list
};

extern AEAudioGroup bgmGroup;
extern AEAudioGroup sfxGroup;
extern float gBGMVolume;
extern float gEffectsVolume;

// Audio Manager Functions
void SFX_Load();                                    // Load all .wav/.ogg files from Assets
void SFX_Play(int soundID, float volume = 1.0f);    // Play a one-shot sound effect
void SFX_PlayBGM(int soundID, float volume = 0.5f); // Play background music (loops endlessly)
void SFX_StopAll();                                 // Immediately cut all audio (good for game over)
void SFX_Unload();                                  // Free audio memory to prevent leaks
