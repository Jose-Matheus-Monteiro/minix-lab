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

#include <fx.h>
#include <FXPNGIcon.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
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


// Roda um comando em segundo plano, sem esperar por ele.
static void executar(const FXString& cmd){
  if(fork()==0){
    setsid();
    execl("/bin/sh","sh","-c",cmd.text(),(char*)NULL);
    _exit(127);
    }
  }


// O menu do Fluxbox fica em latin1; o FOX trabalha em UTF-8.
static FXString latin1(const FXString& s){
  FXString r;
  for(FXint i=0;i<s.length();i++){
    FXuchar c=(FXuchar)s[i];
    if(c<0x80){ r.append((FXchar)c); }
    else{ r.append((FXchar)(0xC0|(c>>6))); r.append((FXchar)(0x80|(c&0x3F))); }
    }
  return r;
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

  FXHorizontalFrame* energia=new FXHorizontalFrame(dir,LAYOUT_FILL_X|LAYOUT_BOTTOM,0,0,0,0,0,0,0,0,4,0);
  energia->setBackColor(N1);
  Item* b=new Item(energia,"Desligar",carregarIcone(a,"desligar"),this,ID_DESLIGAR,F3,VERMELHO,S2,LAYOUT_FILL_X|ICON_BEFORE_TEXT|JUSTIFY_CENTER_X,5);
  b->setFont(fonteNegrito);
  b->setTipText("Desligar o MINIX");
  b=new Item(energia,FXString::null,carregarIcone(a,"reiniciar"),this,ID_REINICIAR,N3,F3,S2,0,5);
  b->setTipText("Reiniciar o MINIX");
  b=new Item(energia,FXString::null,carregarIcone(a,"sair"),this,ID_SAIR,N3,F3,S2,0,5);
  b->setTipText("Sair do modo gr\xC3\xA1""fico");
  }


Item* MenuIniciar::atalho(FXComposite* p,const FXString& texto,const char* icone,FXSelector id){
  Item* b=new Item(p,texto,carregarIcone(getApp(),icone),this,id,N1,N3,S2,LAYOUT_FILL_X|JUSTIFY_LEFT|ICON_BEFORE_TEXT,5);
  b->setFont(fonte);
  return b;
  }


// Lê as entradas [exec] do menu do Fluxbox, guardando o submenu de cada uma.
void MenuIniciar::lerMenuFluxbox(){
  FXString arquivo=FXSystem::getHomeDirectory()+"/.fluxbox/menu";
  FXFile f(arquivo,FXIO::Reading);
  if(!f.isOpen()) return;
  FXString texto;
  texto.length((FXint)f.size());
  f.readBlock((void*)texto.text(),texto.length());
  f.close();
  texto=latin1(texto);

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
    executar(cmd);
    }
  return 1;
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
  FXApp app("iniciar","MINIX");
  app.init(argc,argv);
  new FXToolTip(&app);
  JanelaBotao* w=new JanelaBotao(&app);
  app.create();
  w->show();
  return app.run();
  }
