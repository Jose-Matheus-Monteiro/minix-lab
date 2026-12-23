#!/usr/bin/env bash
# Lê o histórico do BKL (bkl_dbg_ring/idx) da VM travada e resolve os endereços.
cd $(cd "$(dirname "$0")/../.." && pwd)
T=$(ls -d obj.i386/tooldir.*)/bin
K=obj-smp/minix/kernel/kernel
MON="python3 -I tools/vm-monitor.py cmd"
ring=$($T/i586-elf32-minix-nm $K | awk '/ B bkl_dbg_ring$/{print $1}')
idxa=$($T/i586-elf32-minix-nm $K | awk '/ B bkl_dbg_idx$/{print $1}')
strip() { tr -d '\r' | sed 's/\x1b\[[0-9;]*[A-Za-z]//g' | grep -aE '^[0-9a-f]{8}:' ; }
idx=$($MON "x/1xw 0x$idxa" | strip | awk '{print $2}')
words=$($MON "x/63xw 0x$ring" | strip | cut -d: -f2 | tr -s ' ' '\n' | grep 0x)
mapfile -t W <<<"$words"
n=$((idx))
echo "eventos: $n  lock=$($MON "x/1xw 0x$($T/i586-elf32-minix-nm $K | awk '/ B big_kernel_lock$/{print $1}')" | strip | awk '{print $2}')"
start=$(( n > 21 ? n - 21 : 0 ))
for ((e=start; e<n; e++)); do
  s=$(( (e % 21) * 3 ))
  tag=${W[$s]}; pc=${W[$((s+1))]}; ret=${W[$((s+2))]}
  case $tag in *1) t=PEGA;; *) t=SOLTA;; esac; t="$t cpu$(( (tag>>4) & 15 ))"
  f=$($T/i586-elf32-minix-addr2line -f -e $K $pc | head -1)
  c=$($T/i586-elf32-minix-addr2line -f -e $K $ret | head -1)
  printf "%5d %-5s em %-28s chamado de %s\n" $e $t "$f" "$c"
done
