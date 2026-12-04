// Host-side pixel validation tool, never linked into the Dreamcast game.
#include "TexturePixels.h"
#include "SphereMap.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
int main(int argc,char** argv) {
    if(argc==2 && std::strcmp(argv[1], "--sphere-batch")==0) {
        float record[22],uv[2];
        while(std::fread(record,sizeof(float),22,stdin)==22) {
            dc::SphereMap map;
            dc::prepareSphereMap(record,map);
            dc::sphereUV(map,record+16,record+19,uv);
            float direct[2];
            dc::sphereUV(record,record+16,record+19,direct);
            for(int i=0;i<2;++i) if(std::fabs(uv[i]-direct[i])>1e-6f) return 6;
            std::fwrite(uv,sizeof(float),2,stdout);
        }
        return 0;
    }
    if(argc==2) {
        float m[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,-5,1};
        float p[3]={0,0,0}, n[3]={0,0,1}, uv[2];
        dc::sphereUV(m,p,n,uv);
        if(std::fabs(uv[0]-.5f)>1e-6f || std::fabs(uv[1]-.5f)>1e-6f) return 1;
        // rotated eye normal (45 degrees around Y) gives reflection +X.
        m[0]=m[10]=std::sqrt(.5f);m[2]=-m[0];m[8]=m[0];
        dc::sphereUV(m,p,n,uv);
        if(std::fabs(uv[0]-(.5f+std::sqrt(.125f)))>1e-5f) return 2;
        // inverse-transpose with nonuniform scale must still produce unit reflection.
        m[0]*=2;m[2]*=2;m[5]=3;
        dc::sphereUV(m,p,n,uv);
        if(!std::isfinite(uv[0]) || uv[0]<0 || uv[0]>1) return 3;
        return 0;
    }
    if(argc!=5) return 4;
    dc::Pixels image; std::string error;
    if(!dc::decodePNG(argv[1],image,error)) { std::fprintf(stderr,"%s\n",error.c_str());return 5; }
    dc::applyAlpha(image,dc::AlphaMode(std::atoi(argv[2])));
    dc::Pixels storage=dc::prepareStorage(image,std::atoi(argv[3])!=0,std::atoi(argv[4])!=0);
    unsigned dims[4]={image.width,image.height,storage.width,storage.height};
    std::fwrite(dims,sizeof(unsigned),4,stdout);
    std::fwrite(image.rgba.data(),1,image.rgba.size(),stdout);
    std::fwrite(storage.rgba.data(),1,storage.rgba.size(),stdout);
}
