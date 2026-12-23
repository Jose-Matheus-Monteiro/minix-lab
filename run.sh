#!/usr/bin/env bash
# Liga o MINIX no QEMU, pelo bootloader da imagem (janela gráfica).
# Login: root (sem senha na imagem nova; com a senha, se definida com passwd). Interface gráfica: startx. Desligar: shutdown -h now
# Usa KVM por padrão. Exige o kernel com a correção do travamento em halt_cpu
# (branch evolucao do fork, PR Stichting-MINIX-Research-Foundation/minix#389):
# com o kernel original, o MINIX trava sob KVM em I/O de disco pesado.
# Sem KVM (emulação, bem mais lenta): ACCEL=tcg ./run.sh
# Placa de vídeo emulada: VGA=std (padrão, driver vesa no X) ou VGA=vmware
# (driver vmware do X: aceleração 2D e cursor por hardware).
# Controlador de disco: DISK=ide (padrão, driver at_wini), DISK=virtio
# (driver virtio_blk, detectado sozinho) ou DISK=ahci (exige ahci=yes no boot).
# Núcleos: por padrão a VM recebe todos os da máquina (até 16, o máximo do
# kernel SMP); CPUS=n escolhe outro número. O kernel normal usa só um; os
# demais ficam parados até o boot pela opção SMP do menu (experimental).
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
IMG=src/minix_x86.img
case "${DISK:-ide}" in
  ide)    DRIVE=(-drive "file=$IMG,format=raw,if=ide") ;;
  virtio) DRIVE=(-drive "file=$IMG,format=raw,if=virtio") ;;
  ahci)   DRIVE=(-drive "file=$IMG,format=raw,if=none,id=d0" -device ahci,id=ahci -device ide-hd,drive=d0,bus=ahci.0) ;;
  *) echo "DISK deve ser ide, virtio ou ahci" >&2; exit 1 ;;
esac
CPUS=${CPUS:-$(nproc)}
[ "$CPUS" -gt 16 ] && CPUS=16
exec qemu-system-i386 -accel "${ACCEL:-kvm}" -m 1024M -smp "$CPUS" \
  -display gtk,zoom-to-fit=on -vga "${VGA:-std}" \
  "${DRIVE[@]}" \
  -netdev user,id=n0,hostfwd=tcp:127.0.0.1:2323-:23 -device e1000,netdev=n0 \
  -monitor unix:.qemu-monitor.sock,server,nowait \
  "$@"
