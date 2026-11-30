project('way', 'c', default_options: [
  'c_std=c11',
  #'warning_level=3',
])

# C system dependencies
wayland_client_dep = dependency('wayland-client')
wayland_server_dep = dependency('wayland-server')
wayland_egl_dep = dependency('wayland-egl')
egl_dep = dependency('egl')
opengl_dep = dependency('opengl')

client_deps = [
  wayland_client_dep,
  wayland_egl_dep,
  egl_dep,
  opengl_dep,
]

server_deps = [
  wayland_server_dep,
  wayland_egl_dep,
  egl_dep,
  opengl_dep,
]

# Generate protocol bindings
wl_mod = import('wayland')

xdg_shell_glue = wl_mod.scan_xml(wl_mod.find_protocol('xdg-shell'),
  client: true, server: true)

dmabuff_glue = wl_mod.scan_xml(
  wl_mod.find_protocol('linux-dmabuf', state: 'stable', version: 1),
  client: true, server: true)

executable('client', 'client.c', 'common.c', xdg_shell_glue,
  install: true,
  dependencies: client_deps)

executable('server', 
  'server.c', 'common.c', 'server-way.c', 'server-backend.c', 'cvt.c',
  xdg_shell_glue, dmabuff_glue,
  install: true,
  dependencies: server_deps)
