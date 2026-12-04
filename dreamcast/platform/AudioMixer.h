#pragma once
#include "Audio.h"
#include <array>
#include <cstdint>
#include <cstddef>
#include <vector>

namespace dc {
// Mono music stream shared by the AICA backend and the host checks.
struct AudioMixer {
    std::array<std::vector<int16_t>,2> samples;
    bool playing=false,paused=false;
    Audio::SoundType mode=Audio::MusicMenu;
    size_t musicCursor[2]={0,0};
    int musicGain=256;
    void mix(int16_t* output,int frames) {
        for(int i=0;i<frames;++i) {
            int value=0;
            if(playing && !(mode==Audio::MusicGame && paused)) {
                const size_t track=mode-Audio::MusicGame;
                const auto& data=samples[track];
                if(!data.empty()) {
                    size_t& cursor=musicCursor[track];
                    value=data[cursor++]*musicGain/256*7/10;
                    if(cursor==data.size())cursor=0;
                }
            }
            output[i]=int16_t(value);
        }
    }
};
}
