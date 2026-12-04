#include "SilentAudio.h"
namespace dc {
void SilentState::play(int type,const float* p,int age) {
    if(type<0 || type>=Audio::NumSoundTypes)return;
    if(age<0){Pending item={type,age,{p?p[0]:0,p?p[1]:0,p?p[2]:0}};pending.push_back(item);}
    else if(++requests[type]==1)++events[type]; // same one request/type/frame policy
}
void SilentState::update() {
    for(auto it=pending.begin();it!=pending.end();) {
        if(++it->age>=0){play(it->type,it->position,0);it=pending.erase(it);}else ++it;
    }
    requests.fill(0);
}
}
