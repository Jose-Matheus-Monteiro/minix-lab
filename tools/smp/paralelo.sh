#!/usr/bin/env bash
# Mede se o MINIX roda contas em paralelo: o tempo de 1 conta pesada contra
# N contas ao mesmo tempo (padrão: 2). Com N núcleos funcionando, os dois
# tempos ficam parecidos; numa CPU só, o segundo é N vezes o primeiro.
#
# O tempo é medido pelo relógio do Linux, não pelo do MINIX: no modo
# multinúcleo o relógio do MINIX ainda corre rápido demais.
# Uso: paralelo.sh [N]   (VM ligada, com telnet)
set -u
cd "$(dirname "$0")/../.."
N=${1:-2}
SH="python3 -I tools/vm-sh.py"
CONTA='BEGIN{for(i=0;i<150000000;i++)s+=i*i; print s}'
timeout 30 $SH "echo '$CONTA' > /root/conta.awk" 20 >/dev/null

mede() {
  local s e
  s=$(date +%s.%N)
  timeout 600 $SH "$1" 580 > /dev/null 2>&1
  e=$(date +%s.%N)
  echo "$e - $s" | bc
}

jobs=""
for i in $(seq 1 "$N"); do jobs="$jobs awk -f /root/conta.awk >/dev/null &"; done
echo "1 conta:  $(mede 'awk -f /root/conta.awk >/dev/null') s"
echo "$N contas: $(mede "sh -c '$jobs wait'") s"
