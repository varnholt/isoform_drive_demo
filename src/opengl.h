// The modern part of OpenGL: Windows only knows version 1.1, everything newer has to be asked for by name.
#pragma once
#include <GL/gl.h>

#define GL_CLAMP_TO_EDGE 0x812F
#define GL_TEXTURE0 0x84C0
#define GL_QUERY_RESULT 0x8866
#define GL_QUERY_RESULT_AVAILABLE 0x8867
#define GL_RGBA16F 0x881A
#define GL_TIME_ELAPSED 0x88BF
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_LINK_STATUS 0x8B82
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_FRAMEBUFFER 0x8D40
#define GL_RGBA8 0x8058

#ifdef TEST
#define TEST_FUNCTIONS(F)                                                                                              \
   F(void, glGetProgramiv, (GLuint, GLenum, GLint *))                                                                  \
   F(void, glGetProgramInfoLog, (GLuint, GLsizei, GLsizei *, char *))
#else
#define TEST_FUNCTIONS(F)
#endif

#define OPENGL_FUNCTIONS(F)                                                                                            \
   F(GLuint, glCreateShaderProgramv, (GLenum, GLsizei, const char **))                                                 \
   F(void, glUseProgram, (GLuint))                                                                                     \
   TEST_FUNCTIONS(F)                                                                                                   \
   F(void, glUniform4f, (GLint, float, float, float, float))                                                           \
   F(void, glActiveTexture, (GLenum))                                                                                  \
   F(void, glGenFramebuffers, (GLsizei, GLuint *))                                                                     \
   F(void, glBindFramebuffer, (GLenum, GLuint))                                                                        \
   F(void, glFramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint))                                            \
   F(void, glDrawBuffers, (GLsizei, const GLenum *))                                                                   \
   F(void, glGenQueries, (GLsizei, GLuint *))                                                                          \
   F(void, glBeginQuery, (GLenum, GLuint))                                                                             \
   F(void, glEndQuery, (GLenum))                                                                                       \
   F(void, glGetQueryObjectuiv, (GLuint, GLenum, GLuint *))                                                            \
   F(void, glGenerateMipmap, (GLenum))                                                                                 \
   F(BOOL, wglSwapIntervalEXT, (int))

#define DECLARE_POINTER(result, name, arguments) result(APIENTRY *name) arguments;
#define WRITE_NAME(result, name, arguments) #name "\0"

static struct
{
   OPENGL_FUNCTIONS(DECLARE_POINTER)
} gl;

static const char FUNCTION_NAMES[] =
    OPENGL_FUNCTIONS(WRITE_NAME); // in the order of the pointers, ends with an empty name
