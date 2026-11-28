#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <stddef.h>
#include <stdbool.h>
#include <wayland-client-protocol.h>
#include <wayland-server-core.h>
#include <wayland-server-protocol.h>
#include <wayland-server.h>
#include <drm/drm_fourcc.h>

#include "xdg-shell-server-protocol.h"
#include "linux-dmabuf-v1-server-protocol.h"

#include "server-way.h"

static void basic_resource_destroy(struct wl_client* client, 
        struct wl_resource* resource) {
    wl_resource_destroy(resource);
}
// ///////////////////////////////////////////////////
// WL_BUFFER 
// ///////////////////////////////////////////////////
static const struct wl_buffer_interface buffer_impl = {
    .destroy = basic_resource_destroy,
};
static void buffer_handle_destroy(struct wl_resource* res) {
    struct ServerDMABuf* self = wl_resource_get_user_data(res);
    for (int32_t i = 0; i < self->num_planes; i ++) {
        if (self->fds[i] >= 0) close(self->fds[i]);
    }
    free(self);
}

////////////////////////////////////////////////////////
///PARMS Stuff
////////////////////////////////////////////////////////
static void params_add(struct wl_client* client, struct wl_resource* res,
        int32_t fd, uint32_t plane_idx, uint32_t offset, uint32_t stride,
        uint32_t modifier_hi, uint32_t modifier_lo) {
    struct ServerDMABuf* self = wl_resource_get_user_data(res);
    if (plane_idx >= MAX_PLANES) {
        close(fd);
        return;
    }
    self->fds[plane_idx] = fd;
    self->offsets[plane_idx] = offset;
    self->strides[plane_idx] = stride;
    self->modifier = ((uint64_t)modifier_hi << 32) | modifier_lo;
    if ((int32_t)plane_idx + 1 > self->num_planes) {
        self->num_planes = plane_idx + 1;
    }
}
static void params_create_immed(struct wl_client* client, struct wl_resource* res,
        uint32_t buffer_id, int32_t width, int32_t height, uint32_t format,
        uint32_t flags) {
    printf("Someone called the create imnmed not the create method :)!\n");
    struct ServerDMABuf* self = wl_resource_get_user_data(res);
    self->width = width;
    self->height = height;
    self->format = format;

    // xfer ownership of buf from the params object to a new buffer
    wl_resource_set_user_data(res, NULL);
    self->resource = wl_resource_create(client, &wl_buffer_interface, 1, 
            buffer_id);
    wl_resource_set_implementation(self->resource, &buffer_impl, self, 
            buffer_handle_destroy);
}
static const struct zwp_linux_buffer_params_v1_interface params_impl = {
    .destroy = basic_resource_destroy,
    .add = params_add,
    .create = NULL, // Just crash if they try to do the old thing
    .create_immed = params_create_immed,
};



//////////////////////////////////////////////////////////////
/// GLOBAL DMABUF PROVIDER
// /////////////////////////////////////////////
static void dmabuf_create_params(struct wl_client* client, 
        struct wl_resource* res, uint32_t id) {
    struct ServerDMABuf* self = calloc(1, sizeof *self);
    for (int32_t i = 0; i < MAX_PLANES; i ++) self->fds[i] = -1;

    struct wl_resource* params_res = wl_resource_create(client,
            &zwp_linux_buffer_params_v1_interface, 
            wl_resource_get_version(res), id);
    wl_resource_set_implementation(params_res, &params_impl, self, NULL);
}
const struct zwp_linux_dmabuf_v1_interface dmabuf_impl = {
    .destroy = basic_resource_destroy,
    .create_params = dmabuf_create_params,
    .get_default_feedback = NULL,
    .get_surface_feedback = NULL,
};
void bind_dmabuf(struct wl_client* client, void* data, uint32_t version,
        uint32_t id) {
    printf("Client bound a dmabuf global\n");
    struct wl_resource* resource = wl_resource_create(client, 
            &zwp_linux_dmabuf_v1_interface, version, id);
    wl_resource_set_implementation(resource, &dmabuf_impl, data, NULL);

    uint32_t formats[] = { DRM_FORMAT_ARGB8888, DRM_FORMAT_XRGB8888 };
    uint64_t modifiers[] = { DRM_FORMAT_MOD_LINEAR, DRM_FORMAT_MOD_INVALID };
    for (int32_t f = 0; f < 2; f ++) {
        for (int32_t m = 0; m < 2; m ++) {
            zwp_linux_dmabuf_v1_send_modifier(resource, formats[f],
                    (uint32_t)(modifiers[m] >> 32),
                    (uint32_t)(modifiers[m] & 0xFFFFFFFF));
        }
    }
}


////////////////////////////////////////////////////
/// TOPLEVEL WINDOW STUFF
/// ////////////////////////////////////////////////
static void toplevel_set_title(struct wl_client* client, struct wl_resource* res,
        const char* title) {
    printf("INFO Some client set its title to %s\n", title);
}
static void toplevel_set_appid(struct wl_client* client, struct wl_resource* res,
        char const* appid) {
    printf("INFO: Some client set its appid to %s\n", appid);
}
static void toplevel_noop_resource(struct wl_client *c, struct wl_resource *r, struct wl_resource *p) {}
static void toplevel_noop_move(struct wl_client *c, struct wl_resource *r, struct wl_resource *s, uint32_t ser) {}
static void toplevel_noop_resize(struct wl_client *c, struct wl_resource *r, struct wl_resource *s, uint32_t ser, uint32_t e) {}
static void toplevel_noop_size(struct wl_client *c, struct wl_resource *r, int32_t w, int32_t h) {}
static void toplevel_noop_void(struct wl_client *c, struct wl_resource *r) {}


static const struct xdg_toplevel_interface xdg_toplevel_impl = {
    .destroy = basic_resource_destroy,
    .set_parent = toplevel_noop_resource,
    .set_title = toplevel_set_title,
    .set_app_id = toplevel_set_appid,
    .show_window_menu = NULL, // Only leave NULL if you never advertise desktop menus
    .move = toplevel_noop_move,
    .resize = toplevel_noop_resize,
    .set_max_size = toplevel_noop_size,
    .set_min_size = toplevel_noop_size,
    .set_maximized = toplevel_noop_void,
    .unset_maximized = toplevel_noop_void,
    .set_fullscreen = NULL,
    .unset_fullscreen = toplevel_noop_void,
    .set_minimized = toplevel_noop_void,
};


/////////////////////////////////////////////////
/// XDG SURFACE
/// /////////////////////////////////////////////
static void xdg_surface_get_toplevel(struct wl_client* client, 
        struct wl_resource* res, uint32_t id) {
    struct ServerXDGSurface* xdg_surface = wl_resource_get_user_data(res);

    // Create the toplevel
    xdg_surface->toplevel = calloc(1, sizeof *xdg_surface->toplevel);
    xdg_surface->toplevel->xdg_surface = xdg_surface;
    xdg_surface->toplevel->resource = wl_resource_create(client, 
            &xdg_toplevel_interface, wl_resource_get_version(res), id);
    wl_resource_set_implementation(xdg_surface->toplevel->resource, 
            &xdg_toplevel_impl, xdg_surface->toplevel, NULL); 
    printf("INFO: Some client requested a toplevel from an xdg surface\n");
}
static void xdg_surface_ack_configure(struct wl_client* client,
        struct wl_resource* res, uint32_t serial) {
    struct ServerXDGSurface* self = wl_resource_get_user_data(res);
    self->last_acked_serial = serial;
    // the poitn of this is different. Ping and pong in the wm base are for 
    // frozen detection. This is for knowing which buffer size is being used
}
static void xdg_surface_set_window_geometry(struct wl_client* client,
        struct wl_resource* res, int32_t x, int32_t y, int32_t w, int32_t h) {
    printf("INFO: xdg surface window geometry is being set %d, %d, %d, %d\n", x, y, w, h);
}

static const struct xdg_surface_interface xdg_surface_impl = {
    .destroy = basic_resource_destroy,
    .get_toplevel = xdg_surface_get_toplevel,
    .set_window_geometry = xdg_surface_set_window_geometry,
    .ack_configure = xdg_surface_ack_configure,
    .get_popup = NULL, 
};



// ///////////////////////////////////////////////
// Window Manager
// //////////////////////////////////////////////
static void wm_base_get_xdg_surface(struct wl_client* client, 
        struct wl_resource* res, uint32_t id, struct wl_resource* surface_res) {
    struct ServerSurface* surface = wl_resource_get_user_data(surface_res);
    // Alloc room for and xdg surface
    if (surface->xdg_surface) {
        printf("CRIT ERROR: surface already has an xdg surface\n");
    }
    surface->xdg_surface = calloc(1, sizeof *surface->xdg_surface);

    surface->xdg_surface->surface = surface;
    surface->xdg_surface->resource = wl_resource_create(client, 
            &xdg_surface_interface, 
            wl_resource_get_version(res), id);
    wl_resource_set_implementation(surface->xdg_surface->resource, 
            &xdg_surface_impl, surface->xdg_surface, NULL);
    printf("INFO: xdg wmbase created a xdg surface from a wl surface\n");
}
/// This is unused because we are not looking for frozen clients
static void wm_base_pong(struct wl_client* client, struct wl_resource* res,
        uint32_t serial) {}

const struct xdg_wm_base_interface wm_impl = {
    .destroy = basic_resource_destroy,
    .get_xdg_surface = wm_base_get_xdg_surface,
    .pong = wm_base_pong,
    .create_positioner = NULL,
};
void bind_xdg_wm_base(struct wl_client* client, void* data, 
        uint32_t version, uint32_t id) {
    printf("Client bound a window manager global\n");
    struct wl_resource* resource = wl_resource_create(client, 
            &xdg_wm_base_interface, 2, id);
    wl_resource_set_implementation(resource, &wm_impl, data, NULL);
}


//////////////////////////////////////////
// SURFACE
// ////////////////////////////////////////
static void surface_attach(struct wl_client* client, struct wl_resource* res,
        struct wl_resource* buffer, int32_t x, int32_t y) {
    struct ServerSurface* self = wl_resource_get_user_data(res);
    self->pending_buffer = buffer;
    printf("INFO: Client attached a buffer to a surface\n");
}
static void surface_damage(struct wl_client* client, struct wl_resource* res,
        int32_t x, int32_t y, int32_t w, int32_t h) {}
static void surface_frame(struct wl_client* client, struct wl_resource* res,
        uint32_t cb_id) {
    struct ServerSurface* self = wl_resource_get_user_data(res);

    if (self->pending_frame_cb) {
        wl_resource_destroy(self->pending_frame_cb);
    }
    self->pending_frame_cb = wl_resource_create(client, 
            &wl_callback_interface, 1, cb_id);
    wl_resource_set_implementation(self->pending_frame_cb, NULL, NULL, NULL);
}
static void surface_commit(struct wl_client* client, struct wl_resource* res) {
    struct ServerSurface* self = wl_resource_get_user_data(res);

    if (self->pending_frame_cb) {
        if (self->active_frame_cb) {
            wl_resource_destroy(self->active_frame_cb);
        }
        self->active_frame_cb = self->pending_frame_cb;
        self->pending_frame_cb = NULL;
    }

    // Initial emtpy
    if (self->xdg_surface && !self->xdg_surface->configured) {
        struct wl_array states;
        wl_array_init(&states);
        if (self->xdg_surface->toplevel) {
            xdg_toplevel_send_configure(
                self->xdg_surface->toplevel->resource, 0, 0, &states
            );
        }
        wl_array_release(&states);

        uint32_t serial = wl_display_next_serial(self->server->display);
        xdg_surface_send_configure(self->xdg_surface->resource, serial);
        self->xdg_surface->configured = true;
        return;
    }

    // An actual buffer is committed
    if (self->pending_buffer) {
        printf("INFO: Client committed a surface\n");

        // dma buf stuff / prep for drawing
        wl_buffer_send_release(self->pending_buffer);
        self->pending_buffer = NULL;
    }
}
static void surface_handle_res_destroy(struct wl_resource* res) {
    struct ServerSurface* surface = wl_resource_get_user_data(res);
    free(surface);
}
static void surface_damage_buffer(struct wl_client* client, struct wl_resource* res,
        int32_t x, int32_t y, int32_t w, int32_t h) {}
static void surface_set_opaque_region(struct wl_client* client,
        struct wl_resource* res, struct wl_resource* region) {}
static void surface_set_input_region(struct wl_client* client,
        struct wl_resource* res, struct wl_resource* region) {}
static void surface_set_buffer_transform(struct wl_client* client,
        struct wl_resource* res, int32_t transform) {}
static void surface_set_buffer_scale(struct wl_client* client,
        struct wl_resource* res, int32_t scale) {}
static void surface_offset(struct wl_client* client, struct wl_resource* res,
        int32_t x, int32_t y) {}
static const struct wl_surface_interface surface_impl = {
    .destroy = basic_resource_destroy,
    .attach = surface_attach,
    .damage = surface_damage,
    .frame = surface_frame,
    .set_opaque_region = surface_set_opaque_region,
    .set_input_region = surface_set_input_region,
    .commit = surface_commit,
    .set_buffer_transform = surface_set_buffer_transform,
    .set_buffer_scale = surface_set_buffer_scale,
    .damage_buffer = surface_damage_buffer,
    .offset = surface_offset,
};
//////////////////////////////////////////////////
/// REGION
/// //////////////////////////////////////////////
static void region_add(struct wl_client* c, struct wl_resource* r,
        int32_t x, int32_t y, int32_t w, int32_t h) {}
static void region_subtract(struct wl_client* c, struct wl_resource* r,
        int32_t x, int32_t y, int32_t w, int32_t h) {}

static const struct wl_region_interface region_impl = {
    .destroy = basic_resource_destroy,
    .add = region_add,
    .subtract = region_subtract,
};



/////////////////////////////////////////////////
// wl_compositor
////////////////////////////////////////////////
static void compositor_create_surface(struct wl_client* client, 
        struct wl_resource* res, uint32_t id) {
    struct ServerSurface* self = calloc(1, sizeof(struct ServerSurface));
    self->resource = wl_resource_create(
            client, &wl_surface_interface, wl_resource_get_version(res), id);
    self->server = wl_resource_get_user_data(res);
    wl_resource_set_implementation(self->resource, &surface_impl, self, 
            surface_handle_res_destroy);
    printf("INFO: Compositor is creating a surface\n");
}
static void compositor_create_region(struct wl_client* client, 
        struct wl_resource* res, uint32_t id) {
    struct wl_resource* region = wl_resource_create(client, 
            &wl_region_interface, wl_resource_get_version(res), id);
    wl_resource_set_implementation(region, &region_impl, NULL, NULL);
    printf("INFO: Compositor is creating a region\n");
}
const struct wl_compositor_interface compositor_impl = {
    .create_region = compositor_create_region,
    .create_surface = compositor_create_surface,
};
void bind_compositor(struct wl_client* client, void* data,
        uint32_t version, uint32_t id) {
    printf("Client bound a window manager global\n");
    struct wl_resource* resource = wl_resource_create(client, 
            &wl_compositor_interface, version, id);
    wl_resource_set_implementation(resource, &compositor_impl, data, NULL);
}
