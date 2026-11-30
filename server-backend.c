#include <stdlib.h>
#include <drm/drm_fourcc.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GL/gl.h>


#include "server-backend.h"
#include "common.h"

struct WayBackend {
    struct Global client;
};


struct WayBackend* backend_start(void) {
    struct WayBackend *backend = calloc(1, sizeof *backend);
    backend->client.is_running = true;
    backend->client.width = 800;
    backend->client.height = 800;

    init_connect(&backend->client);
    init_egl(&backend->client);
    return backend;
}
void backend_end(struct WayBackend *backend) {
    deinit_disconnect(&backend->client);
    free(backend);
}
void backend_update(struct WayBackend *backend, GLuint one_client_tex) {
    glViewport(0, 0, backend->client.width, backend->client.height);
    glClearColor(0.95f, 0.95f, 0.95f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Configure texture
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBindTexture(GL_TEXTURE_2D, one_client_tex);

    // Draw a rectangle(maybe textured) in the middle of the winodw
    glBegin(GL_TRIANGLES); // should be quads
        glTexCoord2d(1.0, 1.0);
        glVertex2d(0.5, 0.5);
        glTexCoord2d(1.0, 0.0);
        glVertex2d(0.5, -0.5);
        glTexCoord2d(0.0, 0.0);
        glVertex2d(-0.5, -0.5);

        glTexCoord2d(0.0, 0.0);
        glVertex2d(-0.5, -0.5);
        glTexCoord2d(0.0, 1.0);
        glVertex2d(-0.5, 0.5);
        glTexCoord2d(1.0, 1.0);
        glVertex2d(0.5, 0.5);
    glEnd();

    eglSwapBuffers(backend->client.egl_display, backend->client.egl_surface);

    wl_display_flush(backend->client.display);
}
EGLDisplay backend_get_display(struct WayBackend *backend) {
    // kinda a messed up function anyways
    return backend->client.egl_display;
}
