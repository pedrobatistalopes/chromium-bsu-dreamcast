#pragma once
#include <vector>
#include <string>
namespace dc {
// Values match ImageBlend in the original Image.h (checked by the backend).
enum AlphaMode { Solid, Alpha, Blend1, Blend2, Blend3 };
struct Pixels {
    unsigned width = 0, height = 0;
    std::vector<unsigned char> rgba;
};
bool decodePNG(const char* path, Pixels& out, std::string& error);
void applyAlpha(Pixels& image, AlphaMode mode);
// Padding keeps original pixels/UV scale; repeated sub-8 textures are resampled.
Pixels prepareStorage(const Pixels& image, bool repeat, bool mipmaps);
unsigned powerOfTwo(unsigned n);
}
