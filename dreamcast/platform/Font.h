#pragma once
#ifdef HAVE_CONFIG_H
#include <chromium-bsu-config.h>
#endif
#include <ft2build.h>
#include FT_FREETYPE_H
#include <GL/gl.h>
#include <map>
namespace dc {
class Font {
    struct Glyph { GLuint texture; unsigned index; int width,height,left,top; float advance,u0,v0,u1,v1; };
    GLuint asciiAtlas=0;
    FT_Library library=nullptr;
    FT_Face face=nullptr;
    std::map<unsigned,Glyph> glyphs;
    void loadAsciiAtlas();
    Glyph rasterize(unsigned codepoint);
    Glyph& glyph(unsigned codepoint);
    float layout(const char* text,int length,bool draw);
public:
    Font();
    ~Font();
    void render(const char* text,int length);
    float advance(const char* text,int length);
    float lineHeight() const;
};
}
