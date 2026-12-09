#!/usr/bin/env python3
"""
oled_preview.py — gera PNGs ilustrativos da OLED (128x64) do alarme,
reproduzindo o layout de desenhar() no .ino (mesmas posições em pixels).
Fonte aproximada (Consolas/DejaVu Mono), não é a fonte 5x7 da Adafruit GFX.

Uso: python tools/oled_preview.py [pasta_saida]   (padrão: docs/prints)
"""
import os
import sys
from PIL import Image, ImageDraw, ImageFont

ESCALA = 4
K = 2  # desenha em 256x128 para os glifos ficarem legíveis
FONTES = ["C:/Windows/Fonts/consola.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"]


def fonte(px):
    for f in FONTES:
        if os.path.isfile(f):
            return ImageFont.truetype(f, px)
    return ImageFont.load_default()


def tela(wifi, tg, estado, linha3, rodape, barra=None):
    img = Image.new("1", (128 * K, 64 * K), 0)
    d = ImageDraw.Draw(img)
    d.fontmode = "1"
    p, g = fonte(9 * K), fonte(16 * K)
    d.text((0, -1 * K), wifi, font=p, fill=1)
    d.text((64 * K, -1 * K), tg, font=p, fill=1)
    d.text((0, 11 * K), estado, font=g, fill=1)
    d.text((0, 31 * K), linha3, font=p, fill=1)
    if barra:  # (mV, limiar mV) -> barra do LDR com a marca do limiar
        mv, lim = barra
        d.rectangle((0, 42 * K, 127 * K, 47 * K + 1), outline=1)
        d.rectangle((0, 42 * K, int(mv * 128 / 3300) * K, 47 * K + 1), fill=1)
        x = int(lim * 128 / 3300) * K
        d.rectangle((x, 40 * K, x + K - 1, 49 * K), fill=0)
        d.line((x - 2, 39 * K, x - 2, 50 * K), fill=1)
        d.line((x + K + 1, 39 * K, x + K + 1, 50 * K), fill=1)
    d.text((0, 53 * K), rodape, font=p, fill=1)
    grande = img.convert("RGB").resize((128 * ESCALA, 64 * ESCALA), Image.NEAREST)
    px = grande.load()
    for y in range(grande.height):
        for x in range(grande.width):
            px[x, y] = (120, 200, 255) if px[x, y][0] else (8, 10, 18)
    moldura = Image.new("RGB", (grande.width + 32, grande.height + 32), (30, 30, 30))
    moldura.paste(grande, (16, 16))
    return moldura


TELAS = {
    "oled_desarmado.png": ("WiFi ok", "TG -", "DESARMADO", "LDR 2710 mV", "ARMAR p/ ativar", None),
    "oled_saida.png": ("WiFi ok", "TG -", "SAIDA", "Armando em 7s", "Senha p/ desarmar", None),
    "oled_armado.png": ("WiFi ok", "TG ok", "ARMADO", "LDR 2695 mV", "Senha: **", (2695, 1762)),
    "oled_disparado.png": ("WiFi ok", "TG fila 1", "DISPARADO", "Sirene: 114s  #1", "Senha p/ desarmar", None),
}

if __name__ == "__main__":
    saida = sys.argv[1] if len(sys.argv) > 1 else "docs/prints"
    os.makedirs(saida, exist_ok=True)
    for nome, args in TELAS.items():
        tela(*args).save(os.path.join(saida, nome))
        print(os.path.join(saida, nome))
