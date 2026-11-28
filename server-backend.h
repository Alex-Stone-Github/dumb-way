#pragma once

struct WayBackend;

struct WayBackend* backend_start(void);
void backend_update(struct WayBackend *backend);
void backend_end(struct WayBackend *backend);


