#!/bin/sh
# Compila o conjunto de boot multinúcleo (SMP) em obj-smp/, sem tocar na
# compilação normal em obj.i386/ (que precisa existir: build.sh já rodado).
#
# Gera:
#   obj-smp/minix/kernel/kernel           -> /boot/minix/3.4.0-smp/kernel
#   obj-smp/minix/servers/{pm,sched,vm,rs,mib}/*  -> mod03_pm, mod04_sched,
#                                            mod09_vm, mod02_rs, mod08_mib
#   obj-smp/minix/drivers/storage/memory/memory -> mod06_memory (leva o
#                                            ramdisk com o procfs SMP)
#   obj-smp/minix/servers/is/is           (opcional, só para os dumps F1..F12)
#
# Os outros módulos (ds, vfs, tty, pfs, mfs, init) não dependem de
# CONFIG_SMP e são os mesmos do boot normal.
#
# Uso: tools/smp/build-smp.sh [CPUS]   (padrão 16, o máximo do kernel)
set -e
CPUS=${1:-16}
TOP=$(cd "$(dirname "$0")/../.." && pwd)
cd "$TOP"
T=$(ls -d "$TOP"/obj.i386/tooldir.*)/bin
mkdir -p obj-smp
sed "s|/src/\.\./obj\.i386,}|/obj-smp,}|" "$T/nbmake-i386" > obj-smp/nbmake-smp
chmod +x obj-smp/nbmake-smp
W="$TOP/obj-smp/nbmake-smp"
F="CONFIG_SMP=yes CONFIG_MAX_CPUS=$CPUS"
J=$(nproc)

# 1. Kernel, servidores e procfs.
for d in kernel servers/pm servers/sched servers/vm servers/rs servers/mib \
         servers/is fs/procfs; do
	echo "== $d"
	(cd "src/minix/$d" && $W $F obj >/dev/null && $W $F cleandir >/dev/null 2>&1
	 $W $F obj >/dev/null && $W -j$J $F dependall > "$TOP/obj-smp/$(basename $d).log" 2>&1) ||
		{ echo "falhou: veja obj-smp/$(basename $d).log"; exit 1; }
done

# 2. O ramdisk procura os programas em obj-smp/: copia de obj.i386/ os que
#    não foram compilados com SMP (acpi, pci, at_wini, sh, ...).
R=src/minix/drivers/storage/ramdisk/Makefile
grep -E "^dir\.[a-z_0-9-]+:=" $R | sed 's/^dir\.\([^:]*\):=[[:space:]]*\(.*\)/\1 \2/' |
while read p d; do
	src=obj.i386/$d/$p; dst=obj-smp/$d/$p
	[ -e "$dst" ] && [ ! "$src" -nt "$dst" ] && continue
	[ "$d" = minix/fs/procfs ] && continue   # este vem do passo 1
	if [ -e "$src" ]; then mkdir -p "obj-smp/$d"; cp -p "$src" "$dst"
	else echo "aviso: falta $src"; fi
done

# 3. Imagem do ramdisk e o driver memory que a embute. Com -j1: o Makefile
#    do ramdisk tem uma corrida quando compilado em paralelo.
#    O alvo "image" do ramdisk não é feito pelo dependall: pede-se à parte.
echo "== ramdisk"
(cd src/minix/drivers/storage/ramdisk && $W $F cleandir >/dev/null 2>&1
 $W $F obj >/dev/null && $W -j1 $F dependall > "$TOP/obj-smp/ramdisk.log" 2>&1 &&
 $W $F image >> "$TOP/obj-smp/ramdisk.log" 2>&1) ||
	{ echo "falhou: veja obj-smp/ramdisk.log"; exit 1; }
echo "== memory"
# Sem cleandir aqui: ele apagaria ../ramdisk/image (CLEANFILES do memory).
rm -f obj-smp/minix/drivers/storage/memory/imgrd.* obj-smp/minix/drivers/storage/memory/memory
(cd src/minix/drivers/storage/memory && $W $F obj >/dev/null && $W -j1 $F dependall > "$TOP/obj-smp/memory.log" 2>&1) ||
	{ echo "falhou: veja obj-smp/memory.log"; exit 1; }

ls -la obj-smp/minix/kernel/kernel obj-smp/minix/drivers/storage/memory/memory
echo "pronto: instale com tools/smp/smp-ciclo.sh ou copie para /boot/minix/3.4.0-smp/"
