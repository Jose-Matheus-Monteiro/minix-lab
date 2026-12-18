# Sessão gráfica do root: carregada pelo startx
PATH=$PATH:/usr/pkg/bin:/usr/pkg/sbin:/usr/X11R7/bin
export PATH
xrdb -merge $HOME/.Xresources
feh --no-fehbg --bg-fill $HOME/.fluxbox/backgrounds/minix.png
xterm &
/usr/pkg/bin/iniciar &   # botão Iniciar (apps/iniciar)
exec /usr/pkg/bin/startfluxbox
