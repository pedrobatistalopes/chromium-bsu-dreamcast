// Dreamcast-only GLdc include adapter, 2026-11-11.
#pragma once
#include_next <GL/gl.h>
#include <GL/glext.h> // make GL_CLAMP_TO_EDGE visible consistently in all original modules
#ifdef CHROMIUM_DREAMCAST
void dcBindTexture(GLenum target, GLuint texture);
void dcRetainTexture(GLuint texture);
void dcDeleteTextures(GLsizei count, const GLuint* textures);
void dcTextureBorderColor(const GLfloat* color);
#ifndef DC_GL_IMPLEMENTATION
#define glBindTexture dcBindTexture
#define glDeleteTextures dcDeleteTextures
#endif
#endif
