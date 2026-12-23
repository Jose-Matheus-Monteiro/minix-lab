#!/usr/bin/env bash
# Teste de carga misto no MINIX multinúcleo: por SEGUNDOS (padrão 120), roda
# ao mesmo tempo processos que criam muitos outros (fork/exec), que leem e
# escrevem arquivos, que usam pipes e que só fazem contas. No fim confere se
# o sistema ainda responde, se os arquivos copiados batem e se o kernel
# escreveu algum panic na serial.
# Uso: carga.sh [SEGUNDOS] [CÓPIAS de cada tipo, padrão 3]  (VM com telnet e o
# servidor HTTP em 127.0.0.1:8765 servindo $SMP_TMP/serve, como no smp-ciclo.sh)
set -u
cd "$(dirname "$0")/../.."
SEG=${1:-120}
N=${2:-3}
SH="python3 -I tools/vm-sh.py"
SERIAL=${SMP_TMP:-/tmp/minix-smp}/serial.log

# os arquivos ficam em /usr/tmp: a raiz (/tmp) tem poucos MB livres
cat > /tmp/carga-minix.sh <<EOF
D=/usr/tmp/carga; mkdir -p \$D
fim=\$((\$(date +%s) + $SEG))
dd if=/dev/urandom of=\$D/c.orig bs=64k count=64 2>/dev/null
cksum < \$D/c.orig > \$D/c.sum
for k in \$(seq 1 $N); do
  ( while [ \$(date +%s) -lt \$fim ]; do ls -l /usr/bin > /dev/null; date > /dev/null; done ) &
  ( i=0; while [ \$(date +%s) -lt \$fim ]; do cp \$D/c.orig \$D/c.\$k; cksum < \$D/c.\$k | cmp -s - \$D/c.sum || echo ERRO-COPIA-\$k; i=\$((i+1)); done; rm -f \$D/c.\$k ) &
  ( while [ \$(date +%s) -lt \$fim ]; do cat \$D/c.orig | wc -c > /dev/null; done ) &
  ( while [ \$(date +%s) -lt \$fim ]; do awk 'BEGIN{for(i=0;i<2000000;i++)s+=i*i}'; done ) &
done
wait
rm -rf \$D
echo CARGA-OK
EOF

L=$(wc -l < "$SERIAL" 2>/dev/null || echo 0)
# a VM baixa o script do servidor HTTP do ciclo de teste (smp-ciclo.sh)
mkdir -p "${SMP_TMP:-/tmp/minix-smp}/serve"
cp /tmp/carga-minix.sh "${SMP_TMP:-/tmp/minix-smp}/serve/carga.sh"
timeout 60 $SH "ftp -V -o /tmp/carga.sh http://10.0.2.2:8765/carga.sh && echo copiado" 40 | tr -d '\0' | grep -a "^copiado" >/dev/null || { echo "falhou ao copiar o script"; exit 1; }
s=$(date +%s)
out=$(timeout $((SEG + 240)) $SH "sh /tmp/carga.sh" $((SEG + 200)) 2>&1 | tr -d '\0')
e=$(date +%s)
echo "$out" | grep -a "ERRO-" | sort | uniq -c
echo "$out" | grep -aq "CARGA-OK" && echo "carga terminou em $((e - s)) s" || echo "carga NÃO terminou ($((e - s)) s)"
timeout 30 $SH "uptime" 20 | tr -d '\0' | grep -aq "load" && echo "sistema responde" || echo "sistema NÃO responde"
tail -n +$((L + 1)) "$SERIAL" 2>/dev/null | grep -aiE "panic|assert|exception|pagefault" | head -5
