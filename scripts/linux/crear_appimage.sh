#!/bin/bash
set -e
cd "$(dirname "$0")/../.."   # ir a la raíz del proyecto

APP=MansionEnigmas.AppDir
rm -rf $APP
mkdir -p $APP/usr/bin

# Juego y recursos
cp juego $APP/usr/bin/
cp -r assets $APP/usr/bin/
cp icono.png $APP/icono.png
cp icono.png $APP/.DirIcon

# Launcher interno (Icon sin ruta ni extension)
cat > $APP/MansionEnigmas.desktop <<EOF
[Desktop Entry]
Type=Application
Name=Mansión de los Enigmas
Exec=juego
Icon=icono
Terminal=false
Categories=Game;
EOF

# Punto de entrada
cat > $APP/AppRun <<'EOF'
#!/bin/sh
HERE="$(dirname "$(readlink -f "$0")")"
exec "$HERE/usr/bin/juego" "$@"
EOF
chmod +x $APP/AppRun

# Descargar appimagetool si no existe
if [ ! -f appimagetool ]; then
    wget -O appimagetool https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage
    chmod +x appimagetool
fi

ARCH=x86_64 ./appimagetool --appimage-extract-and-run $APP MansionDeLosEnigmas-x86_64.AppImage
echo "Listo: MansionDeLosEnigmas-x86_64.AppImage"