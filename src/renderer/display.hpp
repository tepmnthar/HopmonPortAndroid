#pragma once
#include <SDL3/SDL.h>
#if defined(__ANDROID__) && !defined(HOPMON_GLES)
#define HOPMON_GLES 1
#endif
#ifdef HOPMON_GLES
#include <GLES3/gl3.h>
#else
#include <SDL3/SDL_opengl.h>
#include <SDL3/SDL_opengl_glext.h>
#endif

#include "viewport.hpp"

struct Display : Viewport {
    void begin(int pixelsX, int pixelsY);
    void end();
    void release();
    void contextLost();

  private:
    GLuint fbo = 0, textures[2]{};
    PFNGLBINDFRAMEBUFFERPROC bindFramebuffer{};
    PFNGLBLITFRAMEBUFFERPROC blitFramebuffer{};
    PFNGLDELETEFRAMEBUFFERSPROC deleteFramebuffers{};
    void createTarget();
};

extern Display display;
