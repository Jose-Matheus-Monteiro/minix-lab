// iniciar: botão e menu "Iniciar" para o desktop Fluxbox do MINIX 3.
//
// O Fluxbox 1.3.2 não aceita botões na barra de tarefas. Então este programa
// cria uma janela pequena, sem moldura, encostada na barra (que fica com 94%
// da largura, alinhada à direita). A cada segundo ele confere onde a barra
// está e se muda junto, se ela trocar de lugar ou de altura.
//
// Clicar no botão abre um menu em duas colunas:
//   - à esquerda, os programas do menu do Fluxbox (~/.fluxbox/menu), com
//     ícones, "Todos os programas" e uma busca: digitar filtra a lista, e
//     Enter abre o primeiro resultado (ou roda o texto como comando);
//   - à direita, atalhos fixos e os botões Desligar, Reiniciar e Sair.
//
// Também desenha os ícones da área de trabalho (~/.fluxbox/desktop.icons).

#include <fx.h>
#include <FXPNGIcon.h>
#include <FXPNGImage.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <signal.h>
#include <stdlib.h>
#include <unistd.h>
#include <vector>

// Paleta MinixNord (mesma do tema do Fluxbox)
static const FXColor N0 = FXRGB(0x2e,0x34,0x40);
static const FXColor N1 = FXRGB(0x3b,0x42,0x52);
static const FXColor N2 = FXRGB(0x43,0x4c,0x5e);
static const FXColor N3 = FXRGB(0x4c,0x56,0x6a);
static const FXColor S0 = FXRGB(0xd8,0xde,0xe9);
static const FXColor S1 = FXRGB(0xe5,0xe9,0xf0);
static const FXColor S2 = FXRGB(0xec,0xef,0xf4);
static const FXColor F1 = FXRGB(0x88,0xc0,0xd0);
static const FXColor F3 = FXRGB(0x5e,0x81,0xac);
static const FXColor VERMELHO = FXRGB(0xbf,0x61,0x6a);

static const FXint ALTURA_PADRAO  = 40;   // session.screen0.toolbar.height
static const FXint LARGURA_BOTAO  = 116;  // largura com o texto "Iniciar"
static const FXint LARGURA_MINIMA = 100;  // abaixo disso, só o ícone
static const FXint LARGURA_ESQ    = 300;  // coluna dos programas
static const FXint LARGURA_DIR    = 200;  // coluna dos atalhos
static const FXint ALTURA_LISTA   = 480;

static const char* DIR_ICONES = "/usr/pkg/share/iniciar/icons/";


// Garante no PATH as pastas dos programas do MINIX: o iniciar pode ter
// sido ligado por um shell sem elas (fora do .xinitrc), e aí o xfe, o
// dillo e outros pacotes não seriam achados.
static void ajustarPath(){
  FXString path=FXSystem::getEnvironment("PATH");
  const char* pastas[]={"/usr/pkg/bin","/usr/pkg/sbin","/usr/X11R7/bin","/bin","/usr/bin","/sbin","/usr/sbin"};
  for(FXuint i=0;i<ARRAYNUMBER(pastas);i++){
    FXString p=pastas[i];
    if((":"+path+":").find(":"+p+":")<0) path+=(path.empty()?"":":")+p;
    }
  FXSystem::setEnvironment("PATH",path);
  }


// Roda um comando em segundo plano, sem esperar por ele.
static void executar(const FXString& cmd){
  if(fork()==0){
    setsid();
    execl("/bin/sh","sh","-c",cmd.text(),(char*)NULL);
    _exit(127);
    }
  }


// Roda um comando como root. Se já somos root, roda direto; senão abre um
// terminal pequeno em que o su pede a senha (veja iniciar-admin). O comando
// vai por variável de ambiente, para não precisar escapar aspas.
static void executarComoAdmin(const FXString& nome,const FXString& cmd){
  if(getuid()==0){ executar(cmd); return; }
  if(fork()==0){
    setsid();
    setenv("INICIAR_CMD",cmd.text(),1);
    setenv("INICIAR_NOME",nome.text(),1);
    // o root precisa do cookie do X deste usuário para abrir janelas
    if(!getenv("XAUTHORITY")){
      FXString xa=FXSystem::getHomeDirectory()+"/.Xauthority";
      setenv("XAUTHORITY",xa.text(),1);
      }
    execlp("xterm","xterm","-T","Executar como administrador","-geometry","64x6",
           "-e","/usr/pkg/libexec/iniciar-admin",(char*)NULL);
    _exit(127);
    }
  }


// O FOX trabalha em UTF-8. O menu do Fluxbox fica em latin1; outros
// arquivos podem estar em UTF-8. Texto que já é UTF-8 válido passa direto.
static FXbool utf8Valido(const FXString& s){
  for(FXint i=0;i<s.length();){
    FXuchar c=(FXuchar)s[i];
    FXint n=(c<0x80)?0:((c&0xE0)==0xC0)?1:((c&0xF0)==0xE0)?2:((c&0xF8)==0xF0)?3:-1;
    if(n<0 || i+n>=s.length()+(n==0?1:0)) return false;
    for(FXint k=1;k<=n;k++) if((((FXuchar)s[i+k])&0xC0)!=0x80) return false;
    i+=n+1;
    }
  return true;
  }

static FXString paraUtf8(const FXString& s){
  if(utf8Valido(s)) return s;
  FXString r;
  for(FXint i=0;i<s.length();i++){
    FXuchar c=(FXuchar)s[i];
    if(c<0x80){ r.append((FXchar)c); }
    else{ r.append((FXchar)(0xC0|(c>>6))); r.append((FXchar)(0x80|(c&0x3F))); }
    }
  return r;
  }


// Lê um arquivo de texto inteiro, já em UTF-8 ("" se não existe).
static FXString lerArquivo(const FXString& caminho){
  FXFile f(caminho,FXIO::Reading);
  if(!f.isOpen()) return FXString::null;
  FXString texto;
  texto.length((FXint)f.size());
  f.readBlock((void*)texto.text(),texto.length());
  f.close();
  return paraUtf8(texto);
  }


// Acha a barra do Fluxbox: uma janela do próprio Fluxbox (mesmo cliente X
// da janela _NET_SUPPORTING_WM_CHECK), visível, fina e encostada numa borda
// da tela. A barra não tem nome nem classe, por isso a busca é por forma.
static FXbool acharBarra(Display* d,FXint sw,FXint sh,FXint& x,FXint& y,FXint& w,FXint& h){
  Window raiz=DefaultRootWindow(d);
  Atom chk=XInternAtom(d,"_NET_SUPPORTING_WM_CHECK",True);
  if(chk==None) return false;
  Atom tipo; int formato; unsigned long n,resto; unsigned char* dado=NULL;
  if(XGetWindowProperty(d,raiz,chk,0,1,False,XA_WINDOW,&tipo,&formato,&n,&resto,&dado)!=Success || !dado) return false;
  Window wm=*(Window*)dado;
  XFree(dado);
  if(n!=1) return false;
  const unsigned long MASCARA_CLIENTE=0x1FFFFF;   // resource_mask usual do Xlib
  Window r,pai,*filhos=NULL; unsigned int nf=0;
  if(!XQueryTree(d,raiz,&r,&pai,&filhos,&nf)) return false;
  FXbool achou=false;
  for(unsigned int i=0;i<nf && !achou;i++){
    if((filhos[i]&~MASCARA_CLIENTE)!=(wm&~MASCARA_CLIENTE)) continue;
    XWindowAttributes a;
    if(!XGetWindowAttributes(d,filhos[i],&a) || a.map_state!=IsViewable) continue;
    FXbool horizontal=a.width>=sw/3 && a.height<=100 && (a.y<=2 || a.y+a.height>=sh-2);
    FXbool vertical=a.height>=sh/3 && a.width<=100 && (a.x<=2 || a.x+a.width>=sw-2);
    if(horizontal || vertical){ x=a.x; y=a.y; w=a.width; h=a.height; achou=true; }
    }
  if(filhos) XFree(filhos);
  return achou;
  }


// Carrega um ícone PNG; NULL se o arquivo não existe.
static FXIcon* carregarIcone(FXApp* app,const FXString& nome){
  FXString caminho=FXString(DIR_ICONES)+nome+".png";
  FXFileStream s;
  if(!s.open(caminho,FXStreamLoad)) return NULL;
  FXPNGIcon* ic=new FXPNGIcon(app);
  ic->loadPixels(s);
  s.close();
  return ic;
  }


// Escolhe o ícone pelo programa que o comando roda. Em "xterm -e top",
// vale o programa depois do -e.
static FXString iconeDoComando(const FXString& cmd){
  FXString prog=cmd.section(' ',0);
  FXint e=cmd.find(" -e ");
  if(e>=0) prog=cmd.mid(e+4,cmd.length()).trim().section(' ',0);
  prog=FXPath::name(prog);
  static const char* tabela[][2]={
    {"xterm","terminal"}, {"xfe","pasta"}, {"xfw","editor"}, {"xfi","imagem"},
    {"dillo","navegador"}, {"xcalc","calculadora"}, {"xclock","relogio"},
    {"top","processos"}, {"df","disco"}, {"uname","info"},
    };
  for(FXuint i=0;i<ARRAYNUMBER(tabela);i++){
    if(prog==tabela[i][0]) return tabela[i][1];
    }
  return "programa";
  }


/*******************************************************************************/

// Botão plano que muda de cor quando o mouse passa por cima.
class Item : public FXButton {
  FXDECLARE(Item)
protected:
  FXColor corNormal,corDestaque;
  Item(){}
public:
  Item(FXComposite* p,const FXString& texto,FXIcon* ic,FXObject* tgt,FXSelector sel,
       FXColor fundo,FXColor destaque,FXColor letra,FXuint opts,FXint pad=6);
  void setCores(FXColor fundo,FXColor destaque){ corNormal=fundo; corDestaque=destaque; setBackColor(fundo); }
  long onEnter(FXObject*,FXSelector,void*);
  long onLeave(FXObject*,FXSelector,void*);
  };

FXDEFMAP(Item) ItemMap[]={
  FXMAPFUNC(SEL_ENTER,0,Item::onEnter),
  FXMAPFUNC(SEL_LEAVE,0,Item::onLeave),
  };

FXIMPLEMENT(Item,FXButton,ItemMap,ARRAYNUMBER(ItemMap))

Item::Item(FXComposite* p,const FXString& texto,FXIcon* ic,FXObject* tgt,FXSelector sel,
           FXColor fundo,FXColor destaque,FXColor letra,FXuint opts,FXint pad):
  FXButton(p,texto,ic,tgt,sel,FRAME_NONE|opts,0,0,0,0,pad+4,pad,pad,pad){
  corNormal=fundo;
  corDestaque=destaque;
  setBackColor(fundo);
  setTextColor(letra);
  }

long Item::onEnter(FXObject* s,FXSelector sel,void* p){
  FXButton::onEnter(s,sel,p);
  if(isEnabled()) setBackColor(corDestaque);
  return 1;
  }

long Item::onLeave(FXObject* s,FXSelector sel,void* p){
  FXButton::onLeave(s,sel,p);
  setBackColor(corNormal);
  return 1;
  }


/*******************************************************************************/

// Campo de texto que mostra uma dica em cinza enquanto está vazio.
class CampoBusca : public FXTextField {
  FXDECLARE(CampoBusca)
protected:
  FXString dica;
  CampoBusca(){}
public:
  CampoBusca(FXComposite* p,const FXString& d,FXObject* tgt,FXSelector sel):
    FXTextField(p,20,tgt,sel,FRAME_LINE|LAYOUT_FILL_X|LAYOUT_FIX_HEIGHT,0,0,0,30,8,8,4,4),dica(d){}
  long onPaint(FXObject*,FXSelector,void*);
  };

FXDEFMAP(CampoBusca) CampoBuscaMap[]={
  FXMAPFUNC(SEL_PAINT,0,CampoBusca::onPaint),
  };

FXIMPLEMENT(CampoBusca,FXTextField,CampoBuscaMap,ARRAYNUMBER(CampoBuscaMap))

long CampoBusca::onPaint(FXObject* s,FXSelector sel,void* p){
  FXTextField::onPaint(s,sel,p);
  if(getText().empty()){
    FXDCWindow dc(this);
    FXFont* f=getFont();
    dc.setFont(f);
    dc.setForeground(N3);
    FXint y=(getHeight()-f->getFontHeight())/2+f->getFontAscent();
    dc.drawText(getBorderWidth()+getPadLeft()+2,y,dica);
    }
  return 1;
  }


/*******************************************************************************/

struct Programa {
  FXString rotulo;
  FXString cmd;
  FXString secao;     // "" = primeiro nível do menu do Fluxbox
  Item*    botao;
  };

struct Secao {
  FXString nome;
  FXLabel* titulo;
  };


class MenuIniciar : public FXPopup {
  FXDECLARE(MenuIniciar)
protected:
  std::vector<Programa> programas;
  std::vector<Secao>    secoes;
  FXVerticalFrame* lista;
  CampoBusca*      busca;
  Item*            botaoTodos;
  FXLabel*         nada;
  FXFont*          fonte;
  FXFont*          fonteNegrito;
  FXbool           todos;
  FXint            ax,ay,aw,ah;   // retângulo do botão, onde o menu se apoia
  FXbool           lateral;       // barra vertical: o menu abre ao lado
  MenuIniciar(){}
  void lerMenuFluxbox();
  void filtrar();
  void ajustar();
  void lancar(const FXString& cmd);
  Item* atalho(FXComposite* p,const FXString& texto,const char* icone,FXSelector id);
public:
  enum {
    ID_PROGRAMA=FXPopup::ID_LAST,
    ID_BUSCA,
    ID_TODOS,
    ID_PASTA,
    ID_COMPUTADOR,
    ID_TERMINAL,
    ID_PROCESSOS,
    ID_CLASSICO,
    ID_SOBRE,
    ID_DESLIGAR,
    ID_REINICIAR,
    ID_SAIR,
    ID_LAST
    };
  MenuIniciar(FXWindow* dono);
  void abrir(FXint bx,FXint by,FXint bw,FXint bh,FXbool barraVertical);
  virtual void popdown();
  long onPrograma(FXObject*,FXSelector,void*);
  long onBuscaMudou(FXObject*,FXSelector,void*);
  long onBuscaEnter(FXObject*,FXSelector,void*);
  long onTodos(FXObject*,FXSelector,void*);
  long onAtalho(FXObject*,FXSelector,void*);
  long onEnergia(FXObject*,FXSelector,void*);
  };

FXDEFMAP(MenuIniciar) MenuIniciarMap[]={
  FXMAPFUNC(SEL_COMMAND,MenuIniciar::ID_PROGRAMA,MenuIniciar::onPrograma),
  FXMAPFUNC(SEL_CHANGED,MenuIniciar::ID_BUSCA,MenuIniciar::onBuscaMudou),
  FXMAPFUNC(SEL_COMMAND,MenuIniciar::ID_BUSCA,MenuIniciar::onBuscaEnter),
  FXMAPFUNC(SEL_COMMAND,MenuIniciar::ID_TODOS,MenuIniciar::onTodos),
  FXMAPFUNCS(SEL_COMMAND,MenuIniciar::ID_PASTA,MenuIniciar::ID_SOBRE,MenuIniciar::onAtalho),
  FXMAPFUNCS(SEL_COMMAND,MenuIniciar::ID_DESLIGAR,MenuIniciar::ID_SAIR,MenuIniciar::onEnergia),
  };

FXIMPLEMENT(MenuIniciar,FXPopup,MenuIniciarMap,ARRAYNUMBER(MenuIniciarMap))


MenuIniciar::MenuIniciar(FXWindow* dono):FXPopup(dono,POPUP_VERTICAL|FRAME_LINE){
  FXApp* a=getApp();
  todos=false;
  ax=ay=aw=ah=0;
  lateral=false;
  fonte=new FXFont(a,"DejaVu Sans",10);
  fonteNegrito=new FXFont(a,"DejaVu Sans",10,FXFont::Bold);
  setBorderColor(N3);

  FXHorizontalFrame* cols=new FXHorizontalFrame(this,LAYOUT_FILL_X|LAYOUT_FILL_Y,0,0,0,0,0,0,0,0,0,0);

  // ---- coluna da esquerda: programas e busca
  FXVerticalFrame* esq=new FXVerticalFrame(cols,LAYOUT_FIX_WIDTH|LAYOUT_FILL_Y,0,0,LARGURA_ESQ,0,8,8,8,8,0,2);
  esq->setBackColor(S1);
  FXScrollWindow* rolagem=new FXScrollWindow(esq,HSCROLLING_OFF|LAYOUT_FILL_X|LAYOUT_FIX_HEIGHT,0,0,0,ALTURA_LISTA);
  rolagem->setBackColor(S1);
  FXScrollBar* barra=rolagem->verticalScrollBar();
  barra->setBarSize(10);
  barra->setBackColor(S0);
  barra->setHiliteColor(S0);
  barra->setShadowColor(S0);
  barra->setBorderColor(S0);
  barra->setArrowColor(N3);
  lista=new FXVerticalFrame(rolagem,LAYOUT_FILL_X,0,0,0,0,0,0,0,0,0,1);
  lista->setBackColor(S1);
  lerMenuFluxbox();
  nada=new FXLabel(lista,"Nenhum programa encontrado.\nEnter roda o texto como comando.",NULL,LAYOUT_FILL_X|JUSTIFY_LEFT,0,0,0,0,10,6,10,6);
  nada->setBackColor(S1);
  nada->setTextColor(N3);
  nada->setFont(fonte);
  nada->hide();

  FXHorizontalSeparator* sep=new FXHorizontalSeparator(esq,SEPARATOR_LINE|LAYOUT_FILL_X,0,0,0,0,0,0,4,4);
  sep->setBorderColor(S0);
  sep->setBackColor(S1);
  botaoTodos=new Item(esq,"Todos os programas  \xE2\x96\xB8",NULL,this,ID_TODOS,S1,S0,N0,LAYOUT_FILL_X|JUSTIFY_LEFT|ICON_BEFORE_TEXT);
  botaoTodos->setFont(fonteNegrito);
  FXFrame* espaco=new FXFrame(esq,LAYOUT_FIX_HEIGHT,0,0,0,6);
  espaco->setBackColor(S1);
  busca=new CampoBusca(esq,"Pesquisar programas",this,ID_BUSCA);
  busca->setFont(fonte);
  busca->setBackColor(FXRGB(0xff,0xff,0xff));
  busca->setTextColor(N0);
  busca->setBorderColor(S0);
  busca->setCursorColor(N0);
  busca->setSelBackColor(F3);
  busca->setSelTextColor(S2);

  // ---- coluna da direita: usuário, atalhos e energia
  FXVerticalFrame* dir=new FXVerticalFrame(cols,LAYOUT_FIX_WIDTH|LAYOUT_FILL_Y,0,0,LARGURA_DIR,0,8,8,12,8,0,2);
  dir->setBackColor(N1);
  const char* u=getenv("USER");
  FXLabel* usuario=new FXLabel(dir,u?u:"root",carregarIcone(a,"usuario"),ICON_ABOVE_TEXT|LAYOUT_CENTER_X,0,0,0,0,4,4,0,10);
  usuario->setBackColor(N1);
  usuario->setTextColor(S2);
  usuario->setFont(fonteNegrito);
  atalho(dir,"Pasta pessoal","pasta",ID_PASTA);
  atalho(dir,"Computador","disco",ID_COMPUTADOR);
  atalho(dir,"Terminal","terminal",ID_TERMINAL);
  atalho(dir,"Processos","processos",ID_PROCESSOS);
  FXHorizontalSeparator* sep2=new FXHorizontalSeparator(dir,SEPARATOR_LINE|LAYOUT_FILL_X,0,0,0,0,0,0,6,6);
  sep2->setBorderColor(N3);
  sep2->setBackColor(N1);
  atalho(dir,"Menu cl\xC3\xA1ssico","programa",ID_CLASSICO);
  atalho(dir,"Sobre o MINIX","info",ID_SOBRE);

  // Energia: botões com texto, para não confundir Reiniciar com Sair.
  // Embaixo, Desligar ocupa a largura toda; acima dele, Reiniciar e Sair.
  FXVerticalFrame* energia=new FXVerticalFrame(dir,LAYOUT_FILL_X|LAYOUT_BOTTOM,0,0,0,0,0,0,0,0,0,4);
  energia->setBackColor(N1);
  FXHorizontalFrame* linha=new FXHorizontalFrame(energia,LAYOUT_FILL_X|PACK_UNIFORM_WIDTH,0,0,0,0,0,0,0,0,4,0);
  linha->setBackColor(N1);
  Item* b=new Item(linha,"Reiniciar",carregarIcone(a,"reiniciar"),this,ID_REINICIAR,N3,F3,S2,LAYOUT_FILL_X|ICON_BEFORE_TEXT|JUSTIFY_CENTER_X,5);
  b->setFont(fonte);
  b->setTipText("Reiniciar o MINIX");
  b=new Item(linha,"Sair",carregarIcone(a,"sair"),this,ID_SAIR,N3,F3,S2,LAYOUT_FILL_X|ICON_BEFORE_TEXT|JUSTIFY_CENTER_X,5);
  b->setFont(fonte);
  b->setTipText("Sair do modo gr\xC3\xA1""fico (volta ao console)");
  b=new Item(energia,"Desligar",carregarIcone(a,"desligar"),this,ID_DESLIGAR,F3,VERMELHO,S2,LAYOUT_FILL_X|ICON_BEFORE_TEXT|JUSTIFY_CENTER_X,5);
  b->setFont(fonteNegrito);
  b->setTipText("Desligar o MINIX");
  }


Item* MenuIniciar::atalho(FXComposite* p,const FXString& texto,const char* icone,FXSelector id){
  Item* b=new Item(p,texto,carregarIcone(getApp(),icone),this,id,N1,N3,S2,LAYOUT_FILL_X|JUSTIFY_LEFT|ICON_BEFORE_TEXT,5);
  b->setFont(fonte);
  return b;
  }


// Lê as entradas [exec] do menu do Fluxbox, guardando o submenu de cada uma.
void MenuIniciar::lerMenuFluxbox(){
  FXString texto=lerArquivo(FXSystem::getHomeDirectory()+"/.fluxbox/menu");
  if(texto.empty()) return;

  std::vector<FXString> pilha;      // submenus abertos
  FXint n=texto.contains('\n')+1;
  for(FXint i=0;i<n;i++){
    FXString l=texto.section('\n',i).trim();
    FXString nome;
    FXint a=l.find('('),b=l.find(')',a+1);
    if(a>=0 && b>a) nome=l.mid(a+1,b-a-1);
    if(l.left(9)=="[submenu]"){ pilha.push_back(nome); continue; }
    if(l.left(5)=="[end]"){ if(!pilha.empty()) pilha.pop_back(); continue; }
    if(l.left(6)!="[exec]") continue;
    FXint c=l.find('{'),d=l.rfind('}');
    if(c<0 || d<=c) continue;
    Programa p;
    p.rotulo=nome;
    p.cmd=l.mid(c+1,d-c-1).trim();
    p.secao=pilha.empty()?FXString::null:pilha.back();
    // Título da seção antes do primeiro programa dela (só em "Todos")
    if(!p.secao.empty()){
      FXbool existe=false;
      for(size_t k=0;k<secoes.size();k++) if(secoes[k].nome==p.secao) existe=true;
      if(!existe){
        Secao s;
        s.nome=p.secao;
        s.titulo=new FXLabel(lista,p.secao,NULL,LAYOUT_FILL_X|JUSTIFY_LEFT,0,0,0,0,10,6,10,2);
        s.titulo->setBackColor(S1);
        s.titulo->setTextColor(F3);
        s.titulo->setFont(fonteNegrito);
        s.titulo->hide();
        secoes.push_back(s);
        }
      }
    p.botao=new Item(lista,p.rotulo,carregarIcone(getApp(),iconeDoComando(p.cmd)),this,ID_PROGRAMA,
                     S1,S0,N0,LAYOUT_FILL_X|JUSTIFY_LEFT|ICON_BEFORE_TEXT,5);
    p.botao->setFont(fonte);
    p.botao->setUserData((void*)(FXival)programas.size());
    programas.push_back(p);
    }
  }


// Mostra os programas conforme o modo: só o primeiro nível, todos com os
// títulos das seções, ou os que batem com a busca.
void MenuIniciar::filtrar(){
  FXString termo=busca->getText().trim();
  termo.lower();
  FXint visiveis=0;
  for(size_t i=0;i<programas.size();i++){
    FXbool mostrar;
    if(!termo.empty()){
      FXString r=programas[i].rotulo;
      r.lower();
      mostrar=(r.find(termo)>=0);
      }
    else{
      mostrar=todos || programas[i].secao.empty();
      }
    if(mostrar){ programas[i].botao->show(); visiveis++; }
    else programas[i].botao->hide();
    }
  for(size_t k=0;k<secoes.size();k++){
    if(todos && termo.empty()) secoes[k].titulo->show();
    else secoes[k].titulo->hide();
    }
  if(visiveis==0) nada->show(); else nada->hide();
  botaoTodos->setText(todos?"\xE2\x97\x82  Voltar":"Todos os programas  \xE2\x96\xB8");
  lista->recalc();
  }


// Apoia o menu no botão, para o lado onde há espaço: acima se o botão está
// na metade de baixo da tela, abaixo se está em cima; ao lado se a barra é
// vertical.
void MenuIniciar::ajustar(){
  FXint w=getDefaultWidth();
  FXint h=getDefaultHeight();
  FXint sw=getRoot()->getWidth();
  FXint sh=getRoot()->getHeight();
  FXint x,y;
  if(lateral && ax<=2){ x=ax+aw; y=ay; }
  else if(lateral){ x=ax-w; y=ay; }
  else{
    x=ax;
    y=(ay+ah/2>sh/2)?ay-h:ay+ah;
    }
  if(x+w>sw) x=sw-w;
  if(y+h>sh) y=sh-h;
  if(x<0) x=0;
  if(y<0) y=0;
  position(x,y,w,h);
  }


void MenuIniciar::abrir(FXint bx,FXint by,FXint bw,FXint bh,FXbool barraVertical){
  ax=bx; ay=by; aw=bw; ah=bh; lateral=barraVertical;
  todos=false;
  busca->setText(FXString::null);
  filtrar();
  create();
  ajustar();
  popup(NULL,getX(),getY(),getWidth(),getHeight());
  // Popups não recebem foco do gerenciador de janelas: prende o teclado
  // para a busca funcionar.
  grabKeyboard();
  busca->setFocus();
  }


void MenuIniciar::popdown(){
  if(grabbedKeyboard()) ungrabKeyboard();
  FXPopup::popdown();
  }


void MenuIniciar::lancar(const FXString& cmd){
  popdown();
  executar(cmd);
  }


long MenuIniciar::onPrograma(FXObject* s,FXSelector,void*){
  FXival i=(FXival)((FXWindow*)s)->getUserData();
  lancar(programas[i].cmd);
  return 1;
  }


long MenuIniciar::onBuscaMudou(FXObject*,FXSelector,void*){
  filtrar();
  ajustar();
  return 1;
  }


// Enter na busca: abre o primeiro programa visível; sem nenhum, roda o
// texto digitado como comando.
long MenuIniciar::onBuscaEnter(FXObject*,FXSelector,void*){
  FXString termo=busca->getText().trim();
  if(termo.empty()) return 1;
  for(size_t i=0;i<programas.size();i++){
    if(programas[i].botao->shown()){ lancar(programas[i].cmd); return 1; }
    }
  lancar(termo);
  return 1;
  }


long MenuIniciar::onTodos(FXObject*,FXSelector,void*){
  todos=!todos;
  busca->setText(FXString::null);
  filtrar();
  ajustar();
  busca->setFocus();
  return 1;
  }


long MenuIniciar::onAtalho(FXObject*,FXSelector sel,void*){
  switch(FXSELID(sel)){
    case ID_PASTA:      lancar("xfe \"$HOME\""); break;
    case ID_COMPUTADOR: lancar("xfe /"); break;
    case ID_TERMINAL:   lancar("xterm"); break;
    case ID_PROCESSOS:  lancar("xterm -T Processos -e top"); break;
    case ID_CLASSICO:   lancar("fluxbox-remote RootMenu"); break;
    case ID_SOBRE:      lancar("xterm -T 'Sobre o MINIX' -hold -e sh -c 'uname -a; echo; uptime; echo; df -h'"); break;
    }
  return 1;
  }


long MenuIniciar::onEnergia(FXObject*,FXSelector sel,void*){
  FXuint id=FXSELID(sel);
  popdown();
  const char* titulo; const char* pergunta; const char* cmd;
  if(id==ID_DESLIGAR){ titulo="Desligar"; pergunta="Desligar o MINIX agora?"; cmd="shutdown -h now"; }
  else if(id==ID_REINICIAR){ titulo="Reiniciar"; pergunta="Reiniciar o MINIX agora?"; cmd="shutdown -r now"; }
  else{ titulo="Sair"; pergunta="Sair do modo gr\xC3\xA1""fico?\nOs programas abertos ser\xC3\xA3o fechados."; cmd="fluxbox-remote Exit"; }
  if(FXMessageBox::question(getApp(),MBOX_YES_NO,titulo,"%s",pergunta)==MBOX_CLICKED_YES){
    // desligar e reiniciar exigem root; sair da sessão, não
    if(id==ID_SAIR) executar(cmd);
    else executarComoAdmin(titulo,cmd);
    }
  return 1;
  }


/*******************************************************************************/

// Ícone da área de trabalho. É uma janela pequena, fora do controle do
// gerenciador de janelas e sempre no fundo da pilha, logo acima do papel
// de parede. Como o X não tem transparência aqui, a janela copia o pedaço
// do papel de parede que fica atrás dela (o pixmap que o feh publica em
// _XROOTPMAP_ID) e mistura o ícone PNG por cima, com transparência suave.
// Um clique seleciona; dois cliques abrem.

static const FXint ICONE_LARGURA = 112;
static const FXint ICONE_ALTURA  = 96;
static const FXint ICONE_TAM     = 48;
static const char* DIR_ICONES_DESKTOP = "/usr/pkg/share/iniciar/icons-desktop/";

// Copia uma região do papel de parede para out (FXColor, w*h).
// Sem papel de parede publicado, usa a cor de fundo do tema.
static void fundoDaTela(Display* d,FXint x,FXint y,FXint w,FXint h,FXColor* out){
  for(FXint i=0;i<w*h;i++) out[i]=N0;
  Atom a=XInternAtom(d,"_XROOTPMAP_ID",True);
  if(a==None) return;
  Atom tipo; int formato; unsigned long n,resto; unsigned char* dado=NULL;
  if(XGetWindowProperty(d,DefaultRootWindow(d),a,0,1,False,XA_PIXMAP,&tipo,&formato,&n,&resto,&dado)!=Success || !dado) return;
  Pixmap pm=*(Pixmap*)dado;
  XFree(dado);
  if(n!=1 || pm==None) return;
  XImage* im=XGetImage(d,pm,x,y,w,h,AllPlanes,ZPixmap);
  if(!im) return;
  // XGetImage de um pixmap não traz as máscaras de cor: vêm do visual.
  Visual* vis=DefaultVisual(d,DefaultScreen(d));
  unsigned long m[3]={vis->red_mask,vis->green_mask,vis->blue_mask};
  int desloc[3],bits[3];
  for(int k=0;k<3;k++){
    desloc[k]=0; bits[k]=0;
    while(m[k] && !((m[k]>>desloc[k])&1)) desloc[k]++;
    while((m[k]>>(desloc[k]+bits[k]))&1) bits[k]++;
    }
  for(FXint j=0;j<h;j++){
    for(FXint i=0;i<w;i++){
      unsigned long p=XGetPixel(im,i,j);
      int c[3];
      for(int k=0;k<3;k++){
        unsigned long v=(p&m[k])>>desloc[k];
        c[k]=bits[k]?(int)(v*255/((1UL<<bits[k])-1)):0;
        }
      out[j*w+i]=FXRGB(c[0],c[1],c[2]);
      }
    }
  XDestroyImage(im);
  }

static FXColor misturar(FXColor fundo,FXColor cor,FXuint alfa){
  FXuint r=(FXREDVAL(cor)*alfa+FXREDVAL(fundo)*(255-alfa))/255;
  FXuint g=(FXGREENVAL(cor)*alfa+FXGREENVAL(fundo)*(255-alfa))/255;
  FXuint b=(FXBLUEVAL(cor)*alfa+FXBLUEVAL(fundo)*(255-alfa))/255;
  return FXRGB(r,g,b);
  }


class IconeDesktop : public FXMainWindow {
  FXDECLARE(IconeDesktop)
protected:
  FXString   nome;
  FXString   cmd;
  FXString   arquivoIcone;
  FXString   valorIcone;    // como está no desktop.icons (para salvar)
  FXImage*   imagem;        // papel de parede + ícone, pronto para pintar
  FXFont*    fonte;
  FXbool     selecionado;
  FXbool     apertado;      // botão esquerdo apertado sobre o ícone
  FXbool     arrastando;
  FXint      pegaX,pegaY;   // onde o ícone foi pego, relativo ao canto dele
  FXint      inicioX,inicioY;
  IconeDesktop(){}
  void montarImagem();
  void menuDeContexto(FXint x,FXint y);
public:
  enum {
    ID_ABRIR=FXMainWindow::ID_LAST,
    ID_ADMIN,
    ID_RENOMEAR,
    ID_REMOVER,
    ID_LAST
    };
  IconeDesktop(FXApp* a,const FXString& n,const FXString& c,const FXString& ic,const FXString& vi,FXint x,FXint y,FXFont* f);
  const FXString& getNome() const { return nome; }
  const FXString& getCmd() const { return cmd; }
  const FXString& getValorIcone() const { return valorIcone; }
  virtual void create();
  virtual void show();
  void selecionar(FXbool s);
  long onPaint(FXObject*,FXSelector,void*);
  long onClique(FXObject*,FXSelector,void*);
  long onMover(FXObject*,FXSelector,void*);
  long onSoltar(FXObject*,FXSelector,void*);
  long onBotaoDireito(FXObject*,FXSelector,void*);
  long onAbrir(FXObject*,FXSelector,void*);
  long onAdmin(FXObject*,FXSelector,void*);
  long onRenomear(FXObject*,FXSelector,void*);
  long onRemover(FXObject*,FXSelector,void*);
  };

FXDEFMAP(IconeDesktop) IconeDesktopMap[]={
  FXMAPFUNC(SEL_PAINT,0,IconeDesktop::onPaint),
  FXMAPFUNC(SEL_LEFTBUTTONPRESS,0,IconeDesktop::onClique),
  FXMAPFUNC(SEL_MOTION,0,IconeDesktop::onMover),
  FXMAPFUNC(SEL_LEFTBUTTONRELEASE,0,IconeDesktop::onSoltar),
  FXMAPFUNC(SEL_RIGHTBUTTONRELEASE,0,IconeDesktop::onBotaoDireito),
  FXMAPFUNC(SEL_COMMAND,IconeDesktop::ID_ABRIR,IconeDesktop::onAbrir),
  FXMAPFUNC(SEL_COMMAND,IconeDesktop::ID_ADMIN,IconeDesktop::onAdmin),
  FXMAPFUNC(SEL_COMMAND,IconeDesktop::ID_RENOMEAR,IconeDesktop::onRenomear),
  FXMAPFUNC(SEL_COMMAND,IconeDesktop::ID_REMOVER,IconeDesktop::onRemover),
  };

FXIMPLEMENT(IconeDesktop,FXMainWindow,IconeDesktopMap,ARRAYNUMBER(IconeDesktopMap))

static std::vector<IconeDesktop*> iconesDesktop;


IconeDesktop::IconeDesktop(FXApp* a,const FXString& n,const FXString& c,const FXString& ic,const FXString& vi,FXint x,FXint y,FXFont* f):
  FXMainWindow(a,n,NULL,NULL,DECOR_NONE,x,y,ICONE_LARGURA,ICONE_ALTURA,0,0,0,0,0,0),
  nome(n),cmd(c),arquivoIcone(ic),valorIcone(vi),imagem(NULL),fonte(f),selecionado(false),
  apertado(false),arrastando(false),pegaX(0),pegaY(0),inicioX(0),inicioY(0){
  // Uma janela principal do FOX sem filhos só pede ao X os eventos de
  // clique e de movimento depois de habilitada.
  enable();
  }


// Fundo (papel de parede, ou realce se selecionado) + ícone com alfa.
void IconeDesktop::montarImagem(){
  FXint w=ICONE_LARGURA,h=ICONE_ALTURA;
  FXColor* px;
  FXMALLOC(&px,FXColor,w*h);
  fundoDaTela((Display*)getApp()->getDisplay(),getX(),getY(),w,h,px);
  if(selecionado){
    for(FXint i=0;i<w*h;i++) px[i]=misturar(px[i],F3,110);
    }
  FXPNGImage png(getApp(),NULL,IMAGE_KEEP);
  FXFileStream s;
  if(s.open(arquivoIcone,FXStreamLoad)){
    png.loadPixels(s);
    s.close();
    FXint iw=png.getWidth(),ih=png.getHeight();
    FXint ox=(w-iw)/2,oy=8;
    const FXColor* ip=png.getData();
    for(FXint j=0;j<ih && oy+j<h;j++){
      for(FXint i=0;i<iw && ox+i<w;i++){
        FXColor c=ip[j*iw+i];
        FXuint a=FXALPHAVAL(c);
        if(a) px[(oy+j)*w+ox+i]=misturar(px[(oy+j)*w+ox+i],c,a);
        }
      }
    }
  if(imagem){
    imagem->setData(px,IMAGE_OWNED,w,h);
    imagem->render();
    }
  else{
    imagem=new FXImage(getApp(),px,IMAGE_OWNED|IMAGE_KEEP,w,h);
    imagem->create();
    }
  }


void IconeDesktop::create(){
  FXMainWindow::create();
  fonte->create();
  XSetWindowAttributes attr;
  attr.override_redirect=True;
  XChangeWindowAttributes((Display*)getApp()->getDisplay(),id(),CWOverrideRedirect,&attr);
  montarImagem();
  }


// Fica no fundo da pilha: qualquer janela aberta passa por cima.
void IconeDesktop::show(){
  FXMainWindow::show();
  lower();
  }


void IconeDesktop::selecionar(FXbool s){
  if(s==selecionado) return;
  selecionado=s;
  montarImagem();
  update();
  }


long IconeDesktop::onPaint(FXObject*,FXSelector,void* p){
  FXEvent* ev=(FXEvent*)p;
  FXDCWindow dc(this,ev);
  if(imagem) dc.drawImage(imagem,0,0);
  // Nome em até duas linhas, centralizado, com sombra para ler sobre
  // qualquer papel de parede.
  dc.setFont(fonte);
  FXString linhas[2];
  FXint nl=0;
  FXString resto=nome;
  while(!resto.empty() && nl<2){
    FXString linha=resto;
    if(fonte->getTextWidth(linha)>ICONE_LARGURA-8){
      FXint corte=-1;
      for(FXint k=0;k<resto.length();k++){
        if(resto[k]==' ' && fonte->getTextWidth(resto.left(k))<=ICONE_LARGURA-8) corte=k;
        }
      if(corte>0) linha=resto.left(corte);
      }
    linhas[nl++]=linha;
    resto=resto.mid(linha.length(),resto.length()).trim();
    }
  FXint y=8+ICONE_TAM+4+fonte->getFontAscent();
  for(FXint k=0;k<nl;k++){
    FXint x=(ICONE_LARGURA-fonte->getTextWidth(linhas[k]))/2;
    dc.setForeground(FXRGB(0,0,0));
    dc.drawText(x+1,y+1,linhas[k]);
    dc.setForeground(S2);
    dc.drawText(x,y,linhas[k]);
    y+=fonte->getFontHeight();
    }
  return 1;
  }


static void salvarIconesDesktop();

long IconeDesktop::onClique(FXObject*,FXSelector,void* p){
  FXEvent* ev=(FXEvent*)p;
  for(size_t i=0;i<iconesDesktop.size();i++) iconesDesktop[i]->selecionar(iconesDesktop[i]==this);
  if(ev->click_count>=2){
    apertado=false;
    selecionar(false);
    executar(cmd);
    return 1;
    }
  apertado=true;
  arrastando=false;
  pegaX=ev->win_x; pegaY=ev->win_y;
  inicioX=ev->root_x; inicioY=ev->root_y;
  return 1;
  }


// Arrastar: só começa depois de 5 px, para não confundir com um clique.
long IconeDesktop::onMover(FXObject*,FXSelector,void* p){
  FXEvent* ev=(FXEvent*)p;
  if(!apertado) return 1;
  if(!arrastando && FXABS(ev->root_x-inicioX)+FXABS(ev->root_y-inicioY)<5) return 1;
  arrastando=true;
  move(ev->root_x-pegaX,ev->root_y-pegaY);
  return 1;
  }


// Ao soltar, encaixa numa grade de 8 px dentro da tela, refaz o fundo com
// o pedaço novo do papel de parede e grava as posições.
long IconeDesktop::onSoltar(FXObject*,FXSelector,void*){
  FXbool movido=arrastando;
  apertado=arrastando=false;
  if(!movido) return 1;
  FXint sw=getRoot()->getWidth(),sh=getRoot()->getHeight();
  FXint x=((getX()+4)/8)*8,y=((getY()+4)/8)*8;
  x=FXCLAMP(0,x,sw-ICONE_LARGURA);
  y=FXCLAMP(0,y,sh-ICONE_ALTURA);
  move(x,y);
  lower();
  getApp()->flush(true);
  montarImagem();
  update();
  salvarIconesDesktop();
  return 1;
  }


// Menu do botão direito, nas cores do tema. O FXMenuPane é um popup: abre
// por cima de tudo e fecha ao clicar fora.
static FXMenuCommand* itemMenu(FXMenuPane* m,const FXString& texto,FXObject* tgt,FXSelector id,FXFont* f){
  FXMenuCommand* c=new FXMenuCommand(m,texto,NULL,tgt,id);
  c->setBackColor(N1);
  c->setTextColor(S2);
  c->setSelBackColor(F3);
  c->setSelTextColor(S2);
  c->setFont(f);
  return c;
  }

void IconeDesktop::menuDeContexto(FXint x,FXint y){
  static FXFont* fonteMenu=NULL;
  if(!fonteMenu){ fonteMenu=new FXFont(getApp(),"DejaVu Sans",10); fonteMenu->create(); }
  static FXFont* fonteNegrito=NULL;
  if(!fonteNegrito){ fonteNegrito=new FXFont(getApp(),"DejaVu Sans",10,FXFont::Bold); fonteNegrito->create(); }
  FXMenuPane menu(this,POPUP_VERTICAL|FRAME_LINE);
  menu.setBackColor(N1);
  menu.setBorderColor(N3);
  itemMenu(&menu,"Abrir",this,ID_ABRIR,fonteNegrito);
  itemMenu(&menu,"Executar como administrador",this,ID_ADMIN,fonteMenu);
  FXMenuSeparator* sep=new FXMenuSeparator(&menu);
  sep->setBackColor(N1);
  sep->setHiliteColor(N3);
  sep->setShadowColor(N3);
  itemMenu(&menu,"Renomear",this,ID_RENOMEAR,fonteMenu);
  itemMenu(&menu,"Remover da área de trabalho",this,ID_REMOVER,fonteMenu);
  menu.create();
  menu.popup(NULL,x,y);
  getApp()->runModalWhileShown(&menu);
  }


long IconeDesktop::onBotaoDireito(FXObject*,FXSelector,void* p){
  FXEvent* ev=(FXEvent*)p;
  for(size_t i=0;i<iconesDesktop.size();i++) iconesDesktop[i]->selecionar(iconesDesktop[i]==this);
  menuDeContexto(ev->root_x,ev->root_y);
  return 1;
  }


long IconeDesktop::onAbrir(FXObject*,FXSelector,void*){
  selecionar(false);
  executar(cmd);
  return 1;
  }


long IconeDesktop::onAdmin(FXObject*,FXSelector,void*){
  selecionar(false);
  executarComoAdmin(nome,cmd);
  return 1;
  }


long IconeDesktop::onRenomear(FXObject*,FXSelector,void*){
  FXString novo=nome;
  if(FXInputDialog::getString(novo,getApp(),"Renomear","Novo nome do ícone:")){
    novo.trim();
    if(!novo.empty() && novo!=nome){
      nome=novo;
      setTitle(nome);
      update();
      salvarIconesDesktop();
      }
    }
  selecionar(false);
  return 1;
  }


// Remove só o atalho: o programa continua instalado.
long IconeDesktop::onRemover(FXObject*,FXSelector,void*){
  FXString pergunta="Remover \""+nome+"\" da área de trabalho?\nO programa continua instalado.";
  if(FXMessageBox::question(getApp(),MBOX_YES_NO,"Remover atalho","%s",pergunta.text())!=MBOX_CLICKED_YES){
    selecionar(false);
    return 1;
    }
  for(size_t i=0;i<iconesDesktop.size();i++){
    if(iconesDesktop[i]==this){ iconesDesktop.erase(iconesDesktop.begin()+i); break; }
    }
  hide();
  salvarIconesDesktop();
  return 1;
  }


// Lê ~/.fluxbox/desktop.icons (formato do fbdesk: blocos [Desktop Entry]
// com Icon=, Name=, Exec= e Pos= opcional) e cria os ícones.
static void criarIconesDesktop(FXApp* app){
  FXString texto=lerArquivo(FXSystem::getHomeDirectory()+"/.fluxbox/desktop.icons");
  if(texto.empty()) return;
  FXFont* fonte=new FXFont(app,"DejaVu Sans",9,FXFont::Bold);
  FXint n=texto.contains('\n')+1;
  FXString nome,cmd,icone;
  FXint px=-1,py=-1,proximoY=16;
  FXbool dentro=false;
  for(FXint i=0;i<n;i++){
    FXString l=texto.section('\n',i).trim();
    if(l.empty() || l[0]=='#') continue;
    if(l=="[Desktop Entry]"){ dentro=true; nome=cmd=icone=FXString::null; px=py=-1; continue; }
    if(!dentro) continue;
    if(l=="[end]"){
      dentro=false;
      if(cmd.empty()) continue;
      FXString caminho=icone;
      if(icone.find('/')<0) caminho=FXString(DIR_ICONES_DESKTOP)+icone+".png";
      if(px<0){ px=16; py=proximoY; }
      proximoY=FXMAX(proximoY,py+ICONE_ALTURA+8);
      iconesDesktop.push_back(new IconeDesktop(app,nome,cmd,caminho,icone,px,py,fonte));
      continue;
      }
    FXint eq=l.find('=');
    if(eq<0) continue;
    FXString chave=l.left(eq).trim(),valor=l.mid(eq+1,l.length()).trim();
    if(chave=="Name") nome=valor;
    else if(chave=="Exec") cmd=valor;
    else if(chave=="Icon") icone=valor;
    else if(chave=="Pos"){ px=FXIntVal(valor.section(' ',0)); py=FXIntVal(valor.after(' ').trim()); }
    }
  }


// Regrava ~/.fluxbox/desktop.icons com a posição atual de cada ícone.
static void salvarIconesDesktop(){
  FXString t="# Ícones da área de trabalho, desenhados pelo \"iniciar\" (apps/iniciar).\n"
             "# Duplo clique abre; arrastar muda o lugar (a posição é gravada aqui).\n"
             "# Cada ícone:\n"
             "#   [Desktop Entry]\n"
             "#   Icon=nome (de /usr/pkg/share/iniciar/icons-desktop) ou caminho de um PNG\n"
             "#   Name=texto embaixo do ícone\n"
             "#   Exec=comando\n"
             "#   Pos=x y        (opcional: sem ele, os ícones descem em coluna)\n"
             "#   [end]\n";
  for(size_t i=0;i<iconesDesktop.size();i++){
    IconeDesktop* d=iconesDesktop[i];
    t+="[Desktop Entry]\n";
    t+="Icon="+d->getValorIcone()+"\n";
    t+="Name="+d->getNome()+"\n";
    t+="Exec="+d->getCmd()+"\n";
    t+=FXStringFormat("Pos=%d %d\n",d->getX(),d->getY());
    t+="[end]\n\n";
    }
  FXString arquivo=FXSystem::getHomeDirectory()+"/.fluxbox/desktop.icons";
  FXString temp=arquivo+".novo";
  FXFile f(temp,FXIO::Writing);
  if(!f.isOpen()) return;
  f.writeBlock(t.text(),t.length());
  f.close();
  FXFile::rename(temp,arquivo);
  }


/*******************************************************************************/

class JanelaBotao : public FXMainWindow {
  FXDECLARE(JanelaBotao)
protected:
  MenuIniciar* menu;
  Item*        botao;
  FXbool       vertical;     // a barra do Fluxbox está de pé (Left/Right)
  JanelaBotao(){}
  void acompanharBarra();
public:
  enum { ID_INICIAR=FXMainWindow::ID_LAST, ID_VIGIAR };
  JanelaBotao(FXApp* a);
  virtual void create();
  long onIniciar(FXObject*,FXSelector,void*);
  long onVigiar(FXObject*,FXSelector,void*);
  };

FXDEFMAP(JanelaBotao) JanelaBotaoMap[]={
  FXMAPFUNC(SEL_COMMAND,JanelaBotao::ID_INICIAR,JanelaBotao::onIniciar),
  FXMAPFUNC(SEL_TIMEOUT,JanelaBotao::ID_VIGIAR,JanelaBotao::onVigiar),
  };

FXIMPLEMENT(JanelaBotao,FXMainWindow,JanelaBotaoMap,ARRAYNUMBER(JanelaBotaoMap))


JanelaBotao::JanelaBotao(FXApp* a):FXMainWindow(a,"Iniciar",NULL,NULL,DECOR_NONE,0,0,1,1,0,0,0,0,0,0){
  setBackColor(N0);
  vertical=false;
  Item* b=botao=new Item(this," Iniciar",carregarIcone(a,"logo"),this,ID_INICIAR,F3,FXRGB(0x6f,0x93,0xbd),S2,
                   ICON_BEFORE_TEXT|JUSTIFY_CENTER_X|JUSTIFY_CENTER_Y|LAYOUT_FILL_X|LAYOUT_FILL_Y,2);
  b->setFont(new FXFont(a,"DejaVu Sans",10,FXFont::Bold));
  menu=new MenuIniciar(this);
  }


// Tira a janela do controle do gerenciador de janelas (override-redirect):
// sem moldura, sem entrada na barra de tarefas e sem roubar o foco.
void JanelaBotao::create(){
  FXint sh=getRoot()->getHeight();
  position(0,sh-ALTURA_PADRAO,LARGURA_BOTAO,ALTURA_PADRAO);   // até achar a barra
  FXMainWindow::create();
  XSetWindowAttributes attr;
  attr.override_redirect=True;
  XChangeWindowAttributes((Display*)getApp()->getDisplay(),id(),CWOverrideRedirect,&attr);
  acompanharBarra();
  getApp()->addTimeout(this,ID_VIGIAR,1000);
  }


// Encosta o botão na barra, onde quer que ela esteja:
//  - barra horizontal: mesma altura e linha, no espaço livre à esquerda
//    dela (ou à direita, se a barra encosta na esquerda); se a barra ocupa
//    a largura toda, o botão fica por cima da ponta esquerda;
//  - barra vertical: quadrado, logo acima dela (ou por cima do topo).
void JanelaBotao::acompanharBarra(){
  FXint sw=getRoot()->getWidth();
  FXint sh=getRoot()->getHeight();
  FXint tx,ty,tw,th;
  if(!acharBarra((Display*)getApp()->getDisplay(),sw,sh,tx,ty,tw,th)) return;
  FXint x,y,w,h;
  vertical=(tw<th);
  if(!vertical){
    // usa o espaço livre à esquerda da barra; se não houver, o da direita
    FXint livreEsq=tx, livreDir=sw-(tx+tw);
    h=th; y=ty;
    if(livreEsq>=40){ w=FXMIN(livreEsq,LARGURA_BOTAO); x=tx-w; }
    else if(livreDir>=40){ w=FXMIN(livreDir,LARGURA_BOTAO); x=tx+tw; }
    else{ w=LARGURA_BOTAO; x=0; }
    }
  else{
    w=h=tw; x=tx;
    y=(ty>=h)?ty-h:ty;
    }
  botao->setText(w>=LARGURA_MINIMA?" Iniciar":"");
  if(x!=getX() || y!=getY() || w!=getWidth() || h!=getHeight()){
    position(x,y,w,h);
    }
  raise();
  }


long JanelaBotao::onVigiar(FXObject*,FXSelector,void*){
  if(!menu->shown()) acompanharBarra();
  getApp()->addTimeout(this,ID_VIGIAR,1000);
  return 1;
  }


long JanelaBotao::onIniciar(FXObject*,FXSelector,void*){
  if(menu->shown()) menu->popdown();
  else menu->abrir(getX(),getY(),getWidth(),getHeight(),vertical);
  return 1;
  }


int main(int argc,char* argv[]){
  signal(SIGCHLD,SIG_IGN);       // não deixa processos zumbis
  ajustarPath();
  FXApp app("iniciar","MINIX");
  app.init(argc,argv);
  new FXToolTip(&app);
  JanelaBotao* w=new JanelaBotao(&app);
  criarIconesDesktop(&app);
  app.create();
  for(size_t i=0;i<iconesDesktop.size();i++) iconesDesktop[i]->show();
  w->show();
  return app.run();
  }
