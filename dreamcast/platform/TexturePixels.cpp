// Dreamcast PNG preparation, 2026-11-11. Original data/ remains unchanged.
#include "TexturePixels.h"
#include "lodepng.h"
#include <algorithm>
#include <cstdlib>
#include <cmath>
namespace dc {
unsigned powerOfTwo(unsigned n) { unsigned p = 8; while(p < n) p <<= 1; return p; }
bool decodePNG(const char* path, Pixels& out, std::string& error) {
    unsigned char* bytes = nullptr;
    unsigned w = 0, h = 0;
    const unsigned result = lodepng_decode32_file(&bytes, &w, &h, path);
    if(result) { error = lodepng_error_text(result); free(bytes); return false; }
    if(!w || !h || w > 1024 || h > 1024) {
        error = "PNG outside supported PVR dimensions (1..1024)"; free(bytes); return false;
    }
    out.width = w; out.height = h;
    out.rgba.assign(bytes, bytes + size_t(w)*h*4);
    free(bytes); return true;
}
void applyAlpha(Pixels& image, AlphaMode mode) {
    for(size_t p = 0; p < image.rgba.size(); p += 4) {
        unsigned sum = image.rgba[p] + image.rgba[p+1] + image.rgba[p+2];
        if(mode == Solid) image.rgba[p+3] = 255;
        else if(mode >= Blend1) image.rgba[p+3] = std::min(255u, sum / unsigned(mode - Blend1 + 1));
    }
}
Pixels prepareStorage(const Pixels& image, bool repeat, bool mipmaps) {
    Pixels out;
    out.width = powerOfTwo(image.width); out.height = powerOfTwo(image.height);
    if(mipmaps) out.width = out.height = std::max(out.width, out.height); // GLdc square mip chains
    out.rgba.resize(size_t(out.width)*out.height*4);
    for(unsigned y = 0; y < out.height; ++y) for(unsigned x = 0; x < out.width; ++x) {
        // Repeat needs an entire image per normalized UV period. Resampling only
        // applies to the single 2x128 source; clamped NPOT pixels are never resized.
        unsigned sx = repeat ? x * image.width / out.width : std::min(x, image.width-1);
        unsigned sy = repeat ? y * image.height / out.height : std::min(y, image.height-1);
        for(unsigned c=0;c<4;++c) out.rgba[(size_t(y)*out.width+x)*4+c] = image.rgba[(size_t(sy)*image.width+sx)*4+c];
    }
    return out;
}
}
