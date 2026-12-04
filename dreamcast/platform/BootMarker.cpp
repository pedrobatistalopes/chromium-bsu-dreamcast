#include "BootMarker.h"
#include <chromium-bsu-config.h>

#include <kos.h>
#include <kos/dbglog.h>
#include <dc/video.h>
#include <GL/gl.h>
#include <GL/glkos.h>
#include <cstdio>

#ifndef CHROMIUM_BOOT_DIAGNOSTICS
#define CHROMIUM_BOOT_DIAGNOSTICS 0
#endif
#ifndef CHROMIUM_BOOT_VISUALS
#define CHROMIUM_BOOT_VISUALS 0
#endif

namespace dc {
#if CHROMIUM_BOOT_DIAGNOSTICS
#if CHROMIUM_BOOT_VISUALS
static bool framebufferReady = false;
#endif

void bootMarker(unsigned milestone, const char *label, bool glReady) {
#if CHROMIUM_BOOT_VISUALS
    static const float colors[][3] = {
        {0.0f, 0.0f, 0.0f},
        {1.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f},
        {0.0f, 0.0f, 1.0f},
        {1.0f, 1.0f, 0.0f},
        {1.0f, 0.0f, 1.0f},
        {0.0f, 1.0f, 1.0f},
        {1.0f, 0.5f, 0.0f},
        {0.5f, 0.0f, 1.0f},
        {0.5f, 1.0f, 0.0f},
        {1.0f, 1.0f, 1.0f}
    };
    const unsigned colorIndex = milestone <= 10 ? milestone
        : milestone == 11 ? 6
        : milestone == 12 ? 4
        : milestone == 13 ? 2
        : milestone == 14 ? 5 : 0;
#endif
    dbglog(DBG_NOTICE, "[boot-marker:%u] %s\n", milestone, label);

#if CHROMIUM_BOOT_VISUALS
    if(glReady) {
        const float *color = colors[colorIndex];
        glClearColor(color[0], color[1], color[2], 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glKosSwapBuffers();
    } else {
        if(!framebufferReady) {
            vid_set_mode(DM_640x480, PM_RGB565);
            framebufferReady = true;
        }
        static const uint16_t rgb565[] = {
            0x0000, 0xf800, 0x07e0, 0x001f, 0xffe0, 0xf81f,
            0x07ff, 0xfd20, 0x801f, 0x87e0, 0xffff
        };
        volatile uint16_t *screen = static_cast<volatile uint16_t *>(vram_s);
        const uint16_t pixel = rgb565[colorIndex];
        for(unsigned i = 0; i < 640u * 480u; ++i) screen[i] = pixel;
    }
    thd_sleep(1200);
#else
    (void)glReady;
#endif
}
#if CHROMIUM_BOOT_VISUALS
static void drawNumber(volatile uint16_t *screen, int value, int y, uint16_t color) {
    static const uint8_t glyphs[11][7] = {
        {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14},
        {14,17,1,2,4,8,31}, {30,1,1,14,1,1,30},
        {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
        {6,8,16,30,17,17,14}, {31,1,2,4,8,8,8},
        {14,17,17,14,17,17,14}, {14,17,17,15,1,2,12},
        {0,0,0,31,0,0,0}
    };
    char text[16];
    std::snprintf(text, sizeof(text), "%d", value);
    const int scale = 8, charWidth = 6 * scale;
    int length = 0;
    while(text[length]) ++length;
    int x0 = (640 - length * charWidth) / 2;
    for(int c = 0; c < length; ++c) {
        int digit = text[c] == '-' ? 10 : text[c] - '0';
        for(int row = 0; row < 7; ++row)
            for(int col = 0; col < 5; ++col)
                if(glyphs[digit][row] & (1u << (4 - col)))
                    for(int dy = 0; dy < scale; ++dy)
                        for(int dx = 0; dx < scale; ++dx)
                            screen[(y + row * scale + dy) * 640 + x0 + c * charWidth + col * scale + dx] = color;
    }
}
void bootDiagnostic(unsigned milestone, int result, const char *label) {
    dbglog(DBG_NOTICE, "[cd-audit:%u] result=%d %s\n", milestone, result, label);
    if(!framebufferReady) {
        vid_set_mode(DM_640x480, PM_RGB565);
        framebufferReady = true;
    }
    volatile uint16_t *screen = static_cast<volatile uint16_t *>(vram_s);
    for(unsigned i = 0; i < 640u * 480u; ++i) screen[i] = 0;
    drawNumber(screen, static_cast<int>(milestone), 145, 0xffff);
    drawNumber(screen, result, 245, result < 0 ? 0xf800 : result == 0 ? 0x07e0 : 0x07ff);
    thd_sleep(750);
}
#else
void bootDiagnostic(unsigned milestone, int result, const char *label) {
    dbglog(DBG_NOTICE, "[cd-audit:%u] result=%d %s\n", milestone, result, label);
}
#endif
__attribute__((constructor(101))) static void markBeforeGlobalConstructors() {
    bootMarker(11,"KOS startup completed; earliest application constructor",false);
}
#else
void bootMarker(unsigned, const char *, bool) {}
void bootDiagnostic(unsigned, int, const char *) {}
#endif
}
