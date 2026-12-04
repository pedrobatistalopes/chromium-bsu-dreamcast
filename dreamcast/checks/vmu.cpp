// Host tests: real score codec, native VMU backend and KOS package/CRC bodies;
// Maple and flash are simulated. This does not execute the SH-4 or a real VMU.
#include "Vmu.h"
#include "HiScore.h"
#include "record_score_once.h"
const char* alterPathForPlatform(char* path) { return path; }
#include <dc/maple.h>
#include <dc/vmu_pkg.h>
#include <dc/vmufs.h>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <limits>
#include <string>

extern "C" uint16_t test_pkg_crc(const uint8_t*,size_t);

static maple_device_t cards[4][3]={};
static bool attached[4][3]={};
static std::vector<uint8_t> files[4][3];
static int freeCount=200, writes=0, lcdWrites=0;
static bool writeFailure=false, readFailure=false, badReadback=false;
static uint64_t clockUs=1000000;
maple_device_t* maple_enum_dev(int p,int u) { return attached[p][u]?&cards[p][u]:nullptr; }
uint64_t timer_us_gettime64() { return clockUs; }
int vmu_draw_lcd_rotated(maple_device_t*,const void* image) {
    assert(reinterpret_cast<uintptr_t>(image)%4==0); ++lcdWrites; return 0;
}
int vmufs_free_blocks(maple_device_t*) { return freeCount; }
int vmufs_read(maple_device_t* dev,const char* name,void** out,int* size) {
    assert(std::string(name)=="CHROMIUM.SCO");
    *out=nullptr; *size=0;
    if(readFailure) return -1;
    const auto& data=files[dev->port][dev->unit];
    if(data.empty()) return -2;
    *size=data.size(); *out=std::malloc(data.size());
    std::memcpy(*out,data.data(),data.size());
    if(badReadback && writes) static_cast<uint8_t*>(*out)[700]^=1;
    return 0;
}
int vmufs_write(maple_device_t* dev,const char*,void* data,int size,int flags) {
    assert(size==1024); assert(flags==0||flags==VMUFS_OVERWRITE);
    ++writes;
    if(writeFailure) return -1;
    auto& file=files[dev->port][dev->unit];
    assert((file.empty() && flags==0)||(!file.empty() && flags==VMUFS_OVERWRITE));
    file.assign(static_cast<uint8_t*>(data),static_cast<uint8_t*>(data)+size);
    return 0;
}
static void attach(int p=0,int u=1) {
    attached[p][u]=true; cards[p][u].port=p; cards[p][u].unit=u;
    cards[p][u].info.functions=MAPLE_FUNC_MEMCARD|MAPLE_FUNC_LCD;
}
static dc::ScoreTable scores() {
    dc::ScoreTable t={};
    for(unsigned s=0;s<dc::ScoreSkills;++s) for(unsigned r=0;r<dc::ScoreRanks;++r)
        t.entries[s][r]={float(250000-r*50000+s),uint32_t(946713600+s*5+r),r%2==0};
    t.lastScore=12345.5f; t.lastSkill=9;
    return t;
}
static void codec() {
    auto t=scores(); uint8_t bytes[dc::ScorePayloadSize];
    assert(dc::ScorePayloadSize==384);
    assert(dc::encodeScores(t,bytes,sizeof(bytes)));
    assert(!std::memcmp(bytes,"CBSC\1\11\5",7));
    assert(bytes[20]==0x00 && bytes[21]==0xb4 && bytes[22]==0x6d && bytes[23]==0x38);
    dc::ScoreTable out={};
    assert(dc::decodeScores(bytes,sizeof(bytes),out));
    uint8_t roundtrip[384]; assert(dc::encodeScores(out,roundtrip,sizeof(roundtrip)));
    assert(!std::memcmp(bytes,roundtrip,sizeof(bytes)));
    assert(out.lastScore==12345.5f && out.lastSkill==9);
    for(size_t n=0;n<384;++n) assert(!dc::decodeScores(bytes,n,out));
    assert(!dc::decodeScores(bytes,385,out));
    for(unsigned offset:{0u,4u,5u,6u,7u,14u,15u,381u,382u,383u}) {
        bytes[offset]^=0x80;
        assert(!dc::decodeScores(bytes,sizeof(bytes),out)); bytes[offset]^=0x80;
    }
    for(float f:{-1.0f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()}) {
        t.entries[0][0].score=f; assert(!dc::encodeScores(t,bytes,sizeof(bytes)));
    }
    t=scores(); t.entries[0][4].score=999999; assert(!dc::encodeScores(t,bytes,sizeof(bytes)));
    t=scores(); t.lastSkill=10; assert(!dc::encodeScores(t,bytes,sizeof(bytes)));
    // Fuzz corrupt input and assert the destination stays intact on failure.
    uint32_t random=9161;
    for(unsigned i=0;i<10000;++i) {
        t=scores(); assert(dc::encodeScores(t,bytes,sizeof(bytes)));
        random=random*1664525u+1013904223u; bytes[random%384]^=uint8_t((random>>16)|1);
        out=t;
        if(!dc::decodeScores(bytes,sizeof(bytes),out)) {
            assert(dc::encodeScores(out,roundtrip,sizeof(roundtrip)));
            uint8_t expected[384]; assert(dc::encodeScores(t,expected,sizeof(expected)));
            assert(!std::memcmp(roundtrip,expected,384));
        }
    }
}
int main(int argc,char** argv) {
    assert(argc==2); const std::string mode=argv[1];
    if(mode=="codec") { codec(); puts("codec OK"); return 0; }
    auto t=scores(); dc::ScoreTable loaded={};
    if(mode=="absent") {
        assert(!dc::vmuLoadScores(loaded)); assert(!dc::vmuSaveScores(t)); assert(!writes); return 0;
    }
    attach();
    if(mode=="highscores") {
        setenv("USER","player",1);
        auto* score=HiScore::init();
        assert(score->getScore(1,0)==250000 && writes==0);
        Global game; game.heroScore.score=42; game.gameFrame=100;
        assert(game.recordScoreOnce()==0 && writes==1);
        assert(score->lastScore()==42 && score->lastSkill()==1);
        assert(game.recordScoreOnce()==0 && writes==1);
        HiScore::destroy(); score=HiScore::init();
        assert(score->lastScore()==42 && score->getScore(1,0)==250000);
        game.scoreRank=-1; game.heroScore.score=999999;
        assert(game.recordScoreOnce()==1 && writes==2);
        assert(game.recordScoreOnce()==1 && writes==2);
        assert(score->getScore(1,0)==999999 && score->getScore(1,1)==250000);
        HiScore::destroy(); score=HiScore::init();
        assert(score->getScore(1,0)==999999 && score->lastScore()==999999);
        assert(std::string(score->getName(1,0))=="player");
        writeFailure=true; assert(score->set(1,888888)==2);
        writeFailure=false; assert(score->set(1,777777)==3);
        HiScore::destroy(); score=HiScore::init();
        assert(score->getScore(1,1)==888888 && score->getScore(1,2)==777777);
        HiScore::destroy(); return 0;
    }
    assert(!dc::vmuLoadScores(loaded)); assert(!writes);
    if(mode=="full") {
        freeCount=1; assert(!dc::vmuSaveScores(t)); assert(!writes); return 0;
    }
    if(mode=="write-failure") {
        writeFailure=true; assert(!dc::vmuSaveScores(t)); assert(files[0][1].empty()); return 0;
    }
    if(mode=="read-failure") {
        readFailure=true; assert(!dc::vmuSaveScores(t)); assert(!writes); return 0;
    }
    if(mode=="verify-failure") {
        badReadback=true; assert(!dc::vmuSaveScores(t)); assert(writes==1); return 0;
    }
    assert(dc::vmuSaveScores(t)); assert(writes==1 && files[0][1].size()==1024);
    vmu_pkg_t pkg={};
    assert(vmu_pkg_parse(files[0][1].data(),1024,&pkg)==0);
    assert(pkg.icon_cnt==1 && pkg.eyecatch_type==0 && pkg.data_len==384);
    assert(pkg.icon_pal[0]==0xfac8 && pkg.icon_pal[1]==0xf111);
    assert(dc::vmuLoadScores(loaded)); assert(loaded.lastScore==t.lastScore);
    if(mode=="corrupt") {
        files[0][1][700]^=1;
        assert(!dc::vmuLoadScores(loaded)); assert(!dc::vmuSaveScores(t)); assert(writes==1); return 0;
    }
    if(mode=="removed") {
        attached[0][1]=false; assert(!dc::vmuSaveScores(t)); assert(writes==1); return 0;
    }
    if(mode=="different") {
        // A different, CRC-valid save was inserted into the same slot.
        files[0][1][640+376]^=1;
        auto* hdr=reinterpret_cast<vmu_hdr_t*>(files[0][1].data());
        hdr->crc=0; // the CRC function is intentionally supplied by real KOS.
        hdr->crc=test_pkg_crc(files[0][1].data(),1024);
        assert(!dc::vmuSaveScores(t)); assert(writes==1); return 0;
    }
    if(mode=="multiple") {
        attach(0,2); files[0][2]=files[0][1]; files[0][1].clear();
        assert(dc::vmuLoadScores(loaded));
        t.lastScore+=1; assert(dc::vmuSaveScores(t));
        assert(files[0][1].empty() && !files[0][2].empty()); return 0;
    }
    // Unchanged data avoids writing; a full card can replace its own 2 blocks.
    assert(dc::vmuSaveScores(t)); assert(writes==1);
    freeCount=0; t.lastScore+=1;
    assert(dc::vmuSaveScores(t)); assert(writes==2);
    assert(dc::vmuLoadScores(loaded)); assert(loaded.lastScore==t.lastScore);
    dc::vmuPollDisplay(); assert(lcdWrites==1);
    for(unsigned i=0;i<100;++i) dc::vmuPollDisplay();
    clockUs+=1000000; dc::vmuPollDisplay(); assert(lcdWrites==1);
    attached[0][1]=false; clockUs+=1000000; dc::vmuPollDisplay();
    attach(); clockUs+=1000000; dc::vmuPollDisplay(); assert(lcdWrites==2);
    puts("save/load/overwrite/LCD OK");
}
