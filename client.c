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

#include "xdg-shell-client-protocol.h"
#include "common.h"

static void dbg_init_egl(struct Global* global) {
    printf("EGL A. Getting a display\n");
    EGLint config_attributes[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
        EGL_NONE,
    };
    global->egl_display = eglGetDisplay((EGLNativeDisplayType)global->display);
    printf("Done with A\n");

    printf("EGL B initing and choosing a config\n");
    EGLint major, minor;
    eglInitialize(global->egl_display, &major, &minor);
    printf("Done EGL B getting a display\n");
    EGLint count;
    EGLConfig config;
    eglChooseConfig(global->egl_display, config_attributes, &config, 1, &count);

    printf("EGL C. Binding and API and creating a context\n");
    eglBindAPI(EGL_OPENGL_API);
    global->egl_context = eglCreateContext(global->egl_display, config, 
        EGL_NO_CONTEXT, NULL);
    printf("DONE EGL C\n");

    printf("EGL D. Creating an egl window with egl wayland\n");
    global->egl_window = wl_egl_window_create(global->surface, global->width,
        global->height);
    global->egl_surface = eglCreateWindowSurface(global->egl_display, config,
        (EGLNativeWindowType)global->egl_window, NULL);
    printf("DONE egl d\n");

    printf("EGL F. Making the context current should be tls stuff\n");
    eglMakeCurrent(global->egl_display, global->egl_surface, global->egl_surface,
        global->egl_context);
    eglSwapInterval(global->egl_display, 1);
    printf("EGL DONE F\n");
}


int main(void) {
    printf("I am trying to connect to a server\n");
    struct Global global = {
        .is_running = true,
        .width = 800,
        .height = 800,
    };
    init_connect(&global);
    dbg_init_egl(&global);
    
    // mainloop
    printf("The client is Entering mainloop!\n");
    while (global.is_running) {
        // normal
        printf("Client call dispatch pending\n");
        wl_display_dispatch_pending(global.display);
        printf("Client end call dispatch pending\n");

        printf("Client begin drawing\n");
        glViewport(0, 0, global.width, global.height);
        glClearColor(0.15f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        static float rot = 0.0f;
        glRotatef(rot, 0.0f, 0.0f, 1.0f);
        rot += 0.1f;
        glBegin(GL_TRIANGLES);
            glColor3f(0.0, 1.0, 0.0);
            glVertex2d(0.0, 0.0);
            glVertex2d(0.3, 0.0);
            glVertex2d(0.3, 0.3);
            glVertex2d(0.0, 0.0);
            glVertex2d(0.0, -0.5);
            glVertex2d(-0.9, -0.3);
        glEnd();
        printf("Client end drawing\n");

        printf("Client begin swap buffers\n");
        eglSwapBuffers(global.egl_display, global.egl_surface);
        printf("Client end swap buffers\n");
    }
    printf("Client is cleanup up now!\n");

    deinit_disconnect(&global);

    return EXIT_SUCCESS;
}
