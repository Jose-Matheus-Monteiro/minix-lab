// iniciar: botão "Iniciar" para a barra do Fluxbox no MINIX 3.
//
// O Fluxbox 1.3.2 não aceita botões na barra de tarefas. Então este programa
// cria uma janela pequena, sem moldura, no canto inferior esquerdo, ao lado
// da barra (que fica com 94% da largura, alinhada à direita).
//
// Clicar no botão abre o menu do Fluxbox (fluxbox-remote RootMenu).

#include <fx.h>
#include <X11/Xlib.h>
#include <signal.h>
#include <unistd.h>

// Paleta MinixNord (mesma do tema do Fluxbox)
static const FXColor COR_BARRA  = FXRGB(0x2e,0x34,0x40);
static const FXColor COR_TEXTO  = FXRGB(0xec,0xef,0xf4);
static const FXColor COR_ACENTO = FXRGB(0x5e,0x81,0xac);

static const FXint ALTURA_BARRA   = 30;   // session.screen0.toolbar.height
static const FXint LARGURA_BARRA  = 94;   // session.screen0.toolbar.widthPercent

// Roda um comando em segundo plano, sem esperar por ele.
static void executar(const FXString& cmd){
  if(fork()==0){
    setsid();
    execl("/bin/sh","sh","-c",cmd.text(),(char*)NULL);
    _exit(127);
    }
  }


class JanelaBotao : public FXMainWindow {
  FXDECLARE(JanelaBotao)
protected:
  JanelaBotao(){}
public:
  enum { ID_INICIAR=FXMainWindow::ID_LAST };
  JanelaBotao(FXApp* a);
  virtual void create();
  long onIniciar(FXObject*,FXSelector,void*);
  };

FXDEFMAP(JanelaBotao) JanelaBotaoMap[]={
  FXMAPFUNC(SEL_COMMAND,JanelaBotao::ID_INICIAR,JanelaBotao::onIniciar),
  };

FXIMPLEMENT(JanelaBotao,FXMainWindow,JanelaBotaoMap,ARRAYNUMBER(JanelaBotaoMap))


JanelaBotao::JanelaBotao(FXApp* a):FXMainWindow(a,"Iniciar",NULL,NULL,DECOR_NONE,0,0,1,1,0,0,0,0,0,0){
  setBackColor(COR_BARRA);
  FXButton* b=new FXButton(this,"Iniciar",NULL,this,ID_INICIAR,
                           FRAME_NONE|JUSTIFY_CENTER_X|JUSTIFY_CENTER_Y|LAYOUT_FILL_X|LAYOUT_FILL_Y);
  b->setBackColor(COR_ACENTO);
  b->setTextColor(COR_TEXTO);
  b->setFont(new FXFont(a,"helvetica",11,FXFont::Bold));
  }


// Posiciona no canto inferior esquerdo e tira a janela do controle do
// gerenciador de janelas (override-redirect): sem moldura, sem entrada na
// barra de tarefas e sem roubar o foco.
void JanelaBotao::create(){
  FXint sw=getRoot()->getWidth();
  FXint sh=getRoot()->getHeight();
  FXint w=sw-(sw*LARGURA_BARRA)/100;
  position(0,sh-ALTURA_BARRA,w,ALTURA_BARRA);
  FXMainWindow::create();
  XSetWindowAttributes attr;
  attr.override_redirect=True;
  XChangeWindowAttributes((Display*)getApp()->getDisplay(),id(),CWOverrideRedirect,&attr);
  }


long JanelaBotao::onIniciar(FXObject*,FXSelector,void*){
  executar("fluxbox-remote RootMenu");
  return 1;
  }


int main(int argc,char* argv[]){
  signal(SIGCHLD,SIG_IGN);       // não deixa processos zumbis
  FXApp app("iniciar","MINIX");
  app.init(argc,argv);
  JanelaBotao* w=new JanelaBotao(&app);
  app.create();
  w->show();
  return app.run();
  }
