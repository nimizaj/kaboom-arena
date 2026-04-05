#include "sfx.hpp"
#include <stdio.h>

// --- Audio Memory ---
// Removed the pointers (*). Initialized with 0.
static AEAudio gSounds[SFX_MAX] = { 0 };

// We create two dedicated groups: one for music, one for sound effects.
AEAudioGroup bgmGroup = { 0 };
AEAudioGroup sfxGroup = { 0 };

// Audio volume
float gBGMVolume = 1;
float gEffectsVolume = 1;

void SFX_Load()
{
    // Create the Audio Groups First!
    bgmGroup = AEAudioCreateGroup();
    sfxGroup = AEAudioCreateGroup();

    // Load Short Sound Effects
    gSounds[SFX_JUMP] = AEAudioLoadSound("Assets/Audio/jump.wav");
    gSounds[SFX_FOOTSTEPS] = AEAudioLoadSound("Assets/Audio/footsteps.wav");
    gSounds[SFX_DASH] = AEAudioLoadSound("Assets/Audio/dash.wav");
    gSounds[SFX_LAND] = AEAudioLoadSound("Assets/Audio/land.wav");
    gSounds[SFX_HIT] = AEAudioLoadSound("Assets/Audio/hit.wav");
    gSounds[SFX_POWERUP] = AEAudioLoadSound("Assets/Audio/powerup.wav");
    gSounds[SFX_HAMSTER_BALL] = AEAudioLoadSound("Assets/Audio/hamster_ball.wav");
    gSounds[SFX_DAMAGED] = AEAudioLoadSound("Assets/Audio/damaged.mp3");
    gSounds[SFX_DEATH] = AEAudioLoadSound("Assets/Audio/death.mp3");
    gSounds[SFX_HOVER] = AEAudioLoadSound("Assets/Audio/hover.wav");
    gSounds[SFX_WIN] = AEAudioLoadSound("Assets/Audio/win.wav");
    gSounds[SFX_PICKUP] = AEAudioLoadSound("Assets/Audio/ball.wav");

    // Load Long Background Music (Using AEAudioLoadMusic instead of Sound)
    gSounds[BGM_GAMEPLAY] = AEAudioLoadMusic("Assets/Audio/mainmenu.mp3");

    // Fallback: if hamster ball pickup sound is missing, reuse the powerup sound.
    if (!AEAudioIsValidAudio(gSounds[SFX_HAMSTER_BALL]) && AEAudioIsValidAudio(gSounds[SFX_POWERUP])) {
        gSounds[SFX_HAMSTER_BALL] = gSounds[SFX_PICKUP];
    }

    // Error Checking (Using the engine's built-in validation)
    for (int i = 0; i < SFX_MAX; ++i) {
        if (!AEAudioIsValidAudio(gSounds[i])) {
            printf("AUDIO WARNING: Failed to load sound ID %d\n", i);
        }
    }
}

void SFX_Play(int soundID, float volume)
{
    // Safety Checks
    if (soundID < 0 || soundID >= SFX_MAX) return;

    // Check if the audio is valid and the SFX group was created properly
    if (AEAudioIsValidAudio(gSounds[soundID]) && AEAudioIsValidGroup(sfxGroup))
    {
        // Play the sound on the SFX group. 0 loops = play once.
        AEAudioPlay(gSounds[soundID], sfxGroup, volume * gEffectsVolume, 1.0f, 0);
    }
}

void SFX_PlayBGM(int soundID, float volume)
{
    if (soundID < 0 || soundID >= SFX_MAX) return;

    if (AEAudioIsValidAudio(gSounds[soundID]) && AEAudioIsValidGroup(bgmGroup))
    {
        // Stop any currently playing music on this group
        AEAudioStopGroup(bgmGroup);

        // Play the new music! -1 loops = loop infinitely.
        AEAudioPlay(gSounds[soundID], bgmGroup, volume * gBGMVolume, 1.0f, -1);
    }
}

void SFX_StopAll()
{
    // Stop all audio on both groups immediately
    if (AEAudioIsValidGroup(bgmGroup)) AEAudioStopGroup(bgmGroup);
    if (AEAudioIsValidGroup(sfxGroup)) AEAudioStopGroup(sfxGroup);
}

void SFX_Unload()
{
    // Stop all audio before unloading
    SFX_StopAll();

    // Unload every individual sound
    for (int i = 0; i < SFX_MAX; ++i)
    {
        if (AEAudioIsValidAudio(gSounds[i]))
        {
            AEAudioUnloadAudio(gSounds[i]);

            // Wipe the struct clean manually for safety
            gSounds[i].fmod_sound = 0;
        }
    }

    // Unload the Audio Groups
    if (AEAudioIsValidGroup(bgmGroup))
    {
        AEAudioUnloadAudioGroup(bgmGroup);
        bgmGroup.fmod_group = 0;
    }

    if (AEAudioIsValidGroup(sfxGroup))
    {
        AEAudioUnloadAudioGroup(sfxGroup);
        sfxGroup.fmod_group = 0;
    }
}
