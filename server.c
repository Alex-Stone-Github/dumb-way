#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <memory.h>
#include <stddef.h>
#include <stdbool.h>
#include <wayland-server-core.h>
#include <wayland-server-protocol.h>
#include <wayland-server.h>

#include "linux-dmabuf-v1-server-protocol.h"
#include "xdg-shell-server-protocol.h"
#include "server-way.h"
#include "server-backend.h"
#include "cvt.h"

// Render timer
#define RENDER_DELAY_MS 16

struct RenderCtx {
    struct wl_event_source* render_timer;
    struct WayBackend* backend; // kind of unsized
    struct ServerState *server;
};

static int32_t on_render_timer(void *data) {
    struct RenderCtx* ctx = data;
    static uint32_t s = 0;
    uint32_t current = s++;

    printf("Beginning Experiment %d\n", current);
    struct Tex tex;
    memset(&tex, 0, sizeof tex);
    get_tex(ctx->server, 
            backend_get_display(ctx->backend), &tex);
    printf("display %p, image %p, texture %d\n", tex.egl_display, tex.image, tex.texture);
    printf("Ending Experiment %d\n", current);


    // Perform some sort of draw update here
    backend_update(ctx->backend, tex.texture);
    tex_destroy(&tex);

    // Re arm the tiemr
    wl_event_source_timer_update(ctx->render_timer, RENDER_DELAY_MS);
    return 0;
}


int main(void) {
    // Create the server
    const char* render_node_path = "/dev/dri/renderD128";
    char const *socket_name;
    struct ServerState server;
    int32_t res = server_create(&server, &socket_name, render_node_path);
    printf("Server create success: %d\n", res);

    // All callbacks run through just these globals
    wl_global_create(server.display, &wl_compositor_interface, 4, &server, 
            bind_compositor);
    wl_global_create(server.display, &xdg_wm_base_interface, 2, &server, 
            bind_xdg_wm_base);
    wl_global_create(server.display, &zwp_linux_dmabuf_v1_interface, 4, &server,
            bind_dmabuf);

    // Mainloop
    struct wl_event_loop* loop = wl_display_get_event_loop(server.display);

    struct RenderCtx ctx;
    ctx.server = &server;
    ctx.backend = backend_start();
    ctx.render_timer = wl_event_loop_add_timer(loop, on_render_timer, &ctx);
    wl_event_source_timer_update(ctx.render_timer, RENDER_DELAY_MS); // arm it
    
    // Load non opengl 1.0 funcs
    load_glext_funcs();
    
    printf("Entering wl_display_run()!\n");
    wl_display_run(server.display);

    // Cleanup
    backend_end(ctx.backend);
    wl_display_destroy(server.display);
    return EXIT_SUCCESS;
}


