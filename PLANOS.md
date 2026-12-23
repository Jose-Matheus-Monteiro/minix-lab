# Planos: multinúcleo e 64 bits

Duas melhorias grandes no núcleo do MINIX. O andamento de cada uma fica
registrado no [diário](DIARIO.md).

## 1. Multinúcleo (SMP)

O MINIX 3 já tem código para vários núcleos, escrito por volta de 2010 e
desligado por padrão desde então. Ele liga com `CONFIG_SMP=yes`, que vale
para o kernel e para os servidores que dependem dele (pm, sched, vm, rs,
mib).

### Situação em 2026-12-23

As duas CPUs ligam sob KVM, e o sistema chega até o `init`, que roda na
segunda CPU. Daí em diante, respostas de servidores da CPU 0 a processos da
CPU 1 não chegam, e o boot para. É o próximo bug.

Corrigidos até agora, na branch
[`evolucao`](https://github.com/Jose-Matheus-Monteiro/minix/tree/evolucao):

| Commit | Problema |
|---|---|
| `1f3dd1f01` | o kernel e o VM nem compilavam com `CONFIG_SMP` (ordem de includes, `bitmap.h`) |
| `d534b85e8` | o `popf` antes do `sysexit` ligava as interrupções cedo; uma interrupção ali prendia o cadeado do kernel (afeta também o kernel normal) |
| `5e25a8367` | `sys_getcpuinfo` copiava 8 CPUs para buffers de 1 e zerava a pilha dos drivers |
| `041b5aa20` | os registradores do `sysenter` eram gravados só na CPU de boot; a CPU 1 caía na primeira chamada ao kernel |

### Como testar

No menu de boot, a opção 8 ("Start MINIX 3 SMP") carrega o kernel e os
servidores SMP de `/boot/minix/3.4.0-smp`, com `no_apic=0 acpi=1` (o SMP
exige o APIC) e a saída do kernel na serial. O `run.sh` passa todos os
núcleos da máquina para a VM (até 8). Compilação separada, sem mexer na
normal:

```sh
# wrapper do nbmake apontando os objetos para obj-smp/
T=$(ls -d obj.i386/tooldir.*)/bin
sed "s|/obj.i386,|/../obj-smp,|" $T/nbmake-i386 > obj-smp/nbmake-smp
for d in kernel servers/pm servers/sched servers/vm servers/rs servers/mib; do
  (cd src/minix/$d && ../../../obj-smp/nbmake-smp CONFIG_SMP=yes CONFIG_MAX_CPUS=8 obj dependall)
done
```

`tools/smp/` tem o que foi usado na depuração: o ciclo de teste
(`smp-ciclo.sh`), a leitura da tabela de processos pela memória da VM
(`procdump.py`), o histórico do cadeado do kernel (`bkl-ring.sh`) e o
patch com essa instrumentação (`instrumentacao.patch`).

### Próximos passos

1. Achar por que as mensagens entre CPUs se perdem (entrega para processo
   em outra CPU e o IPI que acorda a CPU ociosa).
2. Boot completo com 2 núcleos; depois 4 e 8; rodar `tools/vm/bench.sh`.
3. Escalonador: hoje os servidores ficam todos na CPU 0 e um processo nunca
   troca de CPU (`FIXME` em `sched/schedule.c`). Balancear a carga.
4. Medir o custo do cadeado único do kernel (`bkl_ticks`, já contado pelo
   kernel) e só então pensar em cadeados menores.
5. Tornar o SMP a opção padrão do boot.

## 2. 64 bits (x86-64)

Não existe nada de 64 bits no MINIX: o kernel tem só `i386` e `earm`.
É um porte novo, e longo. O SMP vem antes, porque os dois mexem nas mesmas
partes do kernel e um SMP estável facilita o porte.

### Etapas

1. **Toolchain:** alvo `x86_64-elf-minix` no clang e no binutils do
   `build.sh` (o NetBSD já conhece `amd64`; falta o lado MINIX).
2. **Kernel mínimo:** `arch/x86_64` com entrada em modo longo pelo
   multiboot (o bootloader entrega 32 bits), paginação de 4 níveis, GDT,
   IDT e TSS de 64 bits, troca de contexto e `syscall`/`sysret`. Meta:
   imprimir na serial e tratar o relógio.
3. **Mensagens:** revisar os 256 formatos de mensagem de 56 bytes em
   `minix/include/minix/ipc.h` para campos de 8 bytes (ponteiros,
   `vir_bytes`), mantendo o tamanho fixo.
4. **VM:** tabela de páginas de 4 níveis em `servers/vm/arch/x86_64`.
5. **libc, ld.so e libsys** para x86-64; depois os servidores e drivers,
   um a um, até o `init` e o shell.
6. **Userland:** comandos, pkgsrc e por fim o X.

Cada etapa termina com algo que dá para testar no QEMU
(`qemu-system-x86_64`). A estimativa é de meses.
