#include "Vmu.h"
#include "VmuArt.h"
#include <dc/maple.h>
#include <dc/maple/vmu.h>
#include <dc/vmu_pkg.h>
#include <dc/vmufs.h>
#include <arch/timer.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace dc {
namespace {
const char Filename[] = "CHROMIUM.SCO"; // VMU filenames are at most 12 bytes.
const char AppId[] = "CHROMIUM_BSU";
static_assert(sizeof(vmu_hdr_t)==128, "Unexpected KOS VMU header layout");
static_assert(sizeof(vmu_hdr_t)+512+ScorePayloadSize==1024, "Save must fit two blocks");
int selectedPort = -1, selectedUnit = -1;
bool knownSave = false;
uint8_t knownPayload[ScorePayloadSize] = {};
char status[80] = "VMU: not connected - scores in RAM";

void message(const char* text, maple_device_t* dev = nullptr) {
    if(dev) std::snprintf(status, sizeof(status), "VMU %c%d: %s", 'A'+dev->port, dev->unit, text);
    else std::snprintf(status, sizeof(status), "VMU: %s", text);
    std::printf("[vmu] %s\n", status);
}

// Own format only: reject unexpected layouts before calling KOS's parser.
bool parse(uint8_t* bytes, int size, ScoreTable& table) {
    if(size != 1024) return false;
    const auto* hdr = reinterpret_cast<const vmu_hdr_t*>(bytes);
    if(hdr->icon_cnt != 1 || hdr->eyecatch_type != VMUPKG_EC_NONE ||
       hdr->data_len != ScorePayloadSize ||
       std::memcmp(hdr->app_id, AppId, sizeof(AppId))) return false;
    vmu_pkg_t pkg = {};
    return vmu_pkg_parse(bytes, size, &pkg) == 0 &&
           decodeScores(pkg.data, pkg.data_len, table);
}

// -2 is KOS's explicit "file absent" result; every other failure is an error.
int read(maple_device_t* dev, ScoreTable& table) {
    void* data = nullptr;
    int size = 0;
    const int rv = vmufs_read(dev, Filename, &data, &size);
    const bool valid = rv == 0 && parse(static_cast<uint8_t*>(data), size, table);
    std::free(data);
    return rv == -2 ? -2 : valid ? 0 : -1;
}

void select(maple_device_t* dev) { selectedPort=dev->port; selectedUnit=dev->unit; }
bool memoryCard(maple_device_t* dev) {
    return dev && (dev->info.functions & MAPLE_FUNC_MEMCARD);
}
}

const char* vmuStatus() { return status; }

bool vmuLoadScores(ScoreTable& table) {
    maple_device_t* firstEmpty = nullptr;
    bool any = false, error = false;
    // Prefer an existing valid ranking over an empty card, in port/slot order.
    for(int p=0;p<4;++p) for(int u=1;u<=2;++u) {
        maple_device_t* dev=maple_enum_dev(p,u);
        if(!memoryCard(dev)) continue;
        any=true;
        const int rv=read(dev,table);
        if(rv==0) {
            encodeScores(table,knownPayload,sizeof(knownPayload)); knownSave=true;
            select(dev); message("scores loaded (2 blocks)",dev); return true;
        }
        if(rv==-2 && !firstEmpty) firstEmpty=dev;
        if(rv==-1) error=true;
    }
    if(firstEmpty) { select(firstEmpty); message("no save yet - needs 2 blocks",firstEmpty); }
    else if(error) message("read error - save left untouched");
    else if(!any) message("not connected - scores in RAM");
    return false;
}

bool vmuSaveScores(const ScoreTable& table) {
    uint8_t payload[ScorePayloadSize];
    if(!encodeScores(table,payload,sizeof(payload))) {
        message("invalid scores - not saved"); return false;
    }
    maple_device_t* dev=nullptr;
    if(selectedPort>=0) {
        dev=maple_enum_dev(selectedPort,selectedUnit);
        if(!memoryCard(dev)) {
            message("card removed - scores in RAM"); return false;
        }
    } else {
        for(int p=0;p<4 && !dev;++p) for(int u=1;u<=2 && !dev;++u) {
            auto* candidate=maple_enum_dev(p,u);
            if(memoryCard(candidate)) dev=candidate;
        }
        if(!dev) { message("not connected - scores in RAM"); return false; }
    }
    ScoreTable previous={};
    const int old=read(dev,previous);
    if(old!=-2 && old!=0) {
        message("read error - save left untouched",dev); return false;
    }
    if(old==0) {
        uint8_t prior[ScorePayloadSize];
        if(!knownSave || !encodeScores(previous,prior,sizeof(prior)) ||
           std::memcmp(prior,knownPayload,sizeof(prior))) {
            message("different save - restart to load",dev); return false;
        }
        if(!std::memcmp(prior,payload,sizeof(prior))) {
            message("scores saved (2 blocks)",dev); return true;
        }
    }
    const int freeBlocks=vmufs_free_blocks(dev);
    if(freeBlocks<0) { message("cannot read free space",dev); return false; }
    if(freeBlocks+(old==0?2:0)<2) {
        message("full - needs 2 blocks",dev); return false;
    }
    vmu_pkg_t pkg={};
    std::strcpy(pkg.desc_short,"Chromium B.S.U.");
    std::strcpy(pkg.desc_long,"High scores - 2 blocks");
    std::strcpy(pkg.app_id,AppId);
    pkg.icon_cnt=1;
    pkg.icon_data=VmuSaveIcon;
    // KOS calls memcpy even with a zero-sized eyecatch; use a valid pointer.
    pkg.eyecatch_data=VmuSaveIcon;
    std::memcpy(pkg.icon_pal,VmuPalette,sizeof(pkg.icon_pal));
    pkg.eyecatch_type=VMUPKG_EC_NONE;
    pkg.data_len=sizeof(payload); pkg.data=payload;
    uint8_t* built=nullptr; int size=0;
    if(vmu_pkg_build(&pkg,&built,&size)<0) {
        message("cannot build save",dev); return false;
    }
    // KOS rounds writes to 512 bytes and reads that many bytes from the input.
    // Always pass a block-sized allocation, even if future payloads get smaller.
    uint8_t padded[1024]={};
    if(size>int(sizeof(padded))) { std::free(built); return false; }
    std::memcpy(padded,built,size); std::free(built);
    message("saving... do not remove card",dev);
    const int rv=vmufs_write(dev,Filename,padded,sizeof(padded),old==0?VMUFS_OVERWRITE:0);
    if(rv!=0) { message("write failed - scores in RAM",dev); return false; }
    ScoreTable verify={}; uint8_t check[ScorePayloadSize];
    if(read(dev,verify)!=0 || !encodeScores(verify,check,sizeof(check)) ||
       std::memcmp(payload,check,sizeof(check))) {
        message("save verification failed",dev); return false;
    }
    std::memcpy(knownPayload,payload,sizeof(payload)); knownSave=true;
    select(dev); message("scores saved (2 blocks)",dev); return true;
}

void vmuPollDisplay() {
    static uint64_t next=0;
    static uint32_t displayed=0;
    const uint64_t now=timer_us_gettime64();
    if(now<next) return;
    next=now+1000000;
    uint32_t connected=0;
    for(int p=0;p<4;++p) for(int u=1;u<=2;++u) {
        auto* dev=maple_enum_dev(p,u);
        if(!dev || !(dev->info.functions & MAPLE_FUNC_LCD)) continue;
        const uint32_t bit=1u<<(p*2+u-1);
        connected|=bit;
        if(!(displayed&bit) && vmu_draw_lcd_rotated(dev,VmuLcd)==MAPLE_EOK) displayed|=bit;
    }
    displayed&=connected;
}
}
