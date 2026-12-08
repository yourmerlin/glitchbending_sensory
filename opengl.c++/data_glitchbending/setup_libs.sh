#!/bin/sh
# One-time setup: installs vcpkg to C:\vcpkg (latest) and every library this project uses.
# SFML is pinned to 2.6.2 (the code uses the SFML 2 API) via the overlay port in C:\vcpkg-overlays\sfml.
# Libraries end up in C:\vcpkg\installed\x64-windows-static.
set -e
V=/c/vcpkg
[ -d "$V" ] || git clone https://github.com/microsoft/vcpkg.git "$V"
[ -f "$V/vcpkg.exe" ] || (cd "$V" && cmd //c bootstrap-vcpkg.bat -disableMetrics)
"$V/vcpkg.exe" install --triplet x64-windows-static --overlay-ports=/c/vcpkg-overlays \
  "sfml[core,window]" glew glad glm stb assimp opengl glfw3
echo "DONE: all libraries installed in C:\vcpkg\installed"
