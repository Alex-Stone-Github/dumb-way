#pragma once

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


void init_connect(struct Global *global);
void init_egl(struct Global *global);
void deinit_disconnect(struct Global* global);

