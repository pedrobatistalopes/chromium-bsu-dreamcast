#pragma once
#include "Image.h"
GLuint dcLoadImage(const char* path, ImageMipMap mip, ImageBlend alpha, GLint wrap, GLint min, GLint mag);
void dcApplyTextureMatrix(GLenum target, GLuint id);
const char* dcTextureName(GLuint id);
