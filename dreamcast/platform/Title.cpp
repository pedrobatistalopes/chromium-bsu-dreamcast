#define DC_GL_IMPLEMENTATION
#include <GL/gl.h>
#include "Title.h"
#include "SphereMap.h"
#include <array>
#include <map>

namespace dc {
TitleMesh::TitleMesh(const float (*face)[3], const float (*bevel)[3],
                     const float (*rear)[3], const float (*rearBevel)[3],
                     const float (*side)[3]) {
    std::map<std::array<float,6>,uint16_t> unique;
    const auto append = [&](const float (*data)[3]) {
        for(; (*data)[0]<=100.0f; data+=2) {
            const float* position=data[0];
            const float* normal=data[1];
            const std::array<float,6> key={
                position[0],position[1],position[2],normal[0],normal[1],normal[2]
            };
            const auto entry=unique.emplace(key,uint16_t(vertices.size()));
            if(entry.second) vertices.push_back({position,normal,{0,0}});
            indices.push_back(entry.first->second);
        }
    };
    append(face);
    append(bevel);
    frontVertices=vertices.size();
    frontIndices=indices.size();
    append(rear);
    append(rearBevel);
    append(side);
}

void TitleMesh::draw(bool full) {
    float modelview[16];
    SphereMap sphereMap;
    glGetFloatv(GL_MODELVIEW_MATRIX,modelview);
    prepareSphereMap(modelview,sphereMap);

    const std::size_t vertexCount=full?vertices.size():frontVertices;
    for(std::size_t i=0;i<vertexCount;++i) {
        auto& vertex=vertices[i];
        sphereUV(sphereMap,vertex.position,vertex.normal,vertex.uv);
    }

    const std::size_t indexCount=full?indices.size():frontIndices;
    glBegin(GL_TRIANGLES);
    for(std::size_t i=0;i<indexCount;++i) {
        const auto& vertex=vertices[indices[i]];
        glTexCoord2fv(vertex.uv);
        glVertex3fv(vertex.position);
    }
    glEnd();
}
}
