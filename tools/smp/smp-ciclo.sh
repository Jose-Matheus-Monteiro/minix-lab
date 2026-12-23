#!/usr/bin/env bash
# Ciclo de teste do kernel SMP: (VM travada ou desligada) -> boot normal ->
# instala serve/smp/* -> reinicia na opção 8 -> espera.
# Uso: smp-ciclo.sh [arquivos de $SMP_TMP/serve/smp a instalar: kernel rs mib
#      pm sched vm vfs, ou com sufixo, como kernel-up] ; CPUS=n ESPERA=s EXTRA=cmd
# Exige um servidor HTTP em 127.0.0.1:8765 servindo $SMP_TMP/serve, e a
# opção 8 do menu de boot (Start MINIX 3 SMP) apontando para
# /boot/minix/3.4.0-smp. A saída serial do kernel fica em $SMP_TMP/serial.log.
set -u
cd $(cd "$(dirname "$0")/../.." && pwd)
S=${SMP_TMP:-/tmp/minix-smp}
MON="python3 -I tools/vm-monitor.py cmd"
FILES="${*:-kernel}"
if pgrep -f qemu-system-i386 >/dev/null; then
  if timeout 15 python3 -I tools/vm-sh.py "uname -v" 10 2>/dev/null | tr -d '\0' | grep -q Minix; then
    timeout 15 python3 -I tools/vm-sh.py "sync; shutdown -h now" 10 >/dev/null 2>&1; sleep 15
  fi
  $MON quit >/dev/null 2>&1; sleep 3
fi
: > $S/serial.log
CPUS=${CPUS:-2} ACCEL=kvm VGA=vmware setsid ./run.sh -serial file:$S/serial.log >/dev/null 2>&1 < /dev/null &
sleep 2
for i in $(seq 1 40); do
  timeout 20 python3 -I tools/vm-sh.py "uname -v" 15 2>/dev/null | tr -d '\0' | grep -q Minix && break; sleep 5
done
cmd="cd /tmp"
for f in $FILES; do
  case $f in kernel*) dst=kernel;; rs*) dst=mod02_rs;; mib*) dst=mod08_mib;; pm*) dst=mod03_pm;; sched*) dst=mod04_sched;; vm*) dst=mod09_vm;; memory*) dst=mod06_memory;; vfs*) dst=mod05_vfs;; esac
  cmd="$cmd && ftp -V -o smp-$f http://10.0.2.2:8765/smp/$f && cp smp-$f /boot/minix/3.4.0-smp/$dst"
done
[ -n "${EXTRA:-}" ] && cmd="$cmd && $EXTRA"
timeout 120 python3 -I tools/vm-sh.py "$cmd && sync && echo INSTALADO" 100 | tr -d '\0' | grep -a INSTALADO | tail -1
timeout 15 python3 -I tools/vm-sh.py "sync; shutdown -r now" 10 >/dev/null 2>&1
: > $S/serial.log
for i in $(seq 1 60); do $MON "sendkey 8" >/dev/null; sleep 0.7; done
sleep "${ESPERA:-20}"
echo "--- serial (fim) ---"; tail -${LINHAS:-25} $S/serial.log
