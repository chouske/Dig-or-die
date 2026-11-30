#include <SDL3_mixer/SDL_mixer.h>
#include <iostream>
#include "util.h"
#include "sound.h"
MIX_Mixer* mixer = nullptr;
MIX_Track* track = nullptr;
MIX_Audio* blockBreakSounds[] = {nullptr, nullptr};
MIX_Audio* blockHitSound;
void soundSetup(){
    if (!MIX_Init()) {
        cerr << "Couldn't initialize SDL_mixer: " << SDL_GetError() << "\n";
    }
    mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
    if (!mixer) {
        cerr << "Couldn't create mixer: " << SDL_GetError() << "\n";
    }
    blockBreakSounds[0] = MIX_LoadAudio(mixer, "Sounds/blockBreak1.wav", false);
    blockBreakSounds[1] = MIX_LoadAudio(mixer, "Sounds/blockBreak2.wav", false);
    blockHitSound = MIX_LoadAudio(mixer, "Sounds/blockHit.mp3", false);
    track = MIX_CreateTrack(mixer);
}
void playBreakSound(){
    MIX_SetTrackAudio(track, blockBreakSounds[getRandom(0,1)]);
    MIX_PlayTrack(track, 0);
}
void playHitSound(){
    MIX_SetTrackAudio(track, blockHitSound);
    MIX_PlayTrack(track, 0);
}