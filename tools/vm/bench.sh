#!/bin/sh
# Teste de CPU e disco para comparar configurações da VM (TCG/KVM, IDE/virtio).
# Roda no MINIX: sh bench.sh > /tmp/bench.log 2>&1
# Usa /usr/tmp (partição /usr, a maior). Precisa de ~250 MB livres.
T=/usr/tmp/bench.$$
mkdir -p $T || exit 1
t() { echo "== $1"; shift; /usr/bin/time "$@" 2>&1 | tail -1; }

echo "disco: $(ps ax | grep -E '/service/(at_wini|ahci|virtio_blk)' | grep -v grep | awk '{print $NF}' | head -1)"
t "cpu: laço de 100 mil somas no sh" sh -c 'i=0; while [ $i -lt 100000 ]; do i=$((i+1)); done'
t "disco: gravar 128 MB" dd if=/dev/zero of=$T/big bs=64k count=2048
sync
t "disco: copiar /usr/X11R7/lib" cp -Rp /usr/X11R7/lib $T/lib
sync
t "disco: ler 128 MB" dd if=$T/big of=/dev/null bs=64k
t "disco: listar todos os arquivos de /usr" sh -c 'find /usr -type f | wc -l'
rm -rf $T
sync
echo FIM
