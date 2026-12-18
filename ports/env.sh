# Ambiente de compilação cruzada para o MINIX 3 (i386). Uso: . ports/env.sh
# compat/: pthread.h e libpthread -> libmthread nativa do MINIX (não usar o pth!)
P=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
TD=$(echo "$P"/../obj.i386/tooldir.*/bin)
TD=$(cd "$TD" && pwd)
SYS=$P/sysroot
export STAGE=$P/stage                      # onde FOX/Xfe são "instalados" no host
export PATH=$P/hostbin:$TD:$STAGE/usr/local/bin:$PATH   # hostbin: esconde o pkexec do host
export CC="i586-elf32-minix-clang --sysroot=$SYS"
export CXX="i586-elf32-minix-clang++ --sysroot=$SYS"
export CPP="i586-elf32-minix-clang-cpp --sysroot=$SYS"
export AR=i586-elf32-minix-ar RANLIB=i586-elf32-minix-ranlib STRIP=i586-elf32-minix-strip LD=i586-elf32-minix-ld
export CPPFLAGS="-I$P/compat/include -I$SYS/usr/X11R7/include -I$SYS/usr/X11R7/include/freetype2 -I$SYS/usr/pkg/include -I$STAGE/usr/local/include"
export CFLAGS="-O2" CXXFLAGS="-O2"
export LDFLAGS="-L$P/compat/lib -L$SYS/usr/X11R7/lib -L$SYS/usr/pkg/lib -L$STAGE/usr/local/lib -Wl,-rpath-link,$SYS/usr/X11R7/lib -Wl,-rpath,/usr/X11R7/lib:/usr/pkg/lib"
# pkg-config só enxerga as bibliotecas do MINIX, nunca as do Ubuntu
export PKG_CONFIG_LIBDIR=$SYS/usr/X11R7/lib/pkgconfig:$SYS/usr/pkg/lib/pkgconfig
export PKG_CONFIG_SYSROOT_DIR=$SYS
export PKG_CONFIG_PATH=
HOSTTRIPLET=i586-pc-minix
