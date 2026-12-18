#!/usr/bin/env python3
# Gera os botões redondos da barra de título (minimizar, maximizar, fechar)
# para o tema MinixNord do Fluxbox, em XPM.
#
# O Fluxbox do MINIX é compilado sem imlib2: só lê XPM, e sem transparência
# parcial. Por isso cada botão é desenhado já sobre a cor da barra de título
# (focada ou não), e as bordas suaves ficam por conta da própria imagem.
#
# Uso: python3 gerar-botoes.py   (precisa do Pillow)
import os
from PIL import Image, ImageDraw

AQUI = os.path.dirname(os.path.abspath(__file__))
SAIDA = os.path.join(AQUI, "root/.fluxbox/styles/MinixNord/pixmaps")

# window.title.height (34) - 2 * window.bevelWidth (4)
TAM = 26
K = TAM / 18          # os traços foram desenhados para 18 px
ESCALA = 8

TITULO_FOCO = "#3b4252"     # window.title.focus.color
TITULO_SEM_FOCO = "#2e3440"  # window.title.unfocus.color

LARANJA = "#d08770"
LARANJA_CLARO = "#e0a088"
CINZA = "#4c566a"
CINZA_CLARO = "#5e6b82"
CINZA_APAGADO = "#3b4252"
BRANCO = "#eceff4"
APAGADO = "#616e88"


def botao(fundo, bolinha, desenho, cor_desenho):
    s = TAM * ESCALA
    img = Image.new("RGB", (s, s), fundo)
    d = ImageDraw.Draw(img)
    m = 1.5 * K * ESCALA
    d.ellipse([m, m, s - m, s - m], fill=bolinha)
    w = int(1.4 * K * ESCALA)
    c = s / 2
    k = 3.2 * K * ESCALA      # meio-tamanho do símbolo
    if desenho == "fechar":
        d.line([c - k, c - k, c + k, c + k], fill=cor_desenho, width=w)
        d.line([c - k, c + k, c + k, c - k], fill=cor_desenho, width=w)
    elif desenho == "minimizar":
        d.line([c - k, c + 0.5 * K * ESCALA, c + k, c + 0.5 * K * ESCALA], fill=cor_desenho, width=w)
    elif desenho == "maximizar":
        d.rectangle([c - k, c - k, c + k, c + k], outline=cor_desenho, width=w)
    return img.resize((TAM, TAM), Image.LANCZOS)


def salvar_xpm(img, nome):
    img = img.convert("P", palette=Image.ADAPTIVE, colors=60).convert("RGB")
    px = img.load()
    cores = {}
    for y in range(TAM):
        for x in range(TAM):
            c = "#%02x%02x%02x" % px[x, y]
            cores.setdefault(c, None)
    simbolos = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
    for i, c in enumerate(cores):
        cores[c] = simbolos[i]
    linhas = ['/* XPM */', 'static char *%s[] = {' % nome.replace("-", "_"),
              '"%d %d %d 1",' % (TAM, TAM, len(cores))]
    linhas += ['"%s c %s",' % (s, c) for c, s in cores.items()]
    for y in range(TAM):
        linha = "".join(cores["#%02x%02x%02x" % px[x, y]] for x in range(TAM))
        linhas.append('"%s"%s' % (linha, "," if y < TAM - 1 else ""))
    linhas.append("};")
    with open(os.path.join(SAIDA, nome + ".xpm"), "w") as f:
        f.write("\n".join(linhas) + "\n")


if __name__ == "__main__":
    os.makedirs(SAIDA, exist_ok=True)
    for desenho in ("fechar", "minimizar", "maximizar"):
        if desenho == "fechar":
            normal, apertado = LARANJA, LARANJA_CLARO
        else:
            normal, apertado = CINZA, CINZA_CLARO
        salvar_xpm(botao(TITULO_FOCO, normal, desenho, BRANCO), desenho)
        salvar_xpm(botao(TITULO_FOCO, apertado, desenho, BRANCO), desenho + "-apertado")
        salvar_xpm(botao(TITULO_SEM_FOCO, CINZA_APAGADO, desenho, APAGADO), desenho + "-sem-foco")
    print("botões em", SAIDA)
