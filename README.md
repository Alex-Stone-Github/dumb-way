# Dumb Way

![example.png](example.png)

This is a project I wrote to implement my own really simple and really dumb
wayland compositor. It is not meant to be an actual compositor, but it is able
to take a client rendering to a gpu buffer and blit its buffer onto a texture
for use with opengl. An example of a rendered window on a white screen(the
compositor) is shown above.

# Build

This setup is somewhat local to my own system, but you should be able to run
the demo with the following. Note that this server does not respond to host
compositor events so your host compositor may ask to close it.

```sh
nix develop
meson setup build
python3 dbg.py
```
