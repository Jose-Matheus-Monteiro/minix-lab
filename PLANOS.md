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
- tela de login, área de trabalho, menu Iniciar e rede funcionam;
- 300 `fork`+`exec` por tarefa: 0,08 s com 1 tarefa e 1,16 s com 12 (no início eram 0,61 s e 6,91 s);
- a espera pelo cadeado do kernel na CPU de boot caiu de 61% para uns 10%.

Nas contas pesadas, o MINIX escala como o Linux nesta máquina (2 núcleos
rápidos e 8 econômicos): o limite agora é o processador.

Com 2 e 4 núcleos: duas contas levam 10,3 s contra 9,3 s de uma, e quatro
levam 15,9 s contra 9,9 s (em sequência seriam uns 40 s).

Corrigido, na branch
[`evolucao`](https://github.com/Jose-Matheus-Monteiro/minix/tree/evolucao):

| Commit | Problema |
|---|---|
| `4193eb006` | o kernel e o VM nem compilavam com `CONFIG_SMP` (ordem de includes, `bitmap.h`) |
| `9d42922a0` | o `popf` antes do `sysexit` ligava as interrupções cedo; uma interrupção ali prendia o cadeado do kernel (afeta também o kernel normal) |
| `be5936165`, `9d310d6e1` | `sys_getcpuinfo` copiava todas as CPUs para buffers de 1 e zerava a pilha dos drivers |
| `c47fa4cab` | os registradores do `sysenter` eram gravados só na CPU de boot; a CPU 1 caía na primeira chamada ao kernel |
| `74baa62d9` | as CPUs auxiliares ligavam o APIC por um endereço que só existe nas tabelas de páginas do VM: o APIC ficava desligado, os IPIs se perdiam e um processo na fila de uma CPU ociosa nunca rodava |
| `0f86d2f99` | ao trocar de CPU sem estar rodando, o estado da FPU de um processo ficava na CPU antiga |
| `9e68f768c` | o `sched` escolhia a CPU de novo a cada chamada, achava a CPU 0 "morta" (contador negativo) e nunca movia processos; agora espalha os processos e migra os que usam muita CPU |
| `7ca2689ab` | o ACPI morria com um pedido de IRQ inválido |
| `c1895bd9f` | o relógio corria 7 vezes rápido demais: o timer do APIC era calibrado errado; agora é medido contra o TSC |
| `2ea1d0588` | o kernel aceitava no máximo 8 CPUs; agora 16 (entradas de `syscall` e `sysenter` por CPU) |
| `534d226a3` | o timer do APIC era reprogramado a cada tique (uma saída para o KVM por tique); agora é periódico |
| `c68e91598` | o cadeado do kernel era um *spinlock* simples, injusto sob disputa; agora é um *ticket lock* |
| `911e630dc` | as CPUs ociosas paravam e religavam o timer segurando o cadeado |
| `7fb55552f` | uma CPU ociosa olha as filas por 50 µs antes do `hlt`, sem precisar de IPI |
| `46b7b6cf6` | `ptproc` não era gravado quando o CR3 não mudava |
| `8545a221a` | uma CPU acordada por interrupção ficava com as tabelas de páginas de boot |
| `37590be85` | depois de entregar uma mensagem assíncrona, o kernel regravava a entrada inteira na tabela de quem enviou, com o `flags` primeiro; com o remetente rodando em outra CPU, a entrada reaproveitada ficava misturada e o pedido ia para o servidor errado |
| `71cb98bde` | o VFS acordava um processo que fechava um socket antes de terminar o `close` ("process has two calls") |
| `9d5a58dca` | PM e VFS rodam em CPUs próprias (1 e 2); o RS não prende mais os serviços de boot na CPU 0 |
| `3ae8af3a8` | o VM também roda numa CPU própria (3) |
| `25f6e644d` | os IPIs que acordam outra CPU são enviados depois de soltar o cadeado do kernel |
| `3f1d7dc5a` | o `pci` lia `pcidev[-1]` para dispositivos do barramento raiz e mandava ao ACPI o pedido inválido (barramento 80, dispositivo 37) |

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
multinúcleo liga o APIC também no boot normal. Para editar à mão, troque
`$rootdevname` por `c0d0p0`: só o `update_bootcfg` faz essa substituição.

As telas de depuração (F1..F12) usam um `is` compilado com SMP, instalado
em `/service/smp/is`. As entradas multinúcleo do menu passam
`service_override=/service/smp`, e o `/etc/rc` (vindo de `etc/rc.minix`,
commit `314c91cf8`) procura o serviço nessa pasta antes de `/service`. O
boot normal continua usando `/service/is`.

`tools/smp/` tem também o que foi usado na depuração: a medição de
paralelismo (`paralelo.sh`), o teste de carga (`carga.sh`), a leitura da
tabela de processos pela memória da VM (`procdump.py`), o histórico do
cadeado do kernel (`bkl-ring.sh`) e um patch com essa instrumentação
(`instrumentacao.patch`).

### Próximos passos

O balanceamento já põe uma conta pesada em cada CPU, e com contas o MINIX
escala como o Linux nesta máquina. O que ainda não escala é a criação de
processos: 12 laços de `fork`+`exec` levam 12 vezes o tempo de um. Todo
`fork`, `exec` e `exit` passa pelo VM, que atende um pedido por vez e já
fica ocupado o tempo todo; na CPU dele, 36% do tempo é espera pelo
cadeado do kernel (`tools/smp/bkl-tempo.py` mede isso).

1. **VM com várias threads**, ou partes do trabalho de `fork` feitas sem
   passar por ele. É uma mudança grande no servidor de memória.
2. **Cadeados menores no kernel:** permitir que as cópias de memória entre
   processos (`phys_copy`, `lin_lin_copy`) rodem sem o cadeado único,
   protegendo só os processos envolvidos.
3. Testar em hardware real (fora do KVM).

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
