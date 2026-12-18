#!/usr/bin/env bash
# Compila o "iniciar" para o MINIX (FOX estático, como o Xfe).
# Requer o FOX já compilado: ports/build-fox.sh
set -euo pipefail
D=$(cd "$(dirname "$0")" && pwd)
. "$D/../../ports/env.sh"
cd "$D"
$CXX $CPPFLAGS $CXXFLAGS $(fox-config --cflags) -o iniciar iniciar.cpp \
  $LDFLAGS $(fox-config --libs) -lc++ -lm -lmthread
$STRIP iniciar
echo "Binário: $D/iniciar"
