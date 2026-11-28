#include <stdlib.h>
#include <stdio.h>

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
void backend_update(struct WayBackend *backend) {
    static int32_t cntr = 0;

    printf("serial from backend update %d\n", cntr++);

    glViewport(0, 0, backend->client.width, backend->client.height);
    glClearColor(0.95f, 0.95f, 0.95f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Draw a red and blue triangle center-ish
    glBegin(GL_TRIANGLES);
        glColor3f(1.0, 0.0, 0.0);

        glVertex2d(0.5, 0.5);
        glVertex2d(0.5, -0.5);
        glVertex2d(-0.5, -0.5);

        glColor3f(0.0, 0.0, 1.0);
        glVertex2d(-0.6, -0.6);
        glVertex2d(-0.6, 0.6);
        glVertex2d(0.6, 0.6);
    glEnd();

    eglSwapBuffers(backend->client.egl_display, backend->client.egl_surface);

    wl_display_flush(backend->client.display);
}
