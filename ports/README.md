# ports

Compilação cruzada de programas para o MINIX 3.4.0 (i386), usando o
compilador do próprio build do MINIX (`obj.i386/tooldir.*`, clang 3.6).

## Xfe 2.2.0 + FOX 1.6.59

O [Xfe](http://roland65.free.fr/xfe/) é um gerenciador de arquivos gráfico
(com editor `xfw`, visualizador de imagens `xfi`, `xfa` e `xfp`). O
repositório de pacotes do MINIX 3.4.0 não tem nenhum gerenciador gráfico.

```sh
./setup.sh       # sysroot, libpng do pkgsrc, baixa e aplica patches
./build-fox.sh   # FOX estático em stage/usr/local
./build-xfe.sh   # gera xfe-2.2.0-minix-i386.tgz
```

No MINIX, extraia o pacote a partir de `/`. Ele instala em `/usr/pkg/bin` e
`/usr/pkg/share/xfe`.

### O que precisou mudar

**Threads.** O MINIX não tem pthreads, só a `libmthread`, que expõe a API
`pthread_*` quando `_MTHREADIFY_PTHREADS` está definido. As bibliotecas X do
MINIX já usam essa API. Por isso:

- `compat/include/pthread.h` mapeia para `<minix/mthread.h>` e completa o
  que falta: constantes, `pthread_cancel`, um `pthread_cond_timedwait`
  aproximado e outros.
- `compat/lib/libpthread` é um link para a `libmthread`. **Não use o pacote
  `pth`:** misturar as duas faz o `XOpenDisplay` cair.

**FOX** (`patches/fox-1.6.59-minix.patch`):

- `FXMutex`: no MINIX, `pthread_mutexattr_init` é uma macro vazia e
  `mthread_mutex_init` recusa qualquer atributo (`ENOSYS`). O FOX passava um
  atributo não inicializado, ficava sem mutex e caía no primeiro `lock()`.
  Agora passa `NULL`. Mutex recursivo não é suportado, o que não afeta o uso
  com uma única thread.
- `FXSemaphore` usa a implementação mutex/cond do macOS, porque o MINIX não
  tem `sem_init`.
- Sem prioridade de threads (`sched_param`).

**Xfe** (`patches/xfe-2.2.0-minix.patch`):

- Sem GIO: a lista de aplicativos do diálogo "Abrir com" fica desativada.
- `pselect` não existe no MINIX. O terminal `st` embutido ganhou uma
  emulação com `sigprocmask` + `select`.
- Bug do Xfe fora do Linux: `xf_execpath()` devolvia a pasta do executável,
  e não o executável. Com isso os ícones eram procurados no lugar errado.
- Bug do Xfe numa conta nova: `~/.config/xfe` não era criado quando
  `~/.config` não existia, e o Xfe abortava ao abrir os favoritos.
- `xferc` também é procurado em `/usr/pkg/share`.

Os dois bugs do Xfe não são específicos do MINIX e valeria enviá-los ao
projeto original.

### Depuração

Quando um programa cai no MINIX, o kernel registra a pilha de chamadas em
`/var/log/messages` (`VM: pagefault ...` seguido dos endereços). Para
traduzir os endereços em funções:

```sh
i586-elf32-minix-addr2line -f -C -e src/xfe-2.2.0/src/xfe 0x80f79d2 ...
```

Quando o programa *aborta* por um erro do FOX, `dbg/run-dbg.sh` gera uma
cópia em que `fxerror()` imprime a pilha via `backtrace()` antes de abortar.
Ele roda essa cópia na VM e traduz os endereços sozinho. Requer a VM ligada
e `tools/serve.sh` rodando.
