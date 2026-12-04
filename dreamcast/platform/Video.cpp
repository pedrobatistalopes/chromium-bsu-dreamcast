// Native KOS/GLdc ownership. Never initializes SDL video or a second PVR.
#include "Video.h"
#include "BootMarker.h"
#include <dc/video.h>
#include <GL/glkos.h>
namespace dc {
static bool active = false;
bool videoInit() {
    if(active) return true;
    vid_set_mode(DM_640x480, PM_RGB565); // KOS cable-aware mode
    bootMarker(6,"KOS video mode selected; entering GLdc initialization",false);
    GLdcConfig config;
    glKosInitConfig(&config);
    config.autosort_enabled = GL_FALSE; // preserve original GL draw order/depth
    config.fsaa_enabled = GL_FALSE;
    glKosInitEx(&config); // GLdc is the sole PVR initializer
    active = true;
    bootMarker(7,"GLdc initialized",true);
    return true; // GLdc init is void; actual boot still needs runtime validation
}
void videoSwap() { if(active) glKosSwapBuffers(); }
void videoShutdown() { if(active) { glKosShutdown(); active = false; } }
}
