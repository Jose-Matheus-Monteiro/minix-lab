#!/usr/bin/env bash
# Serve a pasta out/ por HTTP só para a VM (127.0.0.1:8765).
# Dentro do MINIX: ftp -o /tmp/arquivo http://10.0.2.2:8765/arquivo
D=$(cd "$(dirname "$0")/.." && pwd)/out
mkdir -p "$D" && cd "$D" && exec python3 -I -m http.server 8765 --bind 127.0.0.1
