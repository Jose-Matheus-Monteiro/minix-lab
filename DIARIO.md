# Diário do projeto

Registro público do que foi feito no minix-lab, em ordem, com o motivo de
cada passo e os links para commits, pull requests e issues. As entradas
mais novas ficam no fim. O trabalho é feito com a ajuda do Claude Code
(os commits trazem `Co-Authored-By: Claude`).

## Recursos públicos usados

| Recurso | Para quê | Origem |
|---|---|---|
| MINIX 3.4.0 (código) | o sistema operacional | <https://github.com/Stichting-MINIX-Research-Foundation/minix> |
| xsrc do MINIX (branch 3.4.0) | código do X11 (Xorg 1.10.6, drivers, xdm) | <https://github.com/Stichting-MINIX-Research-Foundation/xsrc> |
| Pacotes binários do pkgsrc para MINIX 3.4.0 | pkgin, Fluxbox 1.3.2, feh, fontes DejaVu, Dillo, libpng | <http://www.minix3.org/pkgsrc/packages/3.4.0/i386/All/> |
| FOX Toolkit 1.6.59 | biblioteca gráfica do Xfe e do menu Iniciar | <http://fox-toolkit.org/> |
| Xfe 2.2.0 | gerenciador de arquivos | <https://github.com/roland65/xfe> e <https://sourceforge.net/projects/xfe/> |
| QEMU e KVM | máquina virtual no Ubuntu | pacotes do Ubuntu 24.04 |
| Ubuntu 24.04 com GCC 13 | máquina que compila o MINIX | <https://ubuntu.com/> |
| Python 3 e Pillow | gerar papel de parede, ícones e botões | <https://python-pillow.org/> |
| Fontes DejaVu | texto dos ícones gerados e da interface | <https://dejavu-fonts.github.io/> |
| Paleta Nord | inspiração das cores do tema MinixNord | <https://www.nordtheme.com/> |
| GitHub CLI | forks, pull requests e issues | <https://cli.github.com/> |
| Livro "Operating Systems: Design and Implementation" (Tanenbaum e Woodhull) | estudo do MINIX | referência de leitura |

Todos os ícones, botões e imagens do tema foram desenhados por scripts deste
repositório (`desktop-theme/gerar-*.py`, `apps/iniciar/gerar-icones.py`);
nenhuma arte de terceiros é copiada.

## Repositórios e contribuições

| Onde | O quê | Estado |
|---|---|---|
| [Jose-Matheus-Monteiro/minix](https://github.com/Jose-Matheus-Monteiro/minix) (branch `evolucao`) | fork do MINIX com as correções de build e de kernel | ativo |
| [Jose-Matheus-Monteiro/xfe](https://github.com/Jose-Matheus-Monteiro/xfe) | fork do Xfe para as correções enviadas | ativo |
| [MINIX PR #389](https://github.com/Stichting-MINIX-Research-Foundation/minix/pull/389) | correção do travamento com KVM | aberto |
| [MINIX issue #388](https://github.com/Stichting-MINIX-Research-Foundation/minix/issues/388) | 14 drivers de vídeo do X não carregam | aberta |
| [MINIX PR #390](https://github.com/Stichting-MINIX-Research-Foundation/minix/pull/390) | compilar com GCC moderno (binutils gold, LLVM) | aberto |
| [MINIX PR #391](https://github.com/Stichting-MINIX-Research-Foundation/minix/pull/391) | interrupções ligadas cedo antes do `sysexit` | aberto |
| [MINIX PR #392](https://github.com/Stichting-MINIX-Research-Foundation/minix/pull/392) | `pci`/ACPI: pedido de IRQ inválido no barramento raiz | aberto |
| [MINIX PR #393](https://github.com/Stichting-MINIX-Research-Foundation/minix/pull/393) | `mkdir` devolve EEXIST em pasta existente sem permissão | aberto |
| [MINIX PR #394](https://github.com/Stichting-MINIX-Research-Foundation/minix/pull/394) | multinúcleo: fazer o SMP funcionar e escalar (2 a 12 CPUs) | aberto |
| [MINIX PR #395](https://github.com/Stichting-MINIX-Research-Foundation/minix/pull/395) | drivers de vídeo ligados à `libvgahw` (corrige #388) | aberto |
| [MINIX issue #362, comentário](https://github.com/Stichting-MINIX-Research-Foundation/minix/issues/362#issuecomment-7850187380) | como compilar com GCC 13 | publicado |
| [Xfe PR #25](https://github.com/roland65/xfe/pull/25) | `xf_execpath` genérico para sistemas sem `/proc/self/exe` | rascunho |
| [Xfe PR #26](https://github.com/roland65/xfe/pull/26) | criar a pasta dos favoritos antes de gravar | rascunho |
| [Xfe PR #27](https://github.com/roland65/xfe/pull/27) | `xf_mkpath` aceita pasta que já existe | aberto |
| [minix-lab issue #1](https://github.com/Jose-Matheus-Monteiro/minix-lab/issues/1) | acompanhamento dos drivers de vídeo | fechada (PR #395) |

O MINIX oficial não recebe commits desde 2018; as contribuições ficam
registradas para quem procurar a mesma solução.

---

## 2026-12-18

### Compilar e ligar o MINIX

- Clonado o MINIX 3.4.0 e o xsrc, e compilada uma imagem i386 com X11 no
  Ubuntu 24.04.
- O GCC 13 não compila partes antigas da toolchain. Correções no fork:
  `gold` sem `#include <string>`
  ([c26fd323e](https://github.com/Jose-Matheus-Monteiro/minix/commit/c26fd323e)) e
  `ValueMap::hasMD()` no LLVM
  ([983893cf8](https://github.com/Jose-Matheus-Monteiro/minix/commit/983893cf8));
  além disso, `-fcommon` nas flags do host. O
  [PR #355](https://github.com/Stichting-MINIX-Research-Foundation/minix/pull/355),
  de outra pessoa, já tinha as mesmas correções, então não foi aberto outro.
- `run.sh` liga a VM no QEMU com rede, telnet local e monitor; `tools/`
  controla a VM pelo host (`41bfcff`, `711369e`).

### Interface gráfica

- O MINIX vem só com console. Instalados X11 (já no sistema), Fluxbox,
  feh e fontes pelo pkgin.
- Tema MinixNord: estilo do Fluxbox, papel de parede gerado e menu em
  português (`9ec0db8`).

### Porte do Xfe

- FOX 1.6.59 e Xfe 2.2.0 compilados de forma cruzada no host
  (`347ae10`, `00d88a6`, `b0fbab9`). Problemas resolvidos:
  - a libmthread do MINIX recusa atributos de mutex: o FOX passa `NULL`;
  - `xf_execpath` devolvia uma pasta e os ícones não carregavam;
  - o Xfe abortava sem `~/.config`.
- As duas correções que servem a qualquer sistema foram enviadas ao Xfe
  (PRs #25 e #26), e o porte passou a usar a versão enviada (`18c64b6`).

### Vídeo

- Placa VMware SVGA como opção (`27e627d`): de 15% a 36% mais rápida que
  VESA no `x11perf`. O driver só carrega com `Load "vgahw"`: o mesmo
  problema afeta 14 drivers (issue #388). O cursor por hardware não
  aparece na janela do QEMU; usamos cursor por software.

### KVM: correção no kernel

- Com KVM, o MINIX travava sob carga de disco. A causa: o kernel adormece
  a CPU com `sti; hlt`; se uma interrupção chega entre as duas instruções,
  o tratador volta para o `hlt` com as interrupções desligadas, e a CPU
  dorme para sempre. A prova veio do QEMU (CPU no `hlt` com IF=0) e do
  quadro da interrupção na pilha do kernel.
- Correção: o tratador pula o `hlt` nesse caso
  ([8d0ad89e3](https://github.com/Jose-Matheus-Monteiro/minix/commit/8d0ad89e3),
  PR #389). Resultado: de 6 a 20 vezes mais rápido que a emulação (TCG).
- KVM virou o padrão do `run.sh`, com opção de controlador de disco e
  `tools/vm/bench.sh` (`c5fbff7`).

### Menu Iniciar e barra de tarefas

- O Fluxbox 1.3.2 não aceita botões na barra. Criado `apps/iniciar`, um
  programa FOX: botão Iniciar (`74eb35c`) e menu em duas colunas com busca
  (`92abc50`).
- O botão acompanha a barra quando ela muda de lugar, e a barra ganhou
  40 px de altura (`40d6ffc`). Seletor de áreas de trabalho ao lado do
  relógio (`b2acd1d`, `1a34671`).

### Janelas

- Botões redondos estilo Ubuntu na barra de título, gerados como XPM
  porque o Fluxbox do MINIX não lê PNG (`639cb8f`); barra de título de
  42 px e título maior (`a8a3c7e`, `bf1ae93`).

### Ícones na área de trabalho

- O fbdesk do pkgsrc foi testado e descartado (o Fluxbox minimiza as
  janelas dele). Os ícones passaram para o `iniciar`: cada um copia o
  pedaço do papel de parede atrás dele e mistura o PNG com transparência
  suave (`0588982`).
- Arrastar para mover e posições gravadas (`e05ed41`); correção para
  receberem cliques, que no FOX exige `enable()` (`1968486`).

### Usuário comum e administrador

- A sessão gráfica passou a rodar com o usuário `usuario` em vez do root.
  O MINIX não tem `sudo`: "Executar como administrador" (botão direito
  nos ícones), Desligar e Reiniciar abrem um terminal em que o `su` pede
  a senha do root (`c7f9bdf`).
- No MINIX, `mkdir` numa pasta que já existe responde "Permission denied"
  (e não "File exists") quando o usuário não pode escrever na pasta de
  cima. O Xfe falhava ao criar a lixeira; corrigido no porte (`edc517f`).

### Menos saídas sem querer

- Botões Reiniciar e Sair com texto, fora do menu clássico, e Ctrl+Alt+Del
  sem efeito (`44a93c0`).

### Tela de login

- O boot termina numa tela de login gráfica: o xdm do próprio X do MINIX,
  com o tema MinixNord. Sair da sessão volta para ela (`b89ec3e`).

## 2026-12-23 — Multinúcleo (SMP)

O plano das duas melhorias grandes (multinúcleo e 64 bits) está em
[PLANOS.md](PLANOS.md).

### Kernel SMP compilado e ligando as duas CPUs

O suporte a vários núcleos existe no MINIX, mas estava desligado e nem
compilava. Correções na branch `evolucao` do fork:

- `4193eb006`: compilar com `CONFIG_SMP` (includes de `arch_smp.c` e
  `bitmap.h`).
- `9d42922a0`: o `popf` antes do `sysexit` religava as interrupções antes
  da volta ao processo. Uma interrupção nesse instante deixava o cadeado
  único do kernel preso (no SMP) e o estado do processo inconsistente.
  A correção vale também para o kernel normal.
- `be5936165`: `sys_getcpuinfo` copiava a tabela de 8 CPUs para buffers
  de 1 CPU e zerava a pilha dos drivers (pckbd, at_wini e mfs morriam
  com EIP=0).
- `c47fa4cab`: os registradores do `sysenter`/`syscall` são por CPU e só
  eram gravados na CPU de boot; a CPU 1 caía na primeira chamada.
- O SMP precisa do APIC, e o APIC precisa do ACPI antes do PCI: a opção
  de boot 8 usa `no_apic=0 acpi=1`.

Situação (meio do dia): as duas CPUs ligam, o boot passa do VFS e o
`init` roda na CPU 1, mas para por ali. As ferramentas de depuração estão
em `tools/smp/`.

### Multinúcleo funcionando

O MINIX passou a ligar até a tela de login com 2 e com 4 núcleos, e a
rodar contas em paralelo. O que faltava:

- O ACPI morria com um pedido de IRQ inválido e era reiniciado; passou a
  responder "sem IRQ" (`7ca2689ab`). Quem manda o pedido ainda não se sabe.
- A `libsys` corrigida em `be5936165` nunca tinha sido instalada: todos os
  drivers ainda pediam a tabela de CPUs sem informar o tamanho e tinham a
  pilha zerada com 2 CPUs. O kernel agora copia uma entrada só para eles
  (`9d310d6e1`).
- O travamento de verdade: as CPUs auxiliares ligavam o APIC local por um
  endereço virtual que só existe nas tabelas de páginas do VM, mas ainda
  usavam a tabela do boot. O APIC delas ficava desligado, os IPIs se
  perdiam e um processo na fila de uma CPU ociosa nunca rodava (sempre com
  4 CPUs, às vezes com 2). Achado lendo o APIC de cada CPU pelo monitor do
  QEMU (`74baa62d9`).
- O estado da FPU de um processo que trocava de CPU sem estar rodando
  ficava na CPU antiga (`0f86d2f99`).
- O escalonador (`sched`) nunca espalhava os processos: escolhia a CPU de
  novo a cada chamada, achava a CPU 0 "morta" por um contador negativo e
  deixava todos os programas numa CPU só. Agora espalha e migra os
  processos que usam muita CPU (`9e68f768c`).

Medido pelo relógio do Linux (`tools/smp/paralelo.sh`):

| Núcleos | 1 conta | Várias contas juntas |
|---|---|---|
| 2 | 9,3 s | 2 contas: 10,3 s |
| 4 | 9,9 s | 4 contas: 15,9 s (em sequência: ~40 s) |

Achado no caminho: no modo multinúcleo o relógio do MINIX corre umas 6
vezes mais rápido que o real, por isso as medições usam o relógio do
Linux. Fica para a próxima rodada, junto com o pedido inválido ao ACPI.

### Outros

- `run.sh` passa todos os núcleos da máquina para a VM (até 8, depois 16; `CPUS=n`
  muda isso).
- `rc.local` apaga o `/var/run/xdm.pid` antigo antes de iniciar o xdm:
  depois de um desligamento forçado, o xdm achava que já estava rodando e
  a tela de login não aparecia.
- Recursos públicos novos: nenhum (a depuração usou o monitor do QEMU e o
  gdb).

### Relógio do modo multinúcleo

O relógio do MINIX corria 7 vezes rápido demais quando o tique vinha do
timer do APIC (sempre no SMP). Medindo pelo monitor do QEMU, o kernel
contava 413 tiques por segundo em vez de 60. A calibração lia o contador
do APIC nas interrupções do PIT e chegava a 140 MHz, mas no KVM ele conta
a 1 GHz. Agora o timer é medido de novo contra o TSC, numa espera de 10 ms
(`c1895bd9f`). Resultado: 59 tiques por segundo, e em 30 s o relógio do MINIX
fica 0,8% atrás do Linux.

### Todos os núcleos, e multinúcleo como padrão

- O kernel aceitava no máximo 8 CPUs: as entradas de `syscall` e
  `sysenter` de cada CPU eram escritas à mão até a 7. Agora vão até 16
  (`2ea1d0588`), e o `run.sh` passa até 16 núcleos.
- Testado com os 12 núcleos da máquina: as 12 CPUs ligam, e 12 contas
  pesadas juntas levam 22,5 s, uma em cada CPU (uma conta sozinha leva uns
  10 s).
- Teste de carga misto (`tools/smp/carga.sh`): processos criando
  processos, cópias de arquivos com checksum, pipes e contas, 24 ao mesmo
  tempo por 5 minutos. Passou sem erros. Os erros de cópia que apareceram
  na primeira tentativa eram o disco cheio (o `/tmp` da VM tem só 22 MB),
  não o kernel. O teste passou a usar `/usr/tmp`.
- O pedido inválido ao ACPI vinha do `pci`: para dispositivos do
  barramento raiz, ele lia `pcidev[-1]` e mandava lixo (barramento 80,
  dispositivo 37). Corrigido em `3f1d7dc5a`. O boot agora sai limpo.
- O `procfs` do ramdisk passou a ser compilado com SMP: o `/proc/cpuinfo`
  mostra as 12 CPUs a 2611 MHz, sem lixo.
- **O multinúcleo virou a opção padrão do boot** (opção 9, com todos os
  núcleos). A opção 8 é a mesma com a saída do kernel na serial. Testado:
  a VM liga sozinha, com as 12 CPUs, até a tela de login, e a área de
  trabalho abre normalmente. O menu fica em `/etc/boot.cfg.local`, e o
  boot.cfg anterior foi guardado em `/boot.cfg.antes-padrao-smp`.
- `tools/smp/build-smp.sh` refaz toda a compilação multinúcleo. Detalhes e
  próximos passos (o cadeado único do kernel é o que mais limita o ganho)
  no [plano](PLANOS.md).
- Recursos públicos novos: nenhum.

### Pull requests organizados

- As correções foram separadas por assunto em branches próprias, cada uma
  sobre o `master` oficial, e enviadas como PRs #390 a #395 (tabela no
  topo). Antes de abrir, o kernel da branch `smp-fixes` foi compilado nas
  versões normal e multinúcleo.
- O histórico do minix-lab, do fork e das branches do Xfe foi reescrito
  sem a linha de coautoria automática. O conteúdo dos commits não mudou,
  só as mensagens, e por isso os hashes mudaram.

### Cadeado do kernel e escala com muitos núcleos

Medido com 300 `fork`+`exec` por tarefa, dentro do MINIX, com 12 núcleos:

| Etapa | 1 tarefa | 4 tarefas | 12 tarefas |
|---|---|---|---|
| Início | 0,61 s | 2,35 s | 6,91 s |
| Timer do APIC periódico (`534d226a3`) | 0,30 s | 0,95 s | 3,36 s |
| Cadeado com fila, *ticket lock* (`c68e91598`) | 0,25 s | 0,85 s | 2,38 s |
| Timer parado fora do cadeado (`911e630dc`) | 0,20 s | 0,44 s | 1,33 s |
| CPU ociosa espera 50 µs antes de dormir (`7fb55552f`) | 0,08 s | 0,36 s | 1,16 s |

- O timer do APIC era reprogramado a cada tique, e cada escrita no APIC
  é uma saída para o KVM. Agora roda em modo periódico.
- O cadeado era um *spinlock* simples: sob disputa, uma CPU podia esperar
  para sempre. O *ticket lock* atende em ordem de chegada.
- As CPUs ociosas paravam e religavam o timer segurando o cadeado do
  kernel. Agora fazem isso fora dele.
- Uma CPU que fica ociosa olha as filas por 50 µs antes de dormir. Se
  chega trabalho nesse tempo, não precisa de IPI nem de acordar do `hlt`.
- Dois bugs achados no caminho: `ptproc` ficava desatualizado quando o
  CR3 não mudava (`46b7b6cf6`), e uma CPU acordada por interrupção ficava
  com as tabelas de páginas de boot (`8545a221a`).
- A espera pelo cadeado na CPU de boot caiu de 61% para uns 10% do tempo.
- Contas pesadas: 12 juntas levam 21,6 a 23 s contra 10 s de uma. No
  Linux da máquina, a mesma conta faz 4,2 s contra 10,1 s (2,4 vezes): o
  limite agora é o processador (2 núcleos rápidos e 8 econômicos), não o
  MINIX.
- O "travamento na primeira rodada de 12 contas" não era do kernel: a
  linha de comando do `paralelo.sh` passava de 255 caracteres, o terminal
  a cortava e sobrava uma aspa aberta. O script agora usa um laço.
- Tentativa de espalhar os servidores (VM, PM, VFS) pelas CPUs: achou e
  corrigiu o bug do `ptproc`, mas apareceram mais dois problemas: um EOI
  do APIC perdido quando o VM remapeia a memória, e uma corrida entre PM
  e VFS ("process has two calls"). Foi desfeita, e os servidores
  continuam na CPU 0. Com as melhorias acima, eles deixaram de ser o
  gargalo: o VM caiu de 4,66 s para 0,56 s de CPU na rodada de 12 tarefas.
- Teste de carga de 5 minutos com 24 processos, com o kernel final:
  passou.
- `mkdir` numa pasta que já existe, sem permissão no diretório pai,
  agora diz "File exists", como no NetBSD (`534295802`). Isso fazia o
  `mkdir -p` do Xfe falhar.
- Drivers de vídeo: os 14 drivers que usam `vgaHW*` agora são ligados à
  `libvgahw` (`fcf6f0ff6`). O X abre com o driver vmware sem o
  `Load "vgahw"` no `vmware.conf`.
- Recursos públicos novos: nenhum.

### Telas de depuração no modo multinúcleo

- O `is` (F1..F12) lê estruturas do kernel cujo tamanho muda com o SMP,
  e por isso mostrava lixo. O boot multinúcleo agora usa um `is` próprio:
  as entradas passam `service_override=/service/smp`, e o `rc` procura o
  serviço nessa pasta antes de `/service` (`314c91cf8`, também no PR
  #394). Testado: F1 mostra a tabela de processos certa, e F5 mostra as
  variáveis de boot.
- Ao rodar o `update_bootcfg` de dentro do modo multinúcleo, ele ligou o
  APIC nas entradas normais (o plano já avisava). O `/boot.cfg` foi
  refeito à mão a partir do backup. Na primeira tentativa ficou um
  `$rootdevname` sem substituir, e o boot parou sem achar o disco. O boot
  normal resolveu, e a nota no plano agora explica isso.

### Servidores em CPUs próprias

- PM e VFS agora rodam nas CPUs 1 e 2. O VM continua na CPU 0 (veja o
  plano). Isso exigiu corrigir dois bugs que já estavam no MINIX e só
  aparecem quando os servidores rodam ao mesmo tempo:
  - **Mensagens assíncronas misturadas (`37590be85`):** depois de entregar
    uma mensagem, o kernel regravava a entrada inteira na tabela de quem
    enviou, começando pelo campo "entregue". O VFS, rodando em outra CPU,
    via o "entregue", reaproveitava a entrada para um pedido novo, e o
    kernel terminava a cópia por cima com o destino e a mensagem antigos.
    Um pedido do VFS ao `pfs` chegou ao `mfs`, uma thread do VFS ficou
    esperando para sempre, e o sistema travou sob carga. Achado lendo a
    memória da VM travada: a tabela de privilégios do kernel, as threads
    do VFS (percorrendo as tabelas de páginas dele à mão) e o buffer de
    mensagens do kernel, onde estava `VFS: tid 0: expected 9 to reply, not
    65561`. Agora o kernel grava só o resultado e, por último, o "entregue".
  - **`close` de socket (`71cb98bde`):** o VFS mandava o fechamento ao
    driver e suspendia o processo antes de terminar o próprio `close`. Se o
    driver respondia nessa janela, o processo acordava e a próxima chamada
    encontrava a anterior ainda em andamento: "process has two calls".
- O RS não prende mais os serviços de boot na CPU 0 (`9d5a58dca`).
- Testes: duas rodadas de 5 minutos do teste de carga com 24 processos,
  sem erros. Fork/exec (300 por tarefa): 0,10 a 0,11 s com 1 tarefa e 1,11
  a 1,26 s com 12, igual a antes: os servidores já não eram o gargalo.
- Aviso que aparece às vezes e é inofensivo: `VFS misc.c:405: proc ...
  doesn't match known endpoint`, quando o VM pergunta sobre um processo que
  já terminou.
- Recursos públicos novos: nenhum.

### VM numa CPU própria e o que limita a criação de processos

- O VM agora roda na CPU 3 (`3ae8af3a8`), junto com PM (1) e VFS (2). O
  problema do APIC que o prendia na CPU 0 não apareceu mais depois das
  correções anteriores. Testado: três boots e 5 minutos de carga sem erros.
- Balanceamento: com 12 contas pesadas, há uma em cada CPU (amostrado pelo
  monitor do QEMU). As 12 levam 23,9 s contra 10,1 s de uma (2,36 vezes);
  o Linux da máquina faz 2,4 vezes.
- A criação de processos não escala: 1 laço faz um `fork`+`exec` a cada
  0,33 ms, e 12 laços também. Medido com `tools/smp/bkl-tempo.py` (novo) e
  amostras das CPUs: as CPUs de usuário ficam 77% ociosas, e a CPU do VM
  passa 36% do tempo esperando o cadeado do kernel. O VM atende um pedido
  por vez e está no caminho de todo `fork`, `exec` e `exit`.
- Melhoria pequena (`25f6e644d`): os IPIs que acordam outra CPU passaram
  a ser enviados depois de soltar o cadeado, porque cada envio é uma saída
  para o KVM. 12 laços: de 1,23–1,38 s para 1,11–1,18 s. Teste de carga
  passou.
- Os próximos passos (VM com várias threads, cadeados menores no kernel)
  são mudanças grandes, descritas no plano.
- Recursos públicos novos: nenhum.

