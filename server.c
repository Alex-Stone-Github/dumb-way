#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <stddef.h>
#include <stdbool.h>
#include <wayland-server-core.h>
#include <wayland-server-protocol.h>
#include <wayland-server.h>
#include <poll.h>

#include "linux-dmabuf-v1-server-protocol.h"
#include "xdg-shell-server-protocol.h"

#include "server-way.h"
#include "server-backend.h"

#define RENDER_DELAY_MS 16

struct RenderCtx {
    struct wl_event_source* render_timer;
    struct WayBackend* backend; // kind of unsized
};
static int32_t on_render_timer(void *data) {
    // Perform some sort of draw update here
    struct RenderCtx* ctx = data;
    backend_update(ctx->backend);

    // Re arm the tiemr
    wl_event_source_timer_update(ctx->render_timer, RENDER_DELAY_MS);
    return 0;
}


int main(void) {
    // Create the server
    struct ServerState server = { 0 };
    server.display = wl_display_create();
    assert(server.display);
    printf("Created a display server!\n");

    // Give the server a socket
    char const* socket_name = wl_display_add_socket_auto(server.display);
    assert(socket_name);
    printf("Registered a server socket = %s\n", socket_name);

    // Register server surfaces
    wl_list_init(&server.surfaces);

    // All callbacks run through just these globals
    wl_global_create(server.display, &wl_compositor_interface, 4, &server, 
            bind_compositor);
    wl_global_create(server.display, &xdg_wm_base_interface, 2, &server, 
            bind_xdg_wm_base);
    wl_global_create(server.display, &zwp_linux_dmabuf_v1_interface, 3, &server,
            bind_dmabuf);

    // Mainloop
    struct wl_event_loop* loop = wl_display_get_event_loop(server.display);

    struct RenderCtx ctx;
    ctx.backend = backend_start();
    ctx.render_timer = wl_event_loop_add_timer(loop, on_render_timer, &ctx);
    wl_event_source_timer_update(ctx.render_timer, RENDER_DELAY_MS); // arm it
    
    printf("Entering wl_display_run()!\n");
    wl_display_run(server.display);

    // Cleanup
    backend_end(ctx.backend);
    wl_display_destroy(server.display);
    return EXIT_SUCCESS;
}


