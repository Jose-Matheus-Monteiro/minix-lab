#!/usr/bin/env bash
# Liga o MINIX no QEMU, pelo bootloader da imagem (janela gráfica).
# Login: root (sem senha na imagem nova; com a senha, se definida com passwd). Interface gráfica: startx. Desligar: shutdown -h now
# Sem KVM de propósito: com KVM o MINIX trava sob I/O de disco pesado.
# Para testar com KVM mesmo assim: ACCEL=kvm ./run.sh
# Placa de vídeo emulada: VGA=std (padrão, driver vesa no X) ou VGA=vmware
# (driver vmware do X: aceleração 2D e cursor por hardware).
cd "$(dirname "$0")"
# Se for chamado de dentro do VS Code (snap), remove as variáveis que fazem o
# QEMU carregar bibliotecas GTK/glibc do snap e quebrar.
if [ -n "$SNAP" ]; then
  unset GTK_PATH GTK_EXE_PREFIX GTK_IM_MODULE_FILE GDK_PIXBUF_MODULE_FILE \
        GDK_PIXBUF_MODULEDIR GIO_MODULE_DIR GSETTINGS_SCHEMA_DIR LOCPATH
  [ -n "$XDG_DATA_DIRS_VSCODE_SNAP_ORIG" ] && export XDG_DATA_DIRS="$XDG_DATA_DIRS_VSCODE_SNAP_ORIG"
  [ -n "$XDG_CONFIG_DIRS_VSCODE_SNAP_ORIG" ] && export XDG_CONFIG_DIRS="$XDG_CONFIG_DIRS_VSCODE_SNAP_ORIG"
fi
# Monitor do QEMU em .qemu-monitor.sock (para automação: sendkey, screendump).
# Telnet do MINIX acessível só em localhost:2323.
rm -f .qemu-monitor.sock
exec qemu-system-i386 -accel "${ACCEL:-tcg}" -m 1024M \
  -display gtk,zoom-to-fit=on -vga "${VGA:-std}" \
  -drive file=src/minix_x86.img,format=raw,if=ide \
  -netdev user,id=n0,hostfwd=tcp:127.0.0.1:2323-:23 -device e1000,netdev=n0 \
  -monitor unix:.qemu-monitor.sock,server,nowait \
  "$@"
