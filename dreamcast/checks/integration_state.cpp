// Host-only logic checks for the actual native clock/axes/silent state, not a game substitute.
#include "FixedClock.h"
#include "MapleAxes.h"
#include "SilentAudio.h"
#include <cassert>
#include <cmath>
#include <cstdio>
int main(){
    dc::FixedClock clock(0);unsigned count=0;
    for(uint64_t now=0;now<1000000;now+=100) if(clock.due(now)){clock.consumed();++count;}
    assert(count==50 && clock.deadline==1000000);
    dc::FixedClock delayed(0);count=0;
    while(delayed.due(205000)){delayed.consumed();++count;}
    assert(count==11 && delayed.deadline==220000); // elapsed ticks are retained
    for(int raw=-128;raw<=127;++raw){float v=dc::controllerAxis(raw);assert(v>=-16 && v<=16);if(std::abs(raw)<=24)assert(v==0);}
    assert(dc::controllerAxis(-128)==-16 && dc::controllerAxis(127)==16);
    dc::SilentState state;float position[]={1,2,3};
    state.play(Audio::Explosion,position,-2);assert(state.pending.size()==1);
    state.update();assert(state.pending.size()==1 && state.events[Audio::Explosion]==0);
    state.update();assert(state.pending.empty() && state.events[Audio::Explosion]==1);
    state.play(Audio::PowerUp,position,0);state.play(Audio::PowerUp,position,0);
    assert(state.events[Audio::PowerUp]==1);state.update();state.play(Audio::PowerUp,position,0);
    assert(state.events[Audio::PowerUp]==2);
    std::puts("PASS: 50 Hz deadlines, backlog retained, 256 analog values/deadzone, silent delayed queue and per-frame requests. CPU only.");
}
