#!/bin/bash
set -e

# 1. Actualizar iconos (solo si existe icono.png y ImageMagick)
if command -v convert >/dev/null; then
    convert icono.png -define icon:auto-resize=256,128,64,48,32,16 icono.ico
fi
cp icono.png assets/images/icono.png

# 2. Compilar el juego
g++ main.cpp -o juego -O2 -std=c++17 -I libs/raylib/src -L libs/raylib/src \
    -lraylib -lGL -lm -lpthread -ldl -lrt -lX11

# 3. Armar el AppImage
./crear_appimage.sh

echo "Listo: MansionDeLosEnigmas-x86_64.AppImage"