#include "SphereMap.h"
#include <cmath>
namespace dc {
static void normalize(float* v) {
    float len = std::sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);
    if(len > 0) {
        const float invLen=1.0f/len;
        for(int i=0;i<3;++i) v[i]*=invLen;
    }
}
void prepareSphereMap(const float* m, SphereMap& map) {
    for(int i=0;i<16;++i) map.modelview[i]=m[i];
    // Cofactor matrix / determinant = inverse transpose of upper-left 3x3.
    float co[9] = {
        m[5]*m[10]-m[9]*m[6], m[9]*m[2]-m[1]*m[10], m[1]*m[6]-m[5]*m[2],
        m[8]*m[6]-m[4]*m[10], m[0]*m[10]-m[8]*m[2], m[4]*m[2]-m[0]*m[6],
        m[4]*m[9]-m[8]*m[5], m[8]*m[1]-m[0]*m[9], m[0]*m[5]-m[4]*m[1]
    };
    float det = m[0]*co[0]+m[4]*co[1]+m[8]*co[2];
    map.valid=std::fabs(det)>=1e-12f;
    if(!map.valid) return;
    for(int i=0;i<9;++i) map.normal[i]=co[i]/det;
}
void sphereUV(const SphereMap& map, const float* p, const float* n, float* uv) {
    if(!map.valid) { uv[0]=uv[1]=0.5f; return; }
    const float* m=map.modelview;
    float eye[3];
    for(int i=0;i<3;++i) eye[i]=m[i]*p[0]+m[4+i]*p[1]+m[8+i]*p[2]+m[12+i];
    normalize(eye);
    float normal[3];
    for(int i=0;i<3;++i) normal[i]=map.normal[i*3]*n[0]+map.normal[i*3+1]*n[1]+map.normal[i*3+2]*n[2];
    normalize(normal);
    float dot=eye[0]*normal[0]+eye[1]*normal[1]+eye[2]*normal[2];
    float r[3]; for(int i=0;i<3;++i) r[i]=eye[i]-2*normal[i]*dot;
    float scale=2*std::sqrt(r[0]*r[0]+r[1]*r[1]+(r[2]+1)*(r[2]+1));
    const float invScale=scale>1e-8f ? 1.0f/scale : 0.0f;
    uv[0]=r[0]*invScale+0.5f;
    uv[1]=r[1]*invScale+0.5f;
}
void sphereUV(const float* m, const float* p, const float* n, float* uv) {
    SphereMap map;
    prepareSphereMap(m,map);
    sphereUV(map,p,n,uv);
}
}
