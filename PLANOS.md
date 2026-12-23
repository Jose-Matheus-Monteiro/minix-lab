# Planos: multinúcleo e 64 bits

Duas melhorias grandes no núcleo do MINIX. O andamento de cada uma fica
registrado no [diário](DIARIO.md).

## 1. Multinúcleo (SMP)

O MINIX 3 já tem código para vários núcleos, escrito por volta de 2010 e
desligado por padrão desde então. Ele liga com `CONFIG_SMP=yes`, que vale
para o kernel e para os servidores que dependem dele (pm, sched, vm, rs,
mib).

### Situação em 2026-12-23

**Funciona e é o padrão do boot.** A VM liga sozinha no modo multinúcleo
(opção 9 do menu) com todos os núcleos que o `run.sh` passa: até 16, o
máximo do kernel. Testado com 12 núcleos (os da máquina de desenvolvimento):

- as 12 CPUs ligam, e o `/proc/cpuinfo` mostra as 12 a 2611 MHz;
- 12 contas pesadas juntas levam 22,5 s, uma em cada CPU, contra uns 10 s de uma conta sozinha;
- teste de carga misto (`tools/smp/carga.sh`: fork/exec, cópias com checksum, pipes e contas) por 5 minutos, com 24 processos ao mesmo tempo, sem erros;
- tela de login, área de trabalho, menu Iniciar e rede funcionam.

Com 2 e 4 núcleos: duas contas levam 10,3 s contra 9,3 s de uma, e quatro
levam 15,9 s contra 9,9 s (em sequência seriam uns 40 s).

Corrigido, na branch
[`evolucao`](https://github.com/Jose-Matheus-Monteiro/minix/tree/evolucao):

| Commit | Problema |
|---|---|
| `1f3dd1f01` | o kernel e o VM nem compilavam com `CONFIG_SMP` (ordem de includes, `bitmap.h`) |
| `d534b85e8` | o `popf` antes do `sysexit` ligava as interrupções cedo; uma interrupção ali prendia o cadeado do kernel (afeta também o kernel normal) |
| `5e25a8367`, `8a9b86241` | `sys_getcpuinfo` copiava todas as CPUs para buffers de 1 e zerava a pilha dos drivers |
| `041b5aa20` | os registradores do `sysenter` eram gravados só na CPU de boot; a CPU 1 caía na primeira chamada ao kernel |
| `720308b6e` | as CPUs auxiliares ligavam o APIC por um endereço que só existe nas tabelas de páginas do VM: o APIC ficava desligado, os IPIs se perdiam e um processo na fila de uma CPU ociosa nunca rodava |
| `01e728b1c` | ao trocar de CPU sem estar rodando, o estado da FPU de um processo ficava na CPU antiga |
| `3085a28c7` | o `sched` escolhia a CPU de novo a cada chamada, achava a CPU 0 "morta" (contador negativo) e nunca movia processos; agora espalha os processos e migra os que usam muita CPU |
| `8054755e0` | o ACPI morria com um pedido de IRQ inválido |
| `6476b3461` | o relógio corria 7 vezes rápido demais: o timer do APIC era calibrado errado; agora é medido contra o TSC |
| `893626891` | o kernel aceitava no máximo 8 CPUs; agora 16 (entradas de `syscall` e `sysenter` por CPU) |
| `186634c5a` | o `pci` lia `pcidev[-1]` para dispositivos do barramento raiz e mandava ao ACPI o pedido inválido (barramento 80, dispositivo 37) |

### Como compilar e instalar

```sh
tools/smp/build-smp.sh        # objetos em obj-smp/, CONFIG_MAX_CPUS=16
```

O script compila com `CONFIG_SMP=yes` o kernel, os servidores que dependem
dele (pm, sched, vm, rs, mib, is) e o `procfs`, monta uma imagem de ramdisk
com esse `procfs` e gera o driver `memory`, que a leva. No MINIX, eles vão
para `/boot/minix/3.4.0-smp/` com os nomes `kernel`, `mod02_rs`,
`mod03_pm`, `mod04_sched`, `mod06_memory`, `mod08_mib` e `mod09_vm`. Os
outros módulos são os do boot normal. `tools/smp/smp-ciclo.sh` faz a cópia
e reinicia a VM.

O menu de boot vem de `/etc/boot.cfg.local`, que tem duas entradas: o
multinúcleo com a saída do kernel na serial (depuração) e o multinúcleo
normal, que é o padrão. As duas usam `no_apic=0 acpi=1`, porque o SMP
exige o APIC. Cuidado: o `update_bootcfg` copia `no_apic` e `acpi` do boot
atual para **todas** as entradas, então rodá-lo de dentro do modo
multinúcleo liga o APIC também no boot normal.

O `/service/is` (as telas de depuração F1..F12) continua sendo o normal e
mostra dados errados no modo multinúcleo. Não afeta o resto do sistema.

`tools/smp/` tem também o que foi usado na depuração: a medição de
paralelismo (`paralelo.sh`), o teste de carga (`carga.sh`), a leitura da
tabela de processos pela memória da VM (`procdump.py`), o histórico do
cadeado do kernel (`bkl-ring.sh`) e um patch com essa instrumentação
(`instrumentacao.patch`).

### Próximos passos

1. **Cadeado único do kernel:** só uma CPU por vez roda código do kernel.
   Medir quanto as CPUs esperam por ele (`bkl_ticks`) e pensar em cadeados
   menores. É o que limita o ganho com muitos núcleos (12 contas em 22,5 s,
   não em 10 s).
2. **Servidores numa CPU só:** pm, vfs, vm e os drivers rodam todos na CPU
   de boot. Distribuí-los aliviaria a CPU 0.
3. **Balanceamento:** um processo só migra quando gasta o quantum inteiro e
   a diferença é de 2 processos ocupados.
4. Um travamento visto uma vez, na primeira rodada de 12 contas logo após
   o boot; cinco repetições passaram e a causa não foi achada.
5. Sobra um atraso de 0,8% no relógio, do timer one-shot.
6. Testar em hardware real (fora do KVM).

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
