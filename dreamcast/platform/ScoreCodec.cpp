#include "ScoreCodec.h"
#include <cmath>
#include <cstring>
#include <limits>
namespace dc {
namespace {
static_assert(sizeof(float)==4 && std::numeric_limits<float>::is_iec559,
              "VMU format requires IEEE754 binary32");
void put32(uint8_t* p,uint32_t v) { for(unsigned i=0;i<4;++i) p[i]=uint8_t(v>>(i*8)); }
uint32_t get32(const uint8_t* p) {
    uint32_t v=0; for(unsigned i=0;i<4;++i) v|=uint32_t(p[i])<<(i*8); return v;
}
void putFloat(uint8_t* p,float f) { uint32_t v; std::memcpy(&v,&f,4); put32(p,v); }
float getFloat(const uint8_t* p) { uint32_t v=get32(p); float f; std::memcpy(&f,&v,4); return f; }
bool valid(const ScoreTable& t) {
    if(!std::isfinite(t.lastScore)||t.lastScore<0 || t.lastSkill>ScoreSkills) return false;
    for(unsigned s=0;s<ScoreSkills;++s) for(unsigned r=0;r<ScoreRanks;++r) {
        const float score=t.entries[s][r].score;
        if(!std::isfinite(score)||score<0 || (r && score>t.entries[s][r-1].score)) return false;
    }
    return true;
}
}
bool encodeScores(const ScoreTable& table,uint8_t* data,size_t size) {
    if(!data||size!=ScorePayloadSize||!valid(table)) return false;
    std::memset(data,0,size);
    std::memcpy(data,"CBSC",4); data[4]=1; data[5]=ScoreSkills; data[6]=ScoreRanks;
    for(unsigned s=0;s<ScoreSkills;++s) for(unsigned r=0;r<ScoreRanks;++r) {
        const unsigned i=s*ScoreRanks+r; const auto& e=table.entries[s][r];
        if(e.player) data[8+i/8]|=1u<<(i%8);
        putFloat(data+16+i*8,e.score); put32(data+20+i*8,e.date);
    }
    putFloat(data+376,table.lastScore); data[380]=table.lastSkill;
    return true;
}
bool decodeScores(const uint8_t* data,size_t size,ScoreTable& table) {
    if(!data||size!=ScorePayloadSize||std::memcmp(data,"CBSC",4)||data[4]!=1 ||
       data[5]!=ScoreSkills||data[6]!=ScoreRanks||data[7]||data[14]||data[15]||
       (data[13]&0xe0)||data[381]||data[382]||data[383]) return false;
    ScoreTable candidate={};
    for(unsigned s=0;s<ScoreSkills;++s) for(unsigned r=0;r<ScoreRanks;++r) {
        const unsigned i=s*ScoreRanks+r; auto& e=candidate.entries[s][r];
        e.score=getFloat(data+16+i*8); e.date=get32(data+20+i*8);
        e.player=(data[8+i/8]>>(i%8))&1;
    }
    candidate.lastScore=getFloat(data+376); candidate.lastSkill=data[380];
    if(!valid(candidate)) return false;
    table=candidate; return true;
}
}
