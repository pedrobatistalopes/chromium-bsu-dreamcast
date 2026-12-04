#pragma once
#include <cstdint>
namespace dc {
void logMemory(const char* stage,bool graphics=false);
struct TimingWindow {
    uint64_t updateUs, renderUs, swapUs, inputUs, frameUs, waitUs, droppedTicks;
    uint64_t updateMaxUs, renderMaxUs, swapMaxUs, inputMaxUs, frameMaxUs;
    unsigned updateCount, renderCount, swapCount, inputCount, frameCount, waitCount;
    unsigned logicalSteps, presentations;
    uint64_t subsystemsUs[9], subsystemMaxUs[9], subsystemMinUs[9];
    uint32_t subsystemCount[9];
    uint32_t drawCalls, stateCalls, textureUploads;
    uint32_t groupDrawCalls[9];
    uint32_t groupTextureIds[9][16], groupTextureCounts[9];
    uint32_t groupTextureBeginCounts[9][16];
};
enum RenderGroup { RenderNone, RenderScene, RenderEnemies, RenderHero, RenderHudText, RenderHud, RenderPowerups, RenderProjectiles, RenderEffects, RenderGroupCount };
void timingBeginRenderGroup(RenderGroup group);
void timingEndRenderGroup(RenderGroup group, uint64_t elapsedUs);
void timingCountDrawCall(uint32_t boundTexture);
uint32_t timingCurrentTexture();
void timingCountStateCall();
void timingCountTextureUpload();
void timingRecordTextureBind(uint32_t id);
void timingRecordUpdate(uint64_t us);
void timingRecordRender(uint64_t us);
void timingRecordSwap(uint64_t us);
void timingRecordInput(uint64_t us);
void timingRecordFrame(uint64_t us);
void timingRecordWait(uint64_t us);
void timingRecordDropped(uint64_t ticks);
void timingRecordLogicalStep();
void timingRecordPresentation();
TimingWindow timingTakeWindow();
void timingResetWindow();
float timingCalibrateTimerReadCost();
}
