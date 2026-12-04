// FreeType raster glyphs through the original Text interface; no FTGL/readback.
#include "Font.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>
namespace {
struct TextureState {
    GLint mode=GL_MODELVIEW,bound=0,unpack=4;
    GLfloat matrix[16];
    GLboolean enabled;
    TextureState() {
        glGetIntegerv(GL_MATRIX_MODE,&mode);glGetIntegerv(GL_TEXTURE_BINDING_2D,&bound);
        glGetIntegerv(GL_UNPACK_ALIGNMENT,&unpack);glGetFloatv(GL_TEXTURE_MATRIX,matrix);
        // GLdc does not implement GL_TEXTURE_2D in glIsEnabled(). Query the
        // actual boolean state so text does not disable subsequent HUD draws.
        glGetBooleanv(GL_TEXTURE_2D,&enabled);
    }
    ~TextureState() {
        glBindTexture(GL_TEXTURE_2D,bound);glPixelStorei(GL_UNPACK_ALIGNMENT,unpack);
        glMatrixMode(GL_TEXTURE);glLoadMatrixf(matrix);glMatrixMode(mode);
        if(!enabled) glDisable(GL_TEXTURE_2D);
    }
};
unsigned nextUTF8(const unsigned char*& p,const unsigned char* end) {
    unsigned ch=*p++;
    if(ch<128) return ch;
    unsigned need=0,minimum=0;
    if((ch&0xe0)==0xc0){need=1;ch&=31;minimum=128;}
    else if((ch&0xf0)==0xe0){need=2;ch&=15;minimum=2048;}
    else if((ch&0xf8)==0xf0){need=3;ch&=7;minimum=65536;}
    else return 0xfffd;
    for(unsigned i=0;i<need;++i){if(p==end || (*p&0xc0)!=0x80) return 0xfffd;ch=(ch<<6)|(*p++&63);}
    return ch<minimum || ch>0x10ffff || (ch>=0xd800&&ch<=0xdfff) ? 0xfffd : ch;
}
void copyBitmap(const FT_Bitmap& bitmap,unsigned char* target,int stride) {
    const int pitch=bitmap.pitch;
    for(unsigned y=0;y<bitmap.rows;++y) {
        const auto* row=bitmap.buffer+(pitch>=0?y*pitch:(bitmap.rows-1-y)*-pitch);
        for(unsigned x=0;x<bitmap.width;++x) {
            auto* pixel=target+(y*stride+x)*4;
            pixel[0]=pixel[1]=pixel[2]=255;
            pixel[3]=row[x];
        }
    }
}

GLuint uploadTexture(int width,int height,const unsigned char* rgba) {
    TextureState saved;
    GLuint texture=0;
    glGenTextures(1,&texture);
    glBindTexture(GL_TEXTURE_2D,texture);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA4,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
    const GLenum error=glGetError();
    if(!texture || error) {
        if(texture) glDeleteTextures(1,&texture);
        throw std::runtime_error("FreeType glyph GLdc upload failed");
    }
    return texture;
}

}
namespace dc {
Font::Font() {
    const char* path="/cd/fonts/DejaVuSans-Bold.ttf";
    if(FT_Init_FreeType(&library)) throw std::runtime_error("FreeType initialization failed");
    if(FT_New_Face(library,path,0,&face)) {
        FT_Done_FreeType(library);library=nullptr;
        throw std::runtime_error("Missing font /cd/fonts/DejaVuSans-Bold.ttf");
    }
    if(FT_Set_Pixel_Sizes(face,0,24)) {FT_Done_Face(face);FT_Done_FreeType(library);throw std::runtime_error("FreeType face size failed");}
    std::printf("[text] FreeType %d.%d.%d, DejaVuSans-Bold 24px, UTF-8\n",FREETYPE_MAJOR,FREETYPE_MINOR,FREETYPE_PATCH);

    try {
        loadAsciiAtlas();
    } catch(...) {
        FT_Done_Face(face);
        FT_Done_FreeType(library);
        throw;
    }
}
Font::~Font() {
    for(const auto& item:glyphs) {
        GLuint texture=item.second.texture;
        if(texture && texture!=asciiAtlas) glDeleteTextures(1,&texture);
    }
    if(asciiAtlas) glDeleteTextures(1,&asciiAtlas);
    FT_Done_Face(face);FT_Done_FreeType(library);
}

Font::Glyph Font::rasterize(unsigned ch) {
    const unsigned index=FT_Get_Char_Index(face,ch);
    if(!index) std::fprintf(stderr,"[text] missing U+%04x, showing .notdef\n",ch);
    if(FT_Load_Glyph(face,index,FT_LOAD_RENDER)) throw std::runtime_error("FreeType glyph rasterization failed");
    const FT_GlyphSlot slot=face->glyph;
    return {0,index,int(slot->bitmap.width),int(slot->bitmap.rows),
            slot->bitmap_left,slot->bitmap_top,float(slot->advance.x)/64,0,0,0,0};
}

void Font::loadAsciiAtlas() {
    constexpr int width=256;
    int x=1,y=1,rowHeight=0;
    std::vector<unsigned char> rgba;
    for(unsigned ch=32;ch<=126;++ch) {
        Glyph g=rasterize(ch);
        if(g.width && g.height) {
            if(x+g.width>=width) {
                x=1;
                y+=rowHeight+2;
                rowHeight=0;
            }
            rowHeight=std::max(rowHeight,g.height);
            rgba.resize(size_t(y+rowHeight+1)*width*4);
            copyBitmap(face->glyph->bitmap,rgba.data()+(y*width+x)*4,width);
            g.u0=float(x)/width;
            g.u1=float(x+g.width)/width;
            g.v0=float(y);
            g.v1=float(y+g.height);
            x+=g.width+2;
        }
        glyphs.emplace(ch,g);
    }
    int height=8;
    while(height<y+rowHeight+1) height*=2;
    rgba.resize(size_t(width)*height*4);
    asciiAtlas=uploadTexture(width,height,rgba.data());
    for(auto& item:glyphs) {
        Glyph& g=item.second;
        if(g.width && g.height) {
            g.texture=asciiAtlas;
            g.v0/=height;
            g.v1/=height;
        }
    }
    std::printf("[text] printable ASCII atlas %dx%d\n",width,height);
}

Font::Glyph& Font::glyph(unsigned ch) {
    const auto it=glyphs.find(ch);
    if(it!=glyphs.end()) return it->second;
    Glyph g=rasterize(ch);
    if(g.width && g.height) {
        int w=8,h=8;
        while(w<g.width) w*=2;
        while(h<g.height) h*=2;
        std::vector<unsigned char> rgba(size_t(w)*h*4);
        copyBitmap(face->glyph->bitmap,rgba.data(),w);
        g.texture=uploadTexture(w,h,rgba.data());
        g.u1=float(g.width)/w;
        g.v1=float(g.height)/h;
    }
    return glyphs.emplace(ch,g).first->second;
}
float Font::layout(const char* text,int length,bool draw) {
    if(!text || length==0)return 0;
    size_t bytes=std::strlen(text);if(length>=0)bytes=std::min(bytes,size_t(length));
    const unsigned char* p=reinterpret_cast<const unsigned char*>(text);const unsigned char* end=p+bytes;
    float pen=0;unsigned previous=0;
    GLuint batch=0;
    while(p<end){
        const unsigned ch=nextUTF8(p,end);
        if(batch && glyphs.find(ch)==glyphs.end()) {
            glEnd();
            batch=0;
        }
        Glyph& g=glyph(ch);
        if(previous && g.index && FT_HAS_KERNING(face)) {FT_Vector k;FT_Get_Kerning(face,previous,g.index,FT_KERNING_DEFAULT,&k);pen+=float(k.x)/64;}
        if(draw && g.texture){
            if(batch!=g.texture) {
                if(batch) glEnd();
                batch=g.texture;
                glBindTexture(GL_TEXTURE_2D,batch);
                glBegin(GL_QUADS);
            }
            const float x=pen+g.left,y=g.top;
            glTexCoord2f(g.u0,g.v0);glVertex3f(x,y,0);
            glTexCoord2f(g.u0,g.v1);glVertex3f(x,y-g.height,0);
            glTexCoord2f(g.u1,g.v1);glVertex3f(x+g.width,y-g.height,0);
            glTexCoord2f(g.u1,g.v0);glVertex3f(x+g.width,y,0);
        }
        pen+=g.advance;previous=g.index;
    }
    if(batch) glEnd();
    return pen;
}
void Font::render(const char* text,int length) {TextureState saved;glEnable(GL_TEXTURE_2D);layout(text,length,true);}
float Font::advance(const char* text,int length){return layout(text,length,false);}
float Font::lineHeight() const {return float(face->size->metrics.height)/64;}
}
