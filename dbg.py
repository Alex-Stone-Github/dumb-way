#!/bin/python3
import subprocess
import time
import os

subprocess.run(["meson", "compile", "-C", "build"])

print("DBG Script: Starting Server")
server_env = os.environ.copy()
server_env["WAYLAND_DEBUG"] = "server"
subprocess.Popen(["./build/server"], env=server_env)


time.sleep(1)
print("DBG Script: Starting client")
client_env = os.environ.copy()
client_env["WAYLAND_DISPLAY"] = "wayland-2"
subprocess.run(["./build/client"], env=client_env)
