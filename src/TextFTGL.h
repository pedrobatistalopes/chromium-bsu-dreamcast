/*
 * Copyright 2009 Paul Wise
 * Dreamcast adaptation 2026-11-11: FreeType textured glyph backend.
 *
 * "Chromium B.S.U." is free software; you can redistribute
 * it and/or use it and/or modify it under the terms of the
 * "Clarified Artistic License"
 */
#ifndef TextFTGL_h
#define TextFTGL_h

#ifdef HAVE_CONFIG_H
#include <chromium-bsu-config.h>
#endif

#ifdef TEXT_DREAMCAST
#include "Text.h"
namespace dc { class Font; }
class TextFTGL:public Text {
    dc::Font* font;
public:
    TextFTGL();
    ~TextFTGL() override;
    void Render(const char*,int=-1) override;
    float Advance(const char*,int=-1) override;
    float LineHeight(const char* = " ",int=-1) override;
};
#elif defined(TEXT_FTGL)

#include <FTGL/ftgl.h>

#include "Text.h"

/**
 * Use FTGL for rendering text in OpenGL
 */
//====================================================================
class TextFTGL : public Text
{
public:

	TextFTGL();
	virtual ~TextFTGL();

	virtual void Render(const char*, const int = -1);
	virtual float Advance(const char*, const int = -1);

	virtual float LineHeight(const char*, const int = -1);

private:
	FTFont *ftFont;
	const char* fontFile;

	const char* findFont();

};

#endif // TEXT_FTGL

#endif // TextFTGL_h
