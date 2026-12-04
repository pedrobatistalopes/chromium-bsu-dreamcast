#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace dc {
class TitleMesh {
    struct Vertex {
        const float* position;
        const float* normal;
        float uv[2];
    };
    std::vector<Vertex> vertices;
    std::vector<uint16_t> indices;
    std::size_t frontVertices=0;
    std::size_t frontIndices=0;

public:
    TitleMesh(const float (*face)[3], const float (*bevel)[3],
              const float (*rear)[3], const float (*rearBevel)[3],
              const float (*side)[3]);
    void draw(bool full);
};
}
