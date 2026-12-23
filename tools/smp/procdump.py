#!/usr/bin/env python3
"""Lê a tabela de processos do kernel SMP pela memória física (monitor QEMU)
e lista os processos em uso: nome, endpoint, cpu, flags e quem esperam."""
import os, re, socket, subprocess, sys

# Offsets de struct proc do kernel SMP de 2026-12-23 (CONFIG_MAX_CPUS=8);
# recalcule com offsetof() se a estrutura mudar.
BASE = os.path.abspath(os.path.join(os.path.dirname(__file__), '../..'))
KERNEL = BASE + '/obj-smp/minix/kernel/kernel'
NM = subprocess.check_output('ls -d %s/obj.i386/tooldir.*/bin' % BASE, shell=True).decode().strip() + '/i586-elf32-minix-nm'
SZ, NTASKS, NPROCS = 576, 5, 256
OFF = dict(name=256, rts=80, misc=84, ep=272, getfrom=232, sendto=236, cpu=108, pc=36)
RTS = {0x1: 'SLOT_FREE', 0x2: 'PROC_STOP', 0x4: 'SENDING', 0x8: 'RECEIVING',
       0x10: 'SIGNALED', 0x20: 'SIG_PENDING', 0x40: 'P_STOP', 0x80: 'NO_PRIV',
       0x100: 'NO_ENDPOINT', 0x200: 'VMINHIBIT', 0x400: 'PAGEFAULT',
       0x800: 'VMREQUEST', 0x1000: 'VMREQTARGET', 0x4000: 'PREEMPTED',
       0x8000: 'NO_QUANTUM', 0x10000: 'BOOTINHIBIT'}

def sym(name):
    for l in subprocess.check_output([NM, KERNEL]).decode().splitlines():
        p = l.split()
        if len(p) == 3 and p[2] == name:
            return int(p[0], 16)
    raise SystemExit('símbolo não achado: ' + name)

def mon(cmd):
    s = socket.socket(socket.AF_UNIX)
    s.connect(BASE + '/.qemu-monitor.sock')
    s.settimeout(3)
    buf = b''
    try:
        while not buf.endswith(b'(qemu) '):
            buf += s.recv(65536)
    except socket.timeout:
        pass
    s.sendall((cmd + '\n').encode())
    buf = b''
    try:
        while True:
            d = s.recv(1 << 20)
            if not d:
                break
            buf += d
            if buf.rstrip().endswith(b'(qemu)') and buf.count(b'\n') > 2:
                break
    except socket.timeout:
        pass
    s.close()
    return re.sub(r'\x1b\[[0-9;]*[A-Za-z]', '', buf.decode('latin1'))

def readmem(addr, n):
    # o kernel é mapeado em todo espaço: lê o endereço virtual pelo monitor
    # ('x'), em pedaços, porque respostas grandes do monitor vêm cortadas
    words = []
    for off in range(0, n, 2048):
        cnt = min(2048, n - off) // 4
        out = mon('x/%dxw 0x%x' % (cnt, addr + off))
        got = []
        for l in out.splitlines():
            m = re.match(r'^([0-9a-f]{8}):\s+(.*)', l.strip())
            if m:
                got += [int(w, 16) for w in m.group(2).split()]
        words += got[:cnt]
    return b''.join(w.to_bytes(4, 'little') for w in words)

def main():
    base = sym('proc')
    data = readmem(base, SZ * (NTASKS + NPROCS))
    for i in range(NTASKS + NPROCS):
        p = data[i * SZ:(i + 1) * SZ]
        if len(p) < SZ:
            break
        u32 = lambda o: int.from_bytes(p[o:o + 4], 'little')
        i32 = lambda o: int.from_bytes(p[o:o + 4], 'little', signed=True)
        rts = u32(OFF['rts'])
        if rts & 0x1:
            continue
        name = p[OFF['name']:OFF['name'] + 16].split(b'\0')[0].decode('latin1')
        flags = '|'.join(v for k, v in RTS.items() if rts & k) or 'RUNNABLE'
        extra = ''
        if rts & 0x4:
            extra += ' sendto=%d' % i32(OFF['sendto'])
        if rts & 0x8:
            extra += ' getfrom=%d' % i32(OFF['getfrom'])
        print('%-12s ep=%-6d cpu=%d pc=%08x misc=%05x %s%s' % (name, i32(OFF['ep']), u32(OFF['cpu']), u32(OFF['pc']), u32(OFF['misc']), flags, extra))

main()
