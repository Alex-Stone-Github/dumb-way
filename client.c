#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>
#include <stddef.h>
#include <stdbool.h>
#include <EGL/egl.h>
#include <GL/gl.h>
#include <wayland-client-core.h>
#include <wayland-client-protocol.h>
#include <wayland-client.h>
#include <wayland-egl.h>

#include "common.h"

int main(void) {
    printf("I am trying to connect to a server\n");
    struct Global global = {
        .is_running = true,
        .width = 800,
        .height = 800,
    };
    init_connect(&global);
    init_egl(&global);
    
    // mainloop
    printf("The client is Entering mainloop!\n");
    while (global.is_running) {
        // normal
        wl_display_dispatch_pending(global.display);

        glViewport(0, 0, global.width, global.height);
        glClearColor(0.15f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        static float rot = 0.0f;
        glRotatef(rot, 0.0f, 0.0f, 1.0f);
        rot += 0.001f;
        glBegin(GL_TRIANGLES);
            glColor3f(0.0, 1.0, 0.0);
            glVertex2d(0.0, 0.0);
            glVertex2d(0.3, 0.0);
            glVertex2d(0.3, 0.3);
            glVertex2d(0.0, 0.0);
            glVertex2d(0.0, -0.5);
            glVertex2d(-0.9, -0.3);
        glEnd();

        eglSwapBuffers(global.egl_display, global.egl_surface);
    }
    printf("Client is cleanup up now!\n");

    deinit_disconnect(&global);

    return EXIT_SUCCESS;
}
