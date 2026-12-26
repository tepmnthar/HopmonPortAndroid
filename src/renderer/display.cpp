#include "display.hpp"

Display display;

void Display::begin(int pixelsX, int pixelsY) {
    layout(pixelsX, pixelsY);
    glDisable(GL_SCISSOR_TEST);
    if (w != width || h != height) {
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    if (mode == Original) {
        if (!fbo)
            createTarget();
        bindFramebuffer(GL_FRAMEBUFFER, fbo);
        glViewport(0, 0, 640, 480);
    } else {
        glViewport(x, y, w, h);
        glScissor(x, y, w, h);
        glEnable(GL_SCISSOR_TEST);
    }
}

void Display::end() {
    glDisable(GL_SCISSOR_TEST);
    if (mode == Original) {
        bindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
        blitFramebuffer(0, 0, 640, 480, x, y, x + w, y + h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        bindFramebuffer(GL_FRAMEBUFFER, 0);
    }
}

void Display::release() {
    if (fbo)
        deleteFramebuffers(1, &fbo);
    if (textures[0])
        glDeleteTextures(2, textures);
    contextLost();
}

void Display::contextLost() {
    fbo = textures[0] = textures[1] = 0;
}

#ifndef HOPMON_GLES
template <class T> static T load(const char* name) {
    auto fn = SDL_GL_GetProcAddress(name);
    if (!fn)
        fn = SDL_GL_GetProcAddress((std::string(name) + "EXT").c_str());
    if (!fn)
        throw std::runtime_error(std::string("Original mode requires ") + name);
    return reinterpret_cast<T>(fn);
}
#endif

void Display::createTarget() {
#ifdef HOPMON_GLES
    bindFramebuffer = glBindFramebuffer;
    blitFramebuffer = glBlitFramebuffer;
    deleteFramebuffers = glDeleteFramebuffers;
    auto gen = glGenFramebuffers;
    auto attach = glFramebufferTexture2D;
    auto status = glCheckFramebufferStatus;
#else
    bindFramebuffer = load<PFNGLBINDFRAMEBUFFERPROC>("glBindFramebuffer");
    blitFramebuffer = load<PFNGLBLITFRAMEBUFFERPROC>("glBlitFramebuffer");
    deleteFramebuffers = load<PFNGLDELETEFRAMEBUFFERSPROC>("glDeleteFramebuffers");
    auto gen = load<PFNGLGENFRAMEBUFFERSPROC>("glGenFramebuffers");
    auto attach = load<PFNGLFRAMEBUFFERTEXTURE2DPROC>("glFramebufferTexture2D");
    auto status = load<PFNGLCHECKFRAMEBUFFERSTATUSPROC>("glCheckFramebufferStatus");
#endif
    gen(1, &fbo);
    bindFramebuffer(GL_FRAMEBUFFER, fbo);
    glGenTextures(2, textures);
    for (int i = 0; i < 2; ++i) {
        glBindTexture(GL_TEXTURE_2D, textures[i]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D, 0, i ? GL_DEPTH_COMPONENT24 : GL_RGBA8, 640, 480, 0,
                     i ? GL_DEPTH_COMPONENT : GL_RGBA, i ? GL_UNSIGNED_INT : GL_UNSIGNED_BYTE, nullptr);
        attach(GL_FRAMEBUFFER, i ? GL_DEPTH_ATTACHMENT : GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textures[i], 0);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    if (status(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        throw std::runtime_error("Cannot allocate the 640x480 framebuffer");
}
