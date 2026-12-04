// PNG upload and shared texture ownership for the original Image interface.
#define DC_GL_IMPLEMENTATION
#include "TextureLoader.h"
#include "TexturePixels.h"
#include <GL/glext.h>
#include <algorithm>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>
#include <utility>
namespace {
struct Texture {
    std::string path;
    ImageMipMap mip;
    ImageBlend alpha;
    GLint wrap, min, mag;
    GLuint id;
    unsigned refs;
    float scaleX, scaleY;
};
std::vector<Texture> textures;
GLuint bound = 0;
Texture* find(GLuint id) {
    for(auto& t : textures) if(t.id == id) return &t;
    return nullptr;
}
}
void dcBindTexture(GLenum target, GLuint id) {
    glBindTexture(target, id);
    // The linker wrapper applies the matrix once, including font/raw GL binds.
}
void dcApplyTextureMatrix(GLenum target, GLuint id) {
    if(target != GL_TEXTURE_2D) return;
    bound = id;
    Texture* t = find(id);
    GLint mode = GL_MODELVIEW;
    glGetIntegerv(GL_MATRIX_MODE, &mode);
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    if(t) glScalef(t->scaleX, t->scaleY, 1.0f);
    glMatrixMode(mode);
}
void dcRetainTexture(GLuint id) {
    if(!id) return;
    Texture* t = find(id);
    if(!t) throw std::runtime_error("Dreamcast: retaining unknown texture");
    ++t->refs;
}
void dcDeleteTextures(GLsizei count, const GLuint* ids) {
    for(GLsizei i=0;i<count;++i) {
        auto it = std::find_if(textures.begin(),textures.end(),[&](const Texture& t){ return t.id==ids[i]; });
        if(it != textures.end() && --it->refs) continue;
        if(it != textures.end()) textures.erase(it);
        if(bound==ids[i]) bound=0;
        GLuint id = ids[i];
        glDeleteTextures(1, &id);
    }
}
void dcTextureBorderColor(const GLfloat* color) {
    (void)color;
    Texture* t=find(bound);
    // All three original call sites address CLAMP_TO_EDGE textures. Border
    // color is unobservable in that wrap mode, including the desktop renderer.
    // Reject any future caller depending on actual border-color sampling.
    if(!t || t->wrap != GL_CLAMP_TO_EDGE)
        throw std::runtime_error("Dreamcast: sampled texture border color unsupported");
}
GLuint dcLoadImage(const char* path, ImageMipMap mip, ImageBlend alpha, GLint wrap, GLint min, GLint mag) {
    static_assert(int(IMG_SOLID)==int(dc::Solid) && int(IMG_BLEND3)==int(dc::Blend3), "Alpha enum mismatch");
    if(!path || mip<IMG_NOMIPMAPS || mip>IMG_BUILDMIPMAPS || alpha<IMG_SOLID || alpha>IMG_BLEND3) return 0;
    for(auto& t:textures) {
        if(t.path==path && t.mip==mip && t.alpha==alpha && t.wrap==wrap && t.min==min && t.mag==mag) {
            ++t.refs; dcBindTexture(GL_TEXTURE_2D,t.id); return t.id;
        }
    }
    dc::Pixels pixels;
    std::string error;
    if(!dc::decodePNG(path,pixels,error)) {
        std::fprintf(stderr,"PNG %s: %s\n",path,error.c_str()); return 0;
    }
    dc::applyAlpha(pixels,dc::AlphaMode(alpha));
    const bool repeat=wrap==GL_REPEAT;
    if(!repeat && wrap!=GL_CLAMP && wrap!=GL_CLAMP_TO_EDGE) {
        std::fprintf(stderr,"PNG %s: unsupported wrap mode\n",path); return 0;
    }
    if(wrap==GL_CLAMP) {
        static bool warned=false;
        if(!warned) {
            std::fprintf(stderr,"Dreamcast: legacy GL_CLAMP uses GLdc edge clamp; border-half-texel parity pending\n");
            warned=true;
        }
    }
    bool opaque=true;
    for(size_t i=3;i<pixels.rgba.size();i+=4) if(pixels.rgba[i]!=255) { opaque=false; break; }
    const unsigned logicalWidth=pixels.width, logicalHeight=pixels.height;
    const bool alreadyPOT=dc::powerOfTwo(logicalWidth)==logicalWidth && dc::powerOfTwo(logicalHeight)==logicalHeight;
    dc::Pixels storage;
    if(alreadyPOT && (mip==IMG_NOMIPMAPS || logicalWidth==logicalHeight))
        storage=std::move(pixels); // reuse decoded buffer for the common POT case
    else storage=dc::prepareStorage(pixels,repeat,mip!=IMG_NOMIPMAPS);
    const float sx=repeat ? 1.0f : float(logicalWidth)/storage.width;
    const float sy=repeat ? 1.0f : float(logicalHeight)/storage.height;
    pixels.rgba.clear(); pixels.rgba.shrink_to_fit(); // no resident CPU texture copy
    GLuint id=0;
    // Refuse to hide an earlier renderer error as a successful upload.
    GLenum previous=glGetError();
    if(previous!=GL_NO_ERROR) std::fprintf(stderr,"GL error before PNG upload: 0x%x\n",unsigned(previous));
    glGenTextures(1,&id); glBindTexture(GL_TEXTURE_2D,id);
    GLint unpack=4; glGetIntegerv(GL_UNPACK_ALIGNMENT,&unpack);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,wrap);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,wrap);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,min);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,mag);
    // PVR uses RGB565/ARGB4444. Keep smooth alpha, never substitute binary 1555.
    const GLint internal=opaque ? GL_RGB : GL_RGBA4;
    glTexImage2D(GL_TEXTURE_2D,0,internal,storage.width,storage.height,0,GL_RGBA,GL_UNSIGNED_BYTE,storage.rgba.data());
    if(mip!=IMG_NOMIPMAPS) glGenerateMipmap(GL_TEXTURE_2D); // RGBA-aware GLdc; avoids GLU's forced RGB
    glPixelStorei(GL_UNPACK_ALIGNMENT,unpack);
    GLenum result=glGetError();
    if(!id || result!=GL_NO_ERROR) {
        std::fprintf(stderr,"PNG upload %s: GL error 0x%x\n",path,unsigned(result));
        if(id) glDeleteTextures(1,&id);
        dcBindTexture(GL_TEXTURE_2D,0);
        return 0;
    }
    textures.push_back(Texture{path,mip,alpha,wrap,min,mag,id,1,sx,sy});
    dcBindTexture(GL_TEXTURE_2D,id);
    return id;
}
const char* dcTextureName(GLuint id){
    for(const auto& t:textures)if(t.id==id)return t.path.c_str();
    return id==0?"<unbound>":"<unregistered-or-font-atlas>";
}
