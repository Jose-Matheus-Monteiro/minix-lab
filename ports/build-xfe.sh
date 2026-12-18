#!/usr/bin/env bash
# Compila o Xfe 2.2.0 para o MINIX e gera o pacote xfe-2.2.0-minix-i386.tgz.
# Instalar no MINIX:  cd / && tar -xzf xfe-2.2.0-minix-i386.tgz
set -euo pipefail
P=$(cd "$(dirname "$0")" && pwd)
. "$P/env.sh"
cd "$P/src/xfe-2.2.0"

# Sem GIO (não existe no MINIX). O teste de link em C precisa do runtime C++,
# porque o FOX é estático.
GIO_CFLAGS=" " GIO_LIBS=" " \
LIBS="-lX11 -lXext -lfreetype -lfontconfig -lXft -lXcursor -lXrender -lXrandr -lXfixes -lXi -lpthread -lpng -lz -lc++ -lm -lmthread" \
./configure --host=$HOSTTRIPLET --build=x86_64-pc-linux-gnu --prefix=/usr/pkg --disable-sn --disable-nls

# foxhacks.cpp redefine funções do FOX de propósito: com libFOX estática isso
# exige --allow-multiple-definition.
make -j"$(nproc)" CPPFLAGS="$CPPFLAGS" LDFLAGS="$LDFLAGS -Wl,--allow-multiple-definition"

ROOT="$P/xfe-root"
rm -rf "$ROOT"
make install DESTDIR="$ROOT" || true   # só os .desktop falham; o resto instala
rm -rf "$ROOT/usr/pkg/share/applications"
for b in xfe xfw xfi xfa xfp; do $STRIP "$ROOT/usr/pkg/bin/$b"; done
mkdir -p "$ROOT/usr/pkg/share/xfe"
cp xferc "$ROOT/usr/pkg/share/xfe/xferc"

tar --format=ustar --owner=0 --group=0 --mode=go-w -czf "$P/xfe-2.2.0-minix-i386.tgz" -C "$ROOT" usr
echo "Pacote: $P/xfe-2.2.0-minix-i386.tgz"
