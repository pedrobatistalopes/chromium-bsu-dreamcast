#include "AudioMixer.h"
#include <cassert>
#include <iostream>

int main() {
    dc::AudioMixer mix;
    int16_t output[16]{};
    mix.samples[1]={10000,-10000};
    mix.playing=true;
    mix.mix(output,3);
    assert(output[0]==7000 && output[1]==-7000);
    assert(output[2]==7000);
    mix.paused=true; // Menu keeps playing even while the game is paused.
    mix.mix(output,1);assert(output[0]==-7000);
    mix.mode=Audio::MusicGame;
    mix.samples[0].resize(143597,1000);
    mix.mix(output,2);assert(output[0]==0 && mix.musicCursor[0]==0);
    mix.paused=false;mix.musicCursor[0]=65534;
    mix.mix(output,3);assert(mix.musicCursor[0]==65537 && output[0]==700);
    mix.musicCursor[0]=143596;
    mix.mix(output,2);assert(mix.musicCursor[0]==1);
    mix.musicGain=0;mix.mix(output,1);assert(output[0]==0);
    mix.playing=false;
    mix.mix(output,3);
    assert(output[0]==0 && output[1]==0 && output[2]==0);
    std::cout<<"Music stream: mono, long WAVs, loops, pause and volume OK\n";
}
