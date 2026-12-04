#pragma once
namespace dc {
// Prepare once per title mesh, then reuse for all its vertices.
struct SphereMap {
    float modelview[16];
    float normal[9];
    bool valid;
};
void prepareSphereMap(const float* matrix, SphereMap& map);
void sphereUV(const SphereMap& map, const float* position, const float* normal, float* uv);
// Convenience entry point for callers without a prepared mesh transform.
void sphereUV(const float* matrix, const float* position, const float* normal, float* uv);
}
