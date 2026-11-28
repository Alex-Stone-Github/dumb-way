#pragma once

#include <unistd.h>
#include <assert.h>
#include <stddef.h>
#include <stdbool.h>
#include <wayland-server-core.h>
#include <wayland-server-protocol.h>
#include <wayland-server.h>
#include <drm/drm_fourcc.h>


#define MAX_PLANES 4
struct ServerDMABuf {
    struct wl_resource* resource;
    uint32_t width, height;
    uint32_t format;
    uint64_t modifier;
    uint32_t num_planes;
    uint32_t fds[MAX_PLANES];
    uint32_t offsets[MAX_PLANES];
    uint32_t strides[MAX_PLANES];
};
struct ServerState {
    struct wl_display* display;
    struct wl_list surfaces;
};
struct ServerSurface {
    struct wl_resource* resource;
    struct ServerState* server;

    // pending buffer / draw thing
    uint32_t width, height;
    struct wl_resource* pending_buffer;
    struct wl_resource* pending_frame_cb;
    struct wl_resource* active_frame_cb;

    // What is my potential role(NULL until getxdgsurface)
    struct ServerXDGSurface* xdg_surface;
};
struct ServerXDGSurface {
    struct wl_resource* resource;
    struct ServerSurface* surface;
    struct ServerToplevel* toplevel;
    bool configured;
    uint32_t last_acked_serial;
};
struct ServerToplevel {
    struct wl_resource* resource;
    struct ServerXDGSurface* xdg_surface;
};


void bind_dmabuf(struct wl_client* client, void* data, uint32_t version,
        uint32_t id);
void bind_xdg_wm_base(struct wl_client* client, void* data, 
        uint32_t version, uint32_t id);
void bind_compositor(struct wl_client* client, void* data,
        uint32_t version, uint32_t id);


extern const struct zwp_linux_dmabuf_v1_interface dmabuf_impl;
extern const struct wl_compositor_interface compositor_impl;
extern const struct xdg_wm_base_interface wm_impl;

