#include "Telemetry.h"
#include "TextureLoader.h"
#include <malloc.h>
#include <dc/pvr/pvr_mem.h>
#include <GL/gl.h>
#include <GL/glkos.h>
#include <algorithm>
#include <cstdio>
#include <arch/timer.h>
namespace dc {
namespace { TimingWindow window{}; RenderGroup activeGroup=RenderNone,groupStack[4]{}; unsigned groupDepth=0; uint32_t currentTexture=0; }
void logMemory(const char* stage,bool graphics){
    struct mallinfo info=mallinfo();
    static unsigned ramPeak=0,ramFreeLow=~0u,texturePeak=0,textureFreeLow=~0u;
    const unsigned allocated=info.uordblks>0?unsigned(info.uordblks):0;
    const unsigned arenaFree=info.fordblks>0?unsigned(info.fordblks):0;
    const unsigned arenaTotal=allocated+arenaFree;
    ramPeak=std::max(ramPeak,allocated);ramFreeLow=std::min(ramFreeLow,arenaFree);
    std::printf("[memory:%s] arena_total=%u allocated=%u free=%u top_releasable=%d ram_alloc_peak_sampled=%u ram_free_low_sampled=%u",
        stage,arenaTotal,allocated,arenaFree,info.keepcost,ramPeak,ramFreeLow);
    if(graphics){
        GLint textureFree=0,textureUsed=0,textureContiguous=0;
        glGetIntegerv(GL_FREE_TEXTURE_MEMORY_KOS,&textureFree);
        glGetIntegerv(GL_USED_TEXTURE_MEMORY_KOS,&textureUsed);
        glGetIntegerv(GL_FREE_CONTIGUOUS_TEXTURE_MEMORY_KOS,&textureContiguous);
        const unsigned freeBytes=textureFree>0?unsigned(textureFree):0;
        const unsigned usedBytes=textureUsed>0?unsigned(textureUsed):0;
        texturePeak=std::max(texturePeak,usedBytes);textureFreeLow=std::min(textureFreeLow,freeBytes);
        std::printf(" gldc_texture_pool=%u used=%u free=%u contiguous_free=%d used_peak_sampled=%u free_low_sampled=%u pvr_allocator_free_outside_gldc=%u",
            freeBytes+usedBytes,usedBytes,freeBytes,textureContiguous,texturePeak,textureFreeLow,unsigned(pvr_mem_available()));
    }
    std::puts("");
}
void timingRecordUpdate(uint64_t us){window.updateUs+=us;if(us>window.updateMaxUs)window.updateMaxUs=us;++window.updateCount;}
void timingRecordRender(uint64_t us){window.renderUs+=us;if(us>window.renderMaxUs)window.renderMaxUs=us;++window.renderCount;}
void timingRecordSwap(uint64_t us){window.swapUs+=us;if(us>window.swapMaxUs)window.swapMaxUs=us;++window.swapCount;}
void timingRecordInput(uint64_t us){window.inputUs+=us;if(us>window.inputMaxUs)window.inputMaxUs=us;++window.inputCount;}
void timingRecordFrame(uint64_t us){window.frameUs+=us;if(us>window.frameMaxUs)window.frameMaxUs=us;++window.frameCount;}
void timingRecordWait(uint64_t us){window.waitUs+=us;++window.waitCount;}
void timingRecordDropped(uint64_t ticks){window.droppedTicks+=ticks;}
void timingRecordLogicalStep(){++window.logicalSteps;}
void timingRecordPresentation(){++window.presentations;}
TimingWindow timingTakeWindow(){TimingWindow result=window;window=TimingWindow{};return result;}
void timingResetWindow(){window=TimingWindow{};}
float timingCalibrateTimerReadCost(){
    volatile uint64_t sink=0;
    const unsigned iterations=2048;
    uint64_t start=timer_us_gettime64();
    for(unsigned i=0;i<iterations;++i)sink+=timer_us_gettime64();
    uint64_t elapsed=timer_us_gettime64()-start;
    float avg=float(elapsed)/iterations;
    std::printf("[profile-overhead] timer_read_avg_us=%.3f calibration_iterations=%u sink=%llu; group timers add two reads per measured call; GL wrapper cost not isolated\n",
        avg,iterations,(unsigned long long)sink);
    const unsigned counterIterations=4096;
    start=timer_us_gettime64();
    for(unsigned i=0;i<counterIterations;++i)timingCountDrawCall(0);
    uint64_t drawElapsed=timer_us_gettime64()-start;
    start=timer_us_gettime64();
    for(unsigned i=0;i<counterIterations;++i)timingCountStateCall();
    uint64_t stateElapsed=timer_us_gettime64()-start;
    std::printf("[profile-overhead] bookkeeping_avg_us draw=%.3f state_api=%.3f calibration_iterations=%u each; includes counter+call, excludes wrapper forwarding and GL driver work\n",
        float(drawElapsed)/counterIterations,float(stateElapsed)/counterIterations,counterIterations);
    return avg;
}
void timingBeginRenderGroup(RenderGroup group){if(groupDepth<4)groupStack[groupDepth++]=activeGroup;activeGroup=group;}
void timingEndRenderGroup(RenderGroup group,uint64_t us){
    if(unsigned(group)>=9)return;
    window.subsystemsUs[group]+=us;
    if(!window.subsystemCount[group]||us<window.subsystemMinUs[group])window.subsystemMinUs[group]=us;
    if(us>window.subsystemMaxUs[group])window.subsystemMaxUs[group]=us;
    ++window.subsystemCount[group];activeGroup=groupDepth?groupStack[--groupDepth]:RenderNone;
}
void timingCountDrawCall(uint32_t boundTexture){
    ++window.drawCalls;unsigned g=unsigned(activeGroup);if(g>=9)return;++window.groupDrawCalls[g];
    for(unsigned i=0;i<window.groupTextureCounts[g];++i)if(window.groupTextureIds[g][i]==boundTexture){++window.groupTextureBeginCounts[g][i];return;}
    if(window.groupTextureCounts[g]<16){unsigned i=window.groupTextureCounts[g]++;window.groupTextureIds[g][i]=boundTexture;window.groupTextureBeginCounts[g][i]=1;}
}
void timingCountStateCall(){++window.stateCalls;}
void timingCountTextureUpload(){++window.textureUploads;}
uint32_t timingCurrentTexture(){return currentTexture;}
void timingRecordTextureBind(uint32_t id){
    currentTexture=id;
    unsigned g=unsigned(activeGroup);if(g>=9||g==RenderNone)return;
    for(unsigned i=0;i<window.groupTextureCounts[g];++i)if(window.groupTextureIds[g][i]==id)return;
    if(window.groupTextureCounts[g]<16)window.groupTextureIds[g][window.groupTextureCounts[g]++]=id;
}
}

// Linker interposition counts application GL calls without querying GL state.
// This deliberately measures call volume, not unique state transitions.
extern "C" {
void __real_glBegin(GLenum);
void __real_glBindTexture(GLenum,GLuint);
void __real_glBlendFunc(GLenum,GLenum);
void __real_glEnable(GLenum);
void __real_glDisable(GLenum);
void __real_glTexParameteri(GLenum,GLenum,GLint);
void __real_glTexImage2D(GLenum,GLint,GLint,GLsizei,GLsizei,GLint,GLenum,GLenum,const GLvoid*);
void __wrap_glBegin(GLenum mode){(void)mode;dc::timingCountDrawCall(dc::timingCurrentTexture());__real_glBegin(mode);}
void __wrap_glBindTexture(GLenum target,GLuint texture){dc::timingCountStateCall();if(target==GL_TEXTURE_2D)dc::timingRecordTextureBind(texture);__real_glBindTexture(target,texture);dcApplyTextureMatrix(target,texture);}
void __wrap_glBlendFunc(GLenum src,GLenum dst){dc::timingCountStateCall();__real_glBlendFunc(src,dst);}
void __wrap_glEnable(GLenum cap){dc::timingCountStateCall();__real_glEnable(cap);}
void __wrap_glDisable(GLenum cap){dc::timingCountStateCall();__real_glDisable(cap);}
void __wrap_glTexParameteri(GLenum target,GLenum pname,GLint value){dc::timingCountStateCall();__real_glTexParameteri(target,pname,value);}
void __wrap_glTexImage2D(GLenum target,GLint level,GLint internal,GLsizei w,GLsizei h,GLint border,GLenum format,GLenum type,const GLvoid* data){dc::timingCountTextureUpload();__real_glTexImage2D(target,level,internal,w,h,border,format,type,data);}
}
