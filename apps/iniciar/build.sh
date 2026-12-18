#!/usr/bin/env bash
# Compila o "iniciar" para o MINIX (FOX estático, como o Xfe) e gera o pacote
# iniciar-minix-i386.tgz, com o binário e os ícones.
# Requer o FOX já compilado: ports/build-fox.sh
# Instalar no MINIX:  cd / && tar -xzf iniciar-minix-i386.tgz
set -euo pipefail
D=$(cd "$(dirname "$0")" && pwd)
. "$D/../../ports/env.sh"
cd "$D"
$CXX $CPPFLAGS $CXXFLAGS $(fox-config --cflags) -o iniciar iniciar.cpp \
  $LDFLAGS $(fox-config --libs) -lc++ -lm -lmthread
$STRIP iniciar

ROOT=$(mktemp -d)
trap 'rm -rf "$ROOT"' EXIT
install -D -m 755 iniciar "$ROOT/usr/pkg/bin/iniciar"
install -d "$ROOT/usr/pkg/share/iniciar/icons"
install -m 644 icons/*.png "$ROOT/usr/pkg/share/iniciar/icons/"
install -d "$ROOT/usr/pkg/share/iniciar/icons-desktop"
install -m 644 icons-desktop/*.png "$ROOT/usr/pkg/share/iniciar/icons-desktop/"
install -D -m 755 iniciar-admin "$ROOT/usr/pkg/libexec/iniciar-admin"
tar --format=ustar --owner=0 --group=0 --mode=go-w -czf iniciar-minix-i386.tgz -C "$ROOT" usr
echo "Pacote: $D/iniciar-minix-i386.tgz"
