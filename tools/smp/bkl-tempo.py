#!/usr/bin/env python3
# Mede, por CPU, o tempo no kernel e o tempo esperando o cadeado do kernel
# (kernel_ticks e bkl_ticks) durante um comando rodado na VM por telnet.
# Uso: bkl-tempo.py "comando"   (12 CPUs; TSC de 2,611 GHz)
import sys, time, subprocess, importlib.util
spec = importlib.util.spec_from_file_location('pd', '/home/josematheusmonteiro/Documentos/MINIX/tools/smp/procdump.py')
P = {'__file__': spec.origin}
exec(compile(open(spec.origin).read().split('\ndef main')[0], 'pd', 'exec'), P)
N = 12
def snap():
    out = {}
    for name in ('kernel_ticks', 'bkl_ticks'):
        d = P['readmem'](P['sym'](name), 8 * N)
        out[name] = [int.from_bytes(d[8*i:8*i+8], 'little') for i in range(N)]
    return out
a = snap(); t0 = time.time()
cmd = sys.argv[1]
subprocess.run(['timeout', '120', 'python3', '-I', 'tools/vm-sh.py', cmd, '100'], stdout=subprocess.DEVNULL)
b = snap(); el = time.time() - t0
tsc = 2.611e9
print('janela %.2f s' % el)
for i in range(N):
    k = (b['kernel_ticks'][i] - a['kernel_ticks'][i]) / tsc
    l = (b['bkl_ticks'][i] - a['bkl_ticks'][i]) / tsc
    print('cpu%-2d no kernel %.2f s  esperando cadeado %.2f s' % (i, k, l))
