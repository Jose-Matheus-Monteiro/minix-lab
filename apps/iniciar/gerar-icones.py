#!/usr/bin/env python3
# Gera os ícones do menu Iniciar (paleta MinixNord) em icons/.
# Uso: python3 gerar-icones.py            ícones do menu (PNG, em icons/)
#      python3 gerar-icones.py --desktop  ícones da área de trabalho (48 px, com
#                                         transparência suave, em icons-desktop/)
# Precisa do Pillow e da fonte DejaVu no host.
#
# O FOX 1.6 não mistura transparência parcial: cada pixel é opaco ou
# transparente. Por isso a silhueta de cada ícone é desenhada sem
# suavização, e só os detalhes internos são suavizados.
import os
from PIL import Image, ImageDraw, ImageFont

AQUI = os.path.dirname(os.path.abspath(__file__))
SAIDA = os.path.join(AQUI, "icons")
FONTE = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf"
FONTE_SANS = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

N0, N1, N2, N3 = "#2e3440", "#3b4252", "#434c5e", "#4c566a"
S0, S1, S2 = "#d8dee9", "#e5e9f0", "#eceff4"
F0, F1, F2, F3 = "#8fbcbb", "#88c0d0", "#81a1c1", "#5e81ac"
VERMELHO, LARANJA, AMARELO, VERDE = "#bf616a", "#d08770", "#ebcb8b", "#a3be8c"

ESCALA = 4  # desenha em 4x e reduz, para suavizar os detalhes
BINARIO = True    # transparência só total ou nenhuma (ícones do FOX)
# O tamanho final é t * ESCALA / 4: com ESCALA 6, um ícone de 32 sai com 48.


def novo(t):
    img = Image.new("RGBA", (t * ESCALA, t * ESCALA), (0, 0, 0, 0))
    return img, ImageDraw.Draw(img)


def r(v):
    # aceita [x0, y0, x1, y1, ...] ou [(x, y), ...]
    if v and isinstance(v[0], tuple):
        return [(int(round(x * ESCALA)), int(round(y * ESCALA))) for x, y in v]
    return [int(round(x * ESCALA)) for x in v]


def salvar(img, nome, t):
    t = int(round(t * ESCALA / 4))
    img = img.resize((t, t), Image.LANCZOS)
    if not BINARIO:
        img.save(os.path.join(SAIDA, nome + ".png"))
        return
    # silhueta binária: os ícones do FOX não fazem mistura parcial
    px = img.load()
    for y in range(t):
        for x in range(t):
            c = px[x, y]
            px[x, y] = (c[0], c[1], c[2], 255 if c[3] >= 128 else 0)
    img.save(os.path.join(SAIDA, nome + ".png"))


def quadrado(d, cor, t=32, m=1, raio=6):
    d.rounded_rectangle(r([m, m, t - m, t - m]), radius=raio * ESCALA, fill=cor)


def terminal():
    img, d = novo(32)
    quadrado(d, N0)
    d.rectangle(r([1, 1, 31, 7]), fill=N3)
    d.rounded_rectangle(r([1, 1, 31, 9]), radius=6 * ESCALA, fill=N3)
    d.rectangle(r([1, 6, 31, 9]), fill=N0)
    f = ImageFont.truetype(FONTE, 13 * ESCALA)
    d.text(r([5, 10]), ">_", font=f, fill=VERDE)
    salvar(img, "terminal", 32)


def pasta():
    img, d = novo(32)
    d.rounded_rectangle(r([2, 6, 14, 12]), radius=2 * ESCALA, fill=LARANJA)
    d.rounded_rectangle(r([2, 9, 30, 27]), radius=3 * ESCALA, fill=AMARELO)
    d.rectangle(r([2, 9, 30, 11]), fill="#e3be78")
    salvar(img, "pasta", 32)


def editor():
    img, d = novo(32)
    d.polygon(r([(6, 2), (21, 2), (27, 8), (27, 30), (6, 30)]), fill=S2)
    d.polygon(r([(21, 2), (27, 8), (21, 8)]), fill=S0)
    for y in (12, 16, 20, 24):
        d.rectangle(r([10, y, 23 if y != 24 else 18, y + 1.5]), fill=F3)
    d.line(r([6, 2, 21, 2, 27, 8, 27, 30, 6, 30, 6, 2]), fill=N3, width=ESCALA)
    salvar(img, "editor", 32)


def imagem():
    img, d = novo(32)
    quadrado(d, F1, raio=4)
    d.ellipse(r([20, 6, 26, 12]), fill=AMARELO)
    d.polygon(r([(2, 27), (12, 13), (20, 27)]), fill=VERDE)
    d.polygon(r([(12, 27), (21, 17), (30, 27)]), fill="#8fa876")
    d.rectangle(r([2, 26, 30, 30]), fill="#8fa876")
    salvar(img, "imagem", 32)


def navegador():
    img, d = novo(32)
    d.ellipse(r([2, 2, 30, 30]), fill=F3)
    w = ESCALA * 1.5
    d.ellipse(r([9, 3, 23, 29]), outline=S2, width=int(w))
    d.line(r([16, 3, 16, 29]), fill=S2, width=int(w))
    d.line(r([3, 16, 29, 16]), fill=S2, width=int(w))
    d.arc(r([4, 0, 28, 12]), 20, 160, fill=S2, width=int(w))
    d.arc(r([4, 20, 28, 32]), 200, 340, fill=S2, width=int(w))
    salvar(img, "navegador", 32)


def calculadora():
    img, d = novo(32)
    d.rounded_rectangle(r([5, 1, 27, 31]), radius=4 * ESCALA, fill=N3)
    d.rectangle(r([8, 4, 24, 10]), fill=VERDE)
    for i, y in enumerate((13, 18, 23)):
        for j, x in enumerate((8, 14, 20)):
            cor = LARANJA if (j == 2) else S0
            d.rectangle(r([x, y, x + 4, y + 3.5]), fill=cor)
    salvar(img, "calculadora", 32)


def relogio():
    img, d = novo(32)
    d.ellipse(r([2, 2, 30, 30]), fill=N3)
    d.ellipse(r([4.5, 4.5, 27.5, 27.5]), fill=S2)
    d.line(r([16, 16, 16, 7]), fill=N0, width=2 * ESCALA)
    d.line(r([16, 16, 22, 19]), fill=VERMELHO, width=int(1.5 * ESCALA))
    d.ellipse(r([14.5, 14.5, 17.5, 17.5]), fill=N0)
    salvar(img, "relogio", 32)


def processos():
    img, d = novo(32)
    quadrado(d, N0)
    for x, h, cor in ((6, 10, F1), (12, 16, VERDE), (18, 7, AMARELO), (24, 13, F1)):
        d.rectangle(r([x, 27 - h, x + 4, 27]), fill=cor)
    salvar(img, "processos", 32)


def disco():
    img, d = novo(32)
    d.rounded_rectangle(r([2, 8, 30, 25]), radius=3 * ESCALA, fill=N3)
    d.rectangle(r([5, 11, 27, 18]), fill=N2)
    d.ellipse(r([23, 20, 26, 23]), fill=VERDE)
    d.rectangle(r([5, 21, 18, 22]), fill=S0)
    salvar(img, "disco", 32)


def info():
    img, d = novo(32)
    d.ellipse(r([2, 2, 30, 30]), fill=F3)
    f = ImageFont.truetype(FONTE_SANS, 20 * ESCALA)
    d.text(r([16, 17]), "i", font=f, fill=S2, anchor="mm")
    salvar(img, "info", 32)


def programa():
    img, d = novo(32)
    quadrado(d, F2)
    d.polygon(r([(16, 7), (25, 16), (16, 25), (7, 16)]), fill=S2)
    salvar(img, "programa", 32)


def usuario():
    img, d = novo(48)
    s = 48 / 32
    d.rounded_rectangle(r([1 * s, 1 * s, 31 * s, 31 * s]), radius=6 * s * ESCALA, fill=F3)
    d.ellipse(r([11 * s, 6 * s, 21 * s, 16 * s]), fill=S2)
    d.chord(r([6 * s, 17 * s, 26 * s, 37 * s]), 180, 360, fill=S2)
    salvar(img, "usuario", 48)


def desligar():
    img, d = novo(16)
    w = int(1.8 * ESCALA)
    d.arc(r([2, 2.5, 14, 14.5]), 300, 240, fill=S2, width=w)
    d.line(r([8, 1, 8, 8]), fill=S2, width=w)
    salvar(img, "desligar", 16)


def reiniciar():
    img, d = novo(16)
    w = int(1.8 * ESCALA)
    d.arc(r([2, 2, 14, 14]), 40, 330, fill=S2, width=w)
    d.polygon(r([(10, 0.5), (15, 3.5), (10.5, 7)]), fill=S2)
    salvar(img, "reiniciar", 16)


def sair():
    img, d = novo(16)
    w = int(1.8 * ESCALA)
    d.line(r([7, 2, 2, 2, 2, 14, 7, 14]), fill=S2, width=w)
    d.line(r([6, 8, 14, 8]), fill=S2, width=w)
    d.polygon(r([(11, 4.5), (15, 8), (11, 11.5)]), fill=S2)
    salvar(img, "sair", 16)


def logo():
    # Marca do botão Iniciar: um "M" num círculo.
    img, d = novo(18)
    d.ellipse(r([0.5, 0.5, 17.5, 17.5]), fill=F1)
    f = ImageFont.truetype(FONTE_SANS, 11 * ESCALA)
    d.text(r([9, 9.5]), "M", font=f, fill=N0, anchor="mm")
    salvar(img, "logo", 18)


if __name__ == "__main__":
    import sys
    if "--desktop" in sys.argv:
        ESCALA, BINARIO = 6, False
        SAIDA = os.path.join(AQUI, "icons-desktop")
        icones = (terminal, pasta, editor, navegador, disco)
    else:
        icones = (terminal, pasta, editor, imagem, navegador, calculadora, relogio,
                  processos, disco, info, programa, usuario, desligar, reiniciar,
                  sair, logo)
    os.makedirs(SAIDA, exist_ok=True)
    for f in icones:
        f()
    print("ícones em", SAIDA)
