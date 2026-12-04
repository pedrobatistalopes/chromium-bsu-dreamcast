#pragma once
#include "Audio.h"
#include <array>
#include <vector>
namespace dc {
// Explicit provisional output-free backend state, measured in original game frames.
struct SilentState {
    struct Pending { int type,age; float position[3]; };
    int mode=Audio::MusicMenu,index=0;
    bool playing=false,paused=false;
    float musicVolume=1,soundVolume=1;
    std::array<unsigned,Audio::NumSoundTypes> requests{};
    std::array<unsigned,Audio::NumSoundTypes> events{};
    std::vector<Pending> pending;
    void play(int type,const float* position,int age);
    void update();
};
}
class AudioOpenAL:public Audio {
    dc::SilentState state;
public:
    AudioOpenAL();
    ~AudioOpenAL() override;
    void update() override;
    void playSound(SoundType type,float* position,int age=0) override;
    void stopMusic() override;
    void pauseGameMusic(bool status) override;
    void setMusicMode(SoundType mode) override;
    void setMusicVolume(float volume) override;
    void setSoundVolume(float volume) override;
    void setMusicIndex(int index) override;
};
