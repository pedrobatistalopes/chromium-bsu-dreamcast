#pragma once
#include "Audio.h"
#include "AudioMixer.h"
#include <SDL.h>
#include <dc/sound/stream.h>
#include <dc/sound/sfxmgr.h>
#include <array>
#include <vector>

// WAVs are decoded once; the AICA polling thread never reads the disc.
class AudioOpenAL : public Audio {
    struct Pending { SoundType type; float position[3]; int age; };
    std::array<unsigned,NumSoundTypes> requests{};
    struct Effect {
        sfxhnd_t handle=SFXHND_INVALID;
        uint32_t durationMs=0;
        int level=256;
    };
    struct Voice {
        int channel=-1;
        uint64_t endsAt=0;
        SoundType type=HeroAmmo00;
    };
    std::array<Effect,MusicGame> effects;
    std::array<Voice,16> voices;
    int soundGain=256;
    dc::AudioMixer mixer;
    std::vector<Pending> pending;
    SDL_mutex* mutex=nullptr;
    SDL_Thread* thread=nullptr;
    SDL_atomic_t running{};
    snd_stream_hnd_t stream=SND_STREAM_INVALID;
    Sint16* output=nullptr;
    bool streamReady=false;
    unsigned nextVoice=0;
    static void* callback(snd_stream_hnd_t,int,int*);
    static int SDLCALL poll(void*);
    void close();
public:
    AudioOpenAL();
    ~AudioOpenAL() override;
    void update() override;
    void playSound(SoundType,float*,int age=0) override;
    void stopMusic() override;
    void pauseGameMusic(bool) override;
    void setMusicMode(SoundType) override;
    void setMusicVolume(float) override;
    void setSoundVolume(float) override;
    void setMusicIndex(int) override;
};
