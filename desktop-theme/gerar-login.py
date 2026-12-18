#!/usr/bin/env python3
# Gera as imagens da tela de login (xdm) em etc/X11/xdm/minix/:
#   fundo-login.png  papel de parede sem o texto "MINIX 3" (a caixa de login
#                    fica no centro)
#   logo.xpm         marca do MINIX ao lado dos campos de usuário e senha
#
# O greeter do xdm só lê XPM, sem transparência parcial: o logo já sai
# desenhado sobre a cor da caixa (xlogin*background).
#
# Uso: python3 gerar-login.py   (precisa do Pillow e da fonte DejaVu)
import os
import subprocess
import sys
from PIL import Image, ImageDraw, ImageFont

AQUI = os.path.dirname(os.path.abspath(__file__))
SAIDA = os.path.join(AQUI, "etc/X11/xdm/minix")
FONTE = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

FUNDO_CAIXA = "#3b4252"   # xlogin*background
CIRCULO = "#88c0d0"
LETRA = "#2e3440"
TAM = 72
ESCALA = 8


def logo():
    s = TAM * ESCALA
    img = Image.new("RGB", (s, s), FUNDO_CAIXA)
    d = ImageDraw.Draw(img)
    m = 2 * ESCALA
    d.ellipse([m, m, s - m, s - m], fill=CIRCULO)
    f = ImageFont.truetype(FONTE, 42 * ESCALA)
    d.text((s / 2, s / 2 + 2 * ESCALA), "M", font=f, fill=LETRA, anchor="mm")
    img = img.resize((TAM, TAM), Image.LANCZOS)
    img = img.convert("P", palette=Image.ADAPTIVE, colors=64).convert("RGB")
    px = img.load()
    cores = {}
    simbolos = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789#$%&"
    linhas = []
    for y in range(TAM):
        linha = ""
        for x in range(TAM):
            c = "#%02x%02x%02x" % px[x, y]
            if c not in cores:
                cores[c] = simbolos[len(cores)]
            linha += cores[c]
        linhas.append(linha)
    out = ["/* XPM */", "static char *logo[] = {", '"%d %d %d 1",' % (TAM, TAM, len(cores))]
    out += ['"%s c %s",' % (sim, c) for c, sim in cores.items()]
    out += ['"%s"%s' % (l, "," if i < TAM - 1 else "") for i, l in enumerate(linhas)]
    out.append("};")
    with open(os.path.join(SAIDA, "logo.xpm"), "w") as f:
        f.write("\n".join(out) + "\n")


if __name__ == "__main__":
    os.makedirs(SAIDA, exist_ok=True)
    logo()
    subprocess.run([sys.executable, "-I", os.path.join(AQUI, "gerar-wallpaper.py"),
                    os.path.join(SAIDA, "fundo-login.png"), "--sem-texto"], check=True)
    print("imagens em", SAIDA)
