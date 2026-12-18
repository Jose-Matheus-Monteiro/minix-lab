#!/usr/bin/env bash
# Compila o FOX Toolkit 1.6.59 (estático) para o MINIX e instala em stage/usr/local.
set -euo pipefail
P=$(cd "$(dirname "$0")" && pwd)
. "$P/env.sh"
cd "$P/src/fox-1.6.59"

./configure --host=$HOSTTRIPLET --build=x86_64-pc-linux-gnu --prefix=/usr/local \
  --enable-static --disable-shared --enable-release \
  --disable-jpeg --disable-tiff --disable-bz2lib \
  --with-xft --with-xshm=no --with-opengl=no --with-xim=no \
  --x-includes="$SYS/usr/X11R7/include" --x-libraries="$SYS/usr/X11R7/lib"

# O configure acrescenta o freetype2 do host; troca pelo do MINIX
find . -name Makefile -exec sed -i "s|-I/usr/include/freetype2|-I$SYS/usr/X11R7/include/freetype2|g" {} +

# reswrap roda no host durante o build (embute ícones no código)
/usr/bin/g++ -o utils/reswrap utils/reswrap.cpp

make -C src -j"$(nproc)" CPPFLAGS="$CPPFLAGS"
make -C src install DESTDIR="$STAGE"
make -C include install DESTDIR="$STAGE"
install -D -m 755 fox-config "$STAGE/usr/local/bin/fox-config"
sed -i "s|^prefix=.*|prefix=$STAGE/usr/local|" "$STAGE/usr/local/bin/fox-config"
echo "FOX instalado em $STAGE/usr/local"
