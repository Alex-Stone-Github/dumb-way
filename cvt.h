#pragma once

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GL/gl.h>

#include "server-way.h"

struct Tex {
    EGLDisplay egl_display;
    EGLImageKHR image;
    GLuint texture;
};

void load_glext_funcs(void);

int32_t get_tex(struct ServerState *server, EGLDisplay egl_display,
        struct Tex* tex);
void tex_destroy(struct Tex *tex);
