#!/usr/bin/env bash
# Depura um programa do Xfe que aborta no MINIX: linka uma cópia com mxdbg.o
# (fxerror imprime a pilha via backtrace()), roda na VM e traduz os endereços.
# Requer a VM ligada (run.sh) e tools/serve.sh rodando.
# Uso: ports/dbg/run-dbg.sh [xfe|xfw|xfi|xfa|xfp] [segundos]
# Se o X não estiver em :0, defina MINIX_DISPLAY (ex.: MINIX_DISPLAY=:1).
set -e
P=$(cd "$(dirname "$0")/.." && pwd); R=$(dirname "$P"); B=${1:-xfe}
. "$P/env.sh" >/dev/null
$CXX $CXXFLAGS -c "$P/dbg/mxdbg.cpp" -o "$P/dbg/mxdbg.o"
cd "$P/src/xfe-2.2.0/src"
mv $B $B.good
CMD=$(make -n $B CPPFLAGS="$CPPFLAGS" LDFLAGS="$LDFLAGS -Wl,--allow-multiple-definition" | grep -E "\-o $B " | head -1)
mv $B.good $B
CMD=${CMD/-o $B /-o $B.dbg $P/dbg/mxdbg.o }; eval "$CMD -lexecinfo"
mkdir -p "$R/out" && cp $B.dbg "$R/out/"
OUT=$("$R/tools/vm-sh.py" "ftp -o /tmp/$B.dbg http://10.0.2.2:8765/$B.dbg >/dev/null; chmod +x /tmp/$B.dbg; cd /root; (DISPLAY=${MINIX_DISPLAY:-:0} /tmp/$B.dbg /root > /tmp/xd.log 2>&1 &); sleep ${2:-60}; cat /tmp/xd.log" 200 | tr -d '\0')
echo "$OUT" | tail -4
ADDR=$(echo "$OUT" | grep MXBT | head -1 | cut -d' ' -f2-)
[ -n "$ADDR" ] && i586-elf32-minix-addr2line -f -C -e $B.dbg $ADDR | grep -v "^??"
