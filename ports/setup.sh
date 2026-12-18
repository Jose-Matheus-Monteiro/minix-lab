#!/usr/bin/env bash
# Prepara a árvore de ports para compilação cruzada:
#   sysroot/  -> links para o sistema MINIX já compilado (obj.i386/destdir.i386)
#   compat/   -> libpthread apontando para a libmthread nativa do MINIX
#   pkgroot/  -> libpng do pkgsrc do MINIX 3.4.0 (o sistema base não tem)
#   src/      -> FOX 1.6.59 e Xfe 2.2.0, já com os patches de patches/
# Requer: o MINIX compilado com X11 (x86_hdimage.sh -X ../xsrc -x).
set -euo pipefail
P=$(cd "$(dirname "$0")" && pwd)
DEST=$(cd "$P/../obj.i386/destdir.i386" 2>/dev/null && pwd) || {
  echo "Falta obj.i386/destdir.i386: compile o MINIX (com X11) primeiro." >&2; exit 1; }
PKGSRC=http://www.minix3.org/pkgsrc/packages/3.4.0/i386/All

mkdir -p "$P"/{sysroot/usr,dl,src,pkgroot/usr/pkg,compat/lib}

# sysroot
ln -sfn "$DEST/lib" "$P/sysroot/lib"
for d in include lib libexec share X11R7; do ln -sfn "$DEST/usr/$d" "$P/sysroot/usr/$d"; done
ln -sfn "$P/pkgroot/usr/pkg" "$P/sysroot/usr/pkg"

# compat: quem pedir -lpthread recebe a libmthread (as libs X do MINIX já usam ela)
ln -sfn ../../sysroot/usr/lib/libmthread.a  "$P/compat/lib/libpthread.a"
ln -sfn ../../sysroot/usr/lib/libmthread.so "$P/compat/lib/libpthread.so"

# downloads
cd "$P/dl"
[ -f fox-1.6.59.tar.gz ] || curl -fL -o fox-1.6.59.tar.gz http://fox-toolkit.org/ftp/fox-1.6.59.tar.gz
[ -f xfe-2.2.0.tar.xz ]  || curl -fL -o xfe-2.2.0.tar.xz https://sourceforge.net/projects/xfe/files/xfe/2.2.0/xfe-2.2.0.tar.xz/download
[ -f png.tgz ]           || curl -fL -o png.tgz $PKGSRC/png-1.6.25.tgz

# libpng (pacote binário do MINIX: arquivos relativos a /usr/pkg)
if [ ! -f "$P/pkgroot/usr/pkg/include/png.h" ]; then
  (cd "$P/pkgroot/usr/pkg" && tar -xzf "$P/dl/png.tgz" && rm -f +* && ln -sfn libpng16.a lib/libpng.a)
fi

# fontes + patches
cd "$P/src"
if [ ! -d fox-1.6.59 ]; then
  tar -xzf "$P/dl/fox-1.6.59.tar.gz"
  (cd fox-1.6.59 && patch -p1 < "$P/patches/fox-1.6.59-minix.patch")
fi
if [ ! -d xfe-2.2.0 ]; then
  tar -xJf "$P/dl/xfe-2.2.0.tar.xz"
  (cd xfe-2.2.0 && patch -p1 < "$P/patches/xfe-2.2.0-minix.patch")
fi
echo "Pronto. Próximos passos: ./build-fox.sh && ./build-xfe.sh"
