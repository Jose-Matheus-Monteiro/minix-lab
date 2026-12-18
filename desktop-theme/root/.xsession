#!/bin/sh
# Sessão aberta pela tela de login (xdm): a mesma do startx.
exec /bin/sh "$HOME/.xinitrc"
