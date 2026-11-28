#include <assert.h>
#include <unistd.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include <EGL/egl.h>
#include <GL/gl.h>
#include <wayland-client-core.h>
#include <wayland-client-protocol.h>
#include <wayland-client.h>
#include <wayland-egl.h>

#include <poll.h>

#include "xdg-shell-client-protocol.h"

struct Global {
    struct wl_display* display;
    struct wl_registry* registry;
    struct wl_compositor* compositor;
    struct wl_surface* surface;
    struct xdg_wm_base* wm_base;
    struct xdg_surface* xdg_surface;
    struct xdg_toplevel* xdg_toplevel;
    struct wl_egl_window* egl_window;

    EGLDisplay egl_display;
    EGLContext egl_context;
    EGLSurface egl_surface;

    bool is_running;
    bool is_configured;
    uint32_t width, height;
};


// Implementing XDG listeners
static void xdg_wm_base_ping(void *data, struct xdg_wm_base *wm_base,
                             uint32_t serial) {
  xdg_wm_base_pong(wm_base, serial);
}
static const struct xdg_wm_base_listener wm_base_listener = {
    .ping = xdg_wm_base_ping,
};
static void xdg_surface_configure(void *data, struct xdg_surface *xdg_surface,
                                  uint32_t serial) {
  // Apparently indicates this is the last configure of a sequence and we
  // properly responded to it
  struct Global *global = data;
  xdg_surface_ack_configure(xdg_surface, serial);
  global->is_configured = true;
}
static const struct xdg_surface_listener surface_listener = {
    .configure = xdg_surface_configure,
};
static void xdg_toplevel_configure(void *data, struct xdg_toplevel *toplevel,
                                   int32_t width, int32_t height,
                                   struct wl_array *states) {
  struct Global *global = data;
  if (width <= 0 || height <= 0)
    return;
  global->width = width;
  global->height = height;
  if (global->egl_window)
    wl_egl_window_resize(global->egl_window, width, height, 0, 0);
}
static void xdg_toplevel_close(void *data, struct xdg_toplevel *toplevel) {
  struct Global *global = data;
  global->is_running = false;
}
static void xdg_toplevel_configure_bounds(void *data,
                                          struct xdg_toplevel *toplevel,
                                          int32_t width, int32_t height) {}
static const struct xdg_toplevel_listener toplevel_listener = {
    .configure = xdg_toplevel_configure,
    .close = xdg_toplevel_close,
    .configure_bounds = xdg_toplevel_configure_bounds,
};
// Implementing wayland listeners
static void registry_global(void *data, struct wl_registry *registry,
                            uint32_t name, const char *interface,
                            uint32_t version) {
  struct Global *global = data;
  if (strcmp(interface, wl_compositor_interface.name) == 0) {
    global->compositor =
        wl_registry_bind(registry, name, &wl_compositor_interface, 4);
  } else if (strcmp(interface, xdg_wm_base_interface.name) == 0) {
    global->wm_base =
        wl_registry_bind(registry, name, &xdg_wm_base_interface, 2);
    xdg_wm_base_add_listener(global->wm_base, &wm_base_listener, global);
  }
}
// static void registry_global_remove(void* data, struct wl_registry* registry,
// uint32_t name) {}
static const struct wl_registry_listener registry_listener = {
    .global = registry_global,
    .global_remove = NULL,
};

void init_egl(struct Global* global) {
    printf("EGL A. Initing egl & choosing config\n");
    EGLint config_attributes[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
        EGL_NONE,
    };
    global->egl_display = eglGetDisplay((EGLNativeDisplayType)global->display);
    EGLint major, minor;
    eglInitialize(global->egl_display, &major, &minor);
    EGLint count;
    EGLConfig config;
    eglChooseConfig(global->egl_display, config_attributes, &config, 1, &count);

    printf("EGL B. Binding and API and creating a context\n");
    eglBindAPI(EGL_OPENGL_API);
    global->egl_context = eglCreateContext(global->egl_display, config, 
        EGL_NO_CONTEXT, NULL);

    printf("EGL C. Creating an egl window with egl wayland\n");
    global->egl_window = wl_egl_window_create(global->surface, global->width,
        global->height);
    global->egl_surface = eglCreateWindowSurface(global->egl_display, config,
        (EGLNativeWindowType)global->egl_window, NULL);

    printf("EGL D. Making the egl current\n");
    eglMakeCurrent(global->egl_display, global->egl_surface, global->egl_surface,
        global->egl_context);

    eglSwapInterval(global->egl_display, 0);
    printf("EGL D. Exiting making the context current with swapinterval \n");
}

void init_connect(struct Global *global) {
    // Connect to a display
    printf("1. I am connecting to a wayland display\n");
    global->display = wl_display_connect(NULL); // connect to a display
    assert(global->display);

    // Add a registry
    printf("2. I am getting variables from a registry\n");
    global->registry = wl_display_get_registry(global->display);
    wl_registry_add_listener(global->registry, &registry_listener, global);
    wl_display_roundtrip(global->display);

    // Create wl objects
    printf("3. I am creating a surface and xdg surface\n");
    global->surface = wl_compositor_create_surface(global->compositor);
    global->xdg_surface = xdg_wm_base_get_xdg_surface(global->wm_base, 
        global->surface);
    xdg_surface_add_listener(global->xdg_surface, &surface_listener, global);

    printf("4. I am getting a toplevel\n");
    global->xdg_toplevel = xdg_surface_get_toplevel(global->xdg_surface);
    xdg_toplevel_add_listener(global->xdg_toplevel, &toplevel_listener, global);
    xdg_toplevel_set_title(global->xdg_toplevel, "wayland opengl client");

    // Commit an empty state and wait for a configure event
    printf("5. spinout frame negotation\n");
    wl_surface_commit(global->surface);
    while (!global->is_configured && wl_display_dispatch(global->display) != -1);

}
void deinit_disconnect(struct Global* global) {
    eglDestroySurface(global->egl_display, global->egl_surface);
    wl_egl_window_destroy(global->egl_window);
    eglDestroyContext(global->egl_display, global->egl_context);
    eglTerminate(global->egl_display);

    xdg_toplevel_destroy(global->xdg_toplevel);
    xdg_surface_destroy(global->xdg_surface);
    wl_surface_destroy(global->surface);
    xdg_wm_base_destroy(global->wm_base);
    wl_compositor_destroy(global->compositor);
    wl_registry_destroy(global->registry);
    wl_display_disconnect(global->display);
}
