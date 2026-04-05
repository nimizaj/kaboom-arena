//Afif, Yuan Ning, Nichelle
#include "sfx.hpp"
#include <stdio.h>

// Internal Audio State

// We store all loaded audio assets in a single flat array for fast indexed lookup.
// Initialized with 0 instead of pointers to match the AEAudio struct definition.
static AEAudio gSounds[SFX_MAX] = { 0 };

// Dedicated groups allow us to adjust the volume of all music or all sound effects
// simultaneously without looping through every individual playing sound.
AEAudioGroup bgmGroup = { 0 };
AEAudioGroup sfxGroup = { 0 };

// Global Volume Multipliers (Accessed by the Settings Menu)
float gBGMVolume = 1.0f;
float gEffectsVolume = 1.0f;

// System Functions

void SFX_Load()
{
    // Audio groups must be created before any sound can be played through them
    bgmGroup = AEAudioCreateGroup();
    sfxGroup = AEAudioCreateGroup();

    // Load Short Sound Effects (Memory-resident, fast playback)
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

    // Load Long Background Music (Streamed from disk to save RAM)
    gSounds[BGM_GAMEPLAY] = AEAudioLoadMusic("Assets/Audio/mainmenu.mp3");

    // Fallback Logic: If a specific sound file is missing from the folder, 
    // gracefully route it to a similar-sounding asset to prevent silent errors.
    if (!AEAudioIsValidAudio(gSounds[SFX_HAMSTER_BALL]) && AEAudioIsValidAudio(gSounds[SFX_POWERUP])) {
        gSounds[SFX_HAMSTER_BALL] = gSounds[SFX_PICKUP];
    }

    // Print exactly which sound IDs failed to load to the console
    for (int i = 0; i < SFX_MAX; ++i) {
        if (!AEAudioIsValidAudio(gSounds[i])) {
            printf("AUDIO WARNING: Failed to load sound ID %d\n", i);
        }
    }
}

void SFX_Play(int soundID, float volume)
{
    // Bounds check to prevent array out-of-bounds crashes if a bad ID is passed
    if (soundID < 0 || soundID >= SFX_MAX) return;

    if (AEAudioIsValidAudio(gSounds[soundID]) && AEAudioIsValidGroup(sfxGroup))
    {
        // Multiply the requested volume by the global user setting.
        // 1.0f is the pitch multiplier (normal speed). 0 loops means it plays exactly once.
        AEAudioPlay(gSounds[soundID], sfxGroup, volume * gEffectsVolume, 1.0f, 0);
    }
}

void SFX_PlayBGM(int soundID, float volume)
{
    if (soundID < 0 || soundID >= SFX_MAX) return;

    if (AEAudioIsValidAudio(gSounds[soundID]) && AEAudioIsValidGroup(bgmGroup))
    {
        // Crossfading isn't natively supported, so we hard-stop the old track 
        // before starting the new one to prevent chaotic overlapping music.
        AEAudioStopGroup(bgmGroup);

        // -1 loops tells the engine to loop this track infinitely.
        AEAudioPlay(gSounds[soundID], bgmGroup, volume * gBGMVolume, 1.0f, -1);
    }
}

void SFX_StopAll()
{
    if (AEAudioIsValidGroup(bgmGroup)) AEAudioStopGroup(bgmGroup);
    if (AEAudioIsValidGroup(sfxGroup)) AEAudioStopGroup(sfxGroup);
}

void SFX_Unload()
{
    // Must stop all actively playing voices before unloading 
    // the memory they are reading from, otherwise the engine will crash.
    SFX_StopAll();

    for (int i = 0; i < SFX_MAX; ++i)
    {
        if (AEAudioIsValidAudio(gSounds[i]))
        {
            AEAudioUnloadAudio(gSounds[i]);

            // Wipe the struct clean manually to prevent dangling pointers
            gSounds[i].fmod_sound = 0;
        }
    }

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