#pragma once

#include <EGL/egl.h>
#include <GL/gl.h>

struct WayBackend;

struct WayBackend* backend_start(void);
void backend_update(struct WayBackend *backend, GLuint one_client_texture);
void backend_end(struct WayBackend *backend);

// kind of a weird function for the purpose of cvting dmabufs to textures for
// rendering
EGLDisplay backend_get_display(struct WayBackend *backend);
