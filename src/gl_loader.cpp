#include "gl_loader.h"

namespace GL {

PFNGLGENFRAMEBUFFERSPROC ptr_glGenFramebuffers = nullptr;
PFNGLBINDFRAMEBUFFERPROC ptr_glBindFramebuffer = nullptr;
PFNGLGENRENDERBUFFERSPROC ptr_glGenRenderbuffers = nullptr;
PFNGLBINDRENDERBUFFERPROC ptr_glBindRenderbuffer = nullptr;
PFNGLRENDERBUFFERSTORAGEPROC ptr_glRenderbufferStorage = nullptr;
PFNGLFRAMEBUFFERRENDERBUFFERPROC ptr_glFramebufferRenderbuffer = nullptr;
PFNGLFRAMEBUFFERTEXTURE2DPROC ptr_glFramebufferTexture2D = nullptr;
PFNGLDELETEFRAMEBUFFERSPROC ptr_glDeleteFramebuffers = nullptr;
PFNGLDELETERENDERBUFFERSPROC ptr_glDeleteRenderbuffers = nullptr;

bool Init()
{
    ptr_glGenFramebuffers = (PFNGLGENFRAMEBUFFERSPROC)SDL_GL_GetProcAddress("glGenFramebuffers");
    ptr_glBindFramebuffer = (PFNGLBINDFRAMEBUFFERPROC)SDL_GL_GetProcAddress("glBindFramebuffer");
    ptr_glGenRenderbuffers = (PFNGLGENRENDERBUFFERSPROC)SDL_GL_GetProcAddress("glGenRenderbuffers");
    ptr_glBindRenderbuffer = (PFNGLBINDRENDERBUFFERPROC)SDL_GL_GetProcAddress("glBindRenderbuffer");
    ptr_glRenderbufferStorage = (PFNGLRENDERBUFFERSTORAGEPROC)SDL_GL_GetProcAddress("glRenderbufferStorage");
    ptr_glFramebufferRenderbuffer = (PFNGLFRAMEBUFFERRENDERBUFFERPROC)SDL_GL_GetProcAddress("glFramebufferRenderbuffer");
    ptr_glFramebufferTexture2D = (PFNGLFRAMEBUFFERTEXTURE2DPROC)SDL_GL_GetProcAddress("glFramebufferTexture2D");
    ptr_glDeleteFramebuffers = (PFNGLDELETEFRAMEBUFFERSPROC)SDL_GL_GetProcAddress("glDeleteFramebuffers");
    ptr_glDeleteRenderbuffers = (PFNGLDELETERENDERBUFFERSPROC)SDL_GL_GetProcAddress("glDeleteRenderbuffers");

    return ptr_glGenFramebuffers && ptr_glBindFramebuffer && ptr_glGenRenderbuffers &&
           ptr_glBindRenderbuffer && ptr_glRenderbufferStorage && ptr_glFramebufferRenderbuffer &&
           ptr_glFramebufferTexture2D && ptr_glDeleteFramebuffers && ptr_glDeleteRenderbuffers;
}

}
