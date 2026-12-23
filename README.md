# minix-lab

Projeto pessoal para evoluir o [MINIX 3](https://www.minix3.org/): compilar o
sistema em máquinas atuais, deixá-lo usável no dia a dia e, a partir daí, mexer
no próprio sistema (kernel, servidores, drivers).

O código do MINIX fica num fork separado, na branch
[`evolucao`](https://github.com/Jose-Matheus-Monteiro/minix/tree/evolucao).
Este repositório guarda o resto: scripts para rodar a VM, o tema do desktop,
os ports de programas e a documentação.

O que foi feito, passo a passo, e os recursos públicos usados estão no
[diário do projeto](DIARIO.md). Os planos de multinúcleo e 64 bits estão em [PLANOS.md](PLANOS.md).

![](https://img.shields.io/badge/MINIX-3.4.0-blue) ![](https://img.shields.io/badge/arch-i386-lightgrey)

## Situação

| Item | Estado |
|---|---|
| Build do MINIX num Ubuntu 24.04 (GCC 13) | ✅ com 2 correções (no fork) |
| Boot no QEMU, rede, telnet | ✅ |
| X11 nativo (Xorg + driver VESA) | ✅ |
| Desktop Fluxbox com tema próprio (MinixNord) | ✅ |
| Gerenciador de arquivos Xfe 2.2.0 (porte novo) | ✅ |
| Menu Iniciar em duas colunas, com busca (`apps/iniciar`) | ✅ |
| Boot com KVM | ✅ com a correção no kernel ([PR #389](https://github.com/Stichting-MINIX-Research-Foundation/minix/pull/389)), de 6 a 20× mais rápido que TCG |

## Estrutura

```
src/            fork do MINIX (branch evolucao)  — não versionado aqui
xsrc/           código do X11 do MINIX (branch 3.4.0) — não versionado aqui
obj.i386/       saída do build — não versionado
run.sh          liga a VM no QEMU
tools/          controle da VM pelo host (telnet, monitor do QEMU, HTTP)
desktop-theme/  tema MinixNord para o Fluxbox (arquivos que vão para a VM)
ports/          compilação cruzada de programas para o MINIX (FOX + Xfe)
apps/           programas próprios para o desktop (iniciar)
```

## Como montar do zero

Testado num Ubuntu 24.04 (x86_64), GCC 13, 12 núcleos. O primeiro build leva
de 30 a 60 minutos.

```sh
mkdir MINIX && cd MINIX
git clone https://github.com/Jose-Matheus-Monteiro/minix-lab.git .
git clone -b evolucao https://github.com/Jose-Matheus-Monteiro/minix.git src
git clone -b 3.4.0 https://github.com/Stichting-MINIX-Research-Foundation/xsrc.git xsrc

cd src
HOST_CFLAGS="-O -fcommon" HOST_CXXFLAGS="-O -std=gnu++11 -fcommon" JOBS=$(nproc) \
  bash releasetools/x86_hdimage.sh -X ../xsrc -x
cd ..
./run.sh
```

Notas sobre o build:

- `-fcommon` é necessário porque o GCC 10+ mudou o padrão para `-fno-common`
  e algumas ferramentas antigas do host dependem do comportamento anterior.
  Se trocar as flags, apague `obj.i386/tools/<ferramenta>`, porque o configure
  guarda as flags em cache.
- Em build incremental com X11, se faltarem pastas em `usr/X11R7`, rode
  `nbmake-i386 MKX11=yes DESTDIR=.../obj.i386/destdir.i386 distrib-dirs`
  a partir de `src/etc/mtree`.

## Usando a VM

`./run.sh` abre o QEMU numa janela. Faça login como `root` (a imagem
recém-gerada não tem senha; depois do `passwd` da configuração abaixo, ela
passa a valer também no console) e rode `startx` para a interface gráfica. Para desligar, use
`shutdown -h now`. Nunca mate o QEMU com o MINIX ligado: o disco fica sujo.

- Usa KVM por padrão (precisa do kernel do fork; o original trava sob KVM).
  `ACCEL=tcg ./run.sh` para usar emulação.
- Controlador de disco: `DISK=ide` (padrão), `DISK=virtio` ou `DISK=ahci`
  (este exige `ahci=yes` no boot).
- `tools/vm/bench.sh` mede CPU e disco dentro da VM, para comparar configurações.
- Placa de vídeo: VESA por padrão. Com `VGA=vmware ./run.sh` e, no MINIX,
  `startx -- -config vmware.conf` (arquivo em `/etc/X11/vmware.conf`, cópia
  de `desktop-theme/root/vmware.conf`; o X de um usuário comum só aceita
  nome relativo em `-config`), o X usa o driver `vmware`, que é de
  15% a 36% mais rápido no `x11perf`. Limitações: sem aceleração Render/3D
  (exigem um driver de GPU no sistema), cursor por software (o cursor por
  hardware não aparece na janela do QEMU) e console com cores trocadas
  depois de sair do X. O driver só carrega com `Load "vgahw"`
  ([#388](https://github.com/Stichting-MINIX-Research-Foundation/minix/issues/388)).
- Telnet da VM em `127.0.0.1:2323` (só localhost).
- Monitor do QEMU em `.qemu-monitor.sock`.

### Usuário comum e "Executar como administrador"

A interface roda com um usuário comum, `usuario` (senha inicial `minix`), e
não como root: o `Xorg` do MINIX é setuid, então funciona assim. O usuário
está no grupo `wheel`, o que permite usar o `su`. Para criar:

```sh
useradd -m -g users -G wheel -s /bin/sh -p "$(pwhash minix)" usuario
cd /root && tar -cf - .fluxbox .xinitrc .Xresources .config | (cd /home/usuario && tar -xf -)
chown -R usuario:users /home/usuario
cp /root/vmware.conf /etc/X11/
```

A VM abre direto na tela de login gráfica (abaixo); o `startx` pelo console
continua funcionando (`startx -- -config vmware.conf` com a placa VMware).
Para mudar a senha: `passwd`.

O MINIX não tem `sudo`. "Executar como administrador" (botão direito nos
ícones da área de trabalho) e os botões Desligar e Reiniciar abrem um
terminal pequeno em que o `su` pede a senha do root
(`apps/iniciar/iniciar-admin`).

### Tela de login

O boot termina numa tela de login gráfica: o `xdm`, que já vem no X do
MINIX, tematizado em `desktop-theme/etc/X11/xdm/`. Sair da sessão volta
para ela.

- `usr/etc/rc.local` liga o xdm no boot (o MINIX lê esse arquivo cedo, por
  isso ele espera 8 s);
- `Xserver-minix` escolhe a configuração do X pela placa: VMware SVGA
  (PCI `15AD:0405`) usa `/etc/X11/vmware.conf`; outra placa, VESA;
- `Xsetup_0` põe o papel de parede; `Xresources` define a caixa (latin1);
- `~/.xsession` de cada usuário roda o mesmo `.xinitrc` do `startx`;
- as imagens saem de `desktop-theme/gerar-login.py`.

Para voltar ao login pelo console, apague `/usr/etc/rc.local`.

### Configuração dentro da VM (feita uma vez)

A imagem gerada pelo build vem crua. O que foi configurado nela:

```sh
echo dhcp > /etc/ifconfig.em0                 # rede
# /etc/inetd.conf: descomentar a linha do telnet
# /etc/ttys: marcar pts/0..7 como "secure" (login do root via telnet)
passwd                                        # telnet exige senha; tools/vm-sh.py lê $MINIX_ROOT_PW
pkg_add http://www.minix3.org/pkgsrc/packages/3.4.0/i386/All/pkgin-0.9.4nb3.tgz   # ou a versão listada no repositório
pkgin update && pkgin install fluxbox feh dejavu-ttf liberation-ttf dillo
```

Regenerar a imagem com o build apaga essa configuração. Faça backup da imagem
configurada (`cp --sparse=always src/minix_x86.img ...`) com a VM pausada ou
desligada.

## Tema do desktop

`desktop-theme/` espelha a VM a partir de `/`: `root/` vai para `/root` e
`etc/` vai para `/etc`. Para aplicar, gere um tar e baixe dentro da VM:

```sh
tar --format=ustar --owner=0 --group=0 --mode=go-w -czf out/tema.tgz -C desktop-theme .
tools/serve.sh &                                   # serve out/ em 127.0.0.1:8765
# no MINIX:
ftp -o /tmp/tema.tgz http://10.0.2.2:8765/tema.tgz && cd / && tar -xzf /tmp/tema.tgz
```

O arquivo `root/.fluxbox/menu` precisa ficar em latin1. O papel de parede é
gerado por `desktop-theme/gerar-wallpaper.py`.

Os botões redondos da barra de título (minimizar, maximizar e fechar, no
estilo do Ubuntu) são XPM gerados por `desktop-theme/gerar-botoes.py`: o
Fluxbox do MINIX não tem imlib2, então só lê XPM e sem transparência parcial.
Por isso cada botão já vem desenhado sobre a cor da barra de título; se mudar
essa cor no `theme.cfg`, gere os botões de novo.

Numa VM com o tema antigo, `styles/MinixNord` era um arquivo e agora é uma
pasta: apague-o antes de extrair (`rm /root/.fluxbox/styles/MinixNord`).

## Menu Iniciar

O Fluxbox 1.3.2 não aceita botões na barra de tarefas. `apps/iniciar` é um
programa FOX que desenha o botão "Iniciar" encostado na barra; por padrão a
barra ocupa 94% da largura, alinhada à direita, e o botão fica no espaço livre
à esquerda. A cada segundo o botão confere onde a barra está e se muda junto
se ela trocar de lugar ou de altura (pelo menu de configuração da barra, por
exemplo); o menu abre para o lado onde há espaço. O `.xinitrc` do tema liga o
botão junto com a sessão.

O menu tem duas colunas:

- **esquerda:** os programas do `~/.fluxbox/menu` (as entradas `[exec]`), com
  ícone escolhido pelo comando. "Todos os programas" mostra também os
  submenus, com o nome de cada um. A busca filtra enquanto se digita; Enter
  abre o primeiro resultado ou, se não houver nenhum, roda o texto como
  comando;
- **direita:** atalhos fixos (pasta pessoal, `/`, terminal, processos, o menu
  clássico do Fluxbox e "Sobre o MINIX") e os botões Desligar, Reiniciar e
  Sair, que pedem confirmação.

Para acrescentar um programa, basta uma linha `[exec]` no menu do Fluxbox. Os
ícones são desenhados por `apps/iniciar/gerar-icones.py` e ficam em
`/usr/pkg/share/iniciar/icons`.

```sh
apps/iniciar/build.sh          # precisa do FOX: ports/build-fox.sh
# no MINIX:
ftp -o /tmp/iniciar.tgz http://10.0.2.2:8765/iniciar-minix-i386.tgz && cd / && tar -xzf /tmp/iniciar.tgz
```

### Ícones da área de trabalho

O mesmo programa desenha os ícones da área de trabalho, listados em
`~/.fluxbox/desktop.icons` (blocos `[Desktop Entry]` com `Icon=`, `Name=`,
`Exec=` e `Pos=` opcional, o formato do fbdesk). Um clique seleciona e dois
cliques abrem; o botão direito mostra Abrir, Executar como administrador,
Renomear e Remover da área de trabalho; arrastar muda o ícone de lugar, e a posição é gravada de volta
no arquivo. Cada ícone é uma janela no fundo da pilha que copia o pedaço do
papel de parede atrás dela (`_XROOTPMAP_ID`, publicado pelo feh) e mistura o
PNG por cima, porque o X do MINIX não tem transparência entre janelas. Os
ícones de 48 px saem de `gerar-icones.py --desktop`.

O fbdesk do pkgsrc não serve: esta versão do Fluxbox minimiza as janelas do
tipo "desktop" que ele cria.

"Menu clássico" e "Sair" usam o `fluxbox-remote`, que exige
`allowRemoteActions: true` no `init`.

## Ports

Veja [ports/README.md](ports/README.md). Resumo: FOX Toolkit 1.6.59 e Xfe
2.2.0, compilados no host com o compilador cruzado do MINIX:

```sh
cd ports && ./setup.sh && ./build-fox.sh && ./build-xfe.sh
```

## Próximos passos

- Aumentar as partições da imagem: a raiz (onde fica `/root`) tem só 128 MB,
  e `/usr`, onde vão os pacotes, 1,8 GB.
- Primeiras mudanças no sistema: syscall nova, escalonador, driver NVMe.
