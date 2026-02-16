#pragma once

#include <windows.h>
#include <GL/gl.h>
#include <SDL.h>

typedef void (APIENTRY *PFNGLGENFRAMEBUFFERSPROC)(GLsizei n, GLuint* framebuffers);
typedef void (APIENTRY *PFNGLBINDFRAMEBUFFERPROC)(GLenum target, GLuint framebuffer);
typedef void (APIENTRY *PFNGLGENRENDERBUFFERSPROC)(GLsizei n, GLuint* renderbuffers);
typedef void (APIENTRY *PFNGLBINDRENDERBUFFERPROC)(GLenum target, GLuint renderbuffer);
typedef void (APIENTRY *PFNGLRENDERBUFFERSTORAGEPROC)(GLenum target, GLenum internalformat, GLsizei width, GLsizei height);
typedef void (APIENTRY *PFNGLFRAMEBUFFERRENDERBUFFERPROC)(GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer);
typedef void (APIENTRY *PFNGLFRAMEBUFFERTEXTURE2DPROC)(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level);
typedef void (APIENTRY *PFNGLDELETEFRAMEBUFFERSPROC)(GLsizei n, const GLuint* framebuffers);
typedef void (APIENTRY *PFNGLDELETERENDERBUFFERSPROC)(GLsizei n, const GLuint* renderbuffers);

#ifndef GL_FRAMEBUFFER
#define GL_FRAMEBUFFER 0x8D40
#endif
#ifndef GL_RENDERBUFFER
#define GL_RENDERBUFFER 0x8D41
#endif
#ifndef GL_DEPTH_COMPONENT24
#define GL_DEPTH_COMPONENT24 0x81A6
#endif
#ifndef GL_DEPTH_ATTACHMENT
#define GL_DEPTH_ATTACHMENT 0x8D00
#endif
#ifndef GL_COLOR_ATTACHMENT0
#define GL_COLOR_ATTACHMENT0 0x8CE0
#endif

namespace GL {

bool Init();

extern PFNGLGENFRAMEBUFFERSPROC ptr_glGenFramebuffers;
extern PFNGLBINDFRAMEBUFFERPROC ptr_glBindFramebuffer;
extern PFNGLGENRENDERBUFFERSPROC ptr_glGenRenderbuffers;
extern PFNGLBINDRENDERBUFFERPROC ptr_glBindRenderbuffer;
extern PFNGLRENDERBUFFERSTORAGEPROC ptr_glRenderbufferStorage;
extern PFNGLFRAMEBUFFERRENDERBUFFERPROC ptr_glFramebufferRenderbuffer;
extern PFNGLFRAMEBUFFERTEXTURE2DPROC ptr_glFramebufferTexture2D;
extern PFNGLDELETEFRAMEBUFFERSPROC ptr_glDeleteFramebuffers;
extern PFNGLDELETERENDERBUFFERSPROC ptr_glDeleteRenderbuffers;

inline void glGenFramebuffers(GLsizei n, GLuint* framebuffers) { ptr_glGenFramebuffers(n, framebuffers); }
inline void glBindFramebuffer(GLenum target, GLuint framebuffer) { ptr_glBindFramebuffer(target, framebuffer); }
inline void glGenRenderbuffers(GLsizei n, GLuint* renderbuffers) { ptr_glGenRenderbuffers(n, renderbuffers); }
inline void glBindRenderbuffer(GLenum target, GLuint renderbuffer) { ptr_glBindRenderbuffer(target, renderbuffer); }
inline void glRenderbufferStorage(GLenum target, GLenum internalformat, GLsizei width, GLsizei height) { ptr_glRenderbufferStorage(target, internalformat, width, height); }
inline void glFramebufferRenderbuffer(GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer) { ptr_glFramebufferRenderbuffer(target, attachment, renderbuffertarget, renderbuffer); }
inline void glFramebufferTexture2D(GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level) { ptr_glFramebufferTexture2D(target, attachment, textarget, texture, level); }
inline void glDeleteFramebuffers(GLsizei n, const GLuint* framebuffers) { ptr_glDeleteFramebuffers(n, framebuffers); }
inline void glDeleteRenderbuffers(GLsizei n, const GLuint* renderbuffers) { ptr_glDeleteRenderbuffers(n, renderbuffers); }

}
