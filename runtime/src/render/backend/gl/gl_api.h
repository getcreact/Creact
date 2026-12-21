#ifndef CREACT_RENDER_BACKEND_GL_GL_API_H
#define CREACT_RENDER_BACKEND_GL_GL_API_H

#if defined(__has_include)
#if __has_include(<glad/glad.h>)
#include <glad/glad.h>
#define CREACT_GL_ES 0
#elif __has_include(<GLES3/gl32.h>)
#include <GLES3/gl32.h>
#define CREACT_GL_ES 1
#else
#include <GL/gl.h>
#define CREACT_GL_ES 0
#endif
#else
#include <glad/glad.h>
#define CREACT_GL_ES 0
#endif

#endif
