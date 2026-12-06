"""Gera as texturas PPM (P6) usadas nas cenas do trabalho final.

Uso (da raiz do projeto):  python tools/gerar_texturas.py
Só usa a biblioteca padrão. Resultado determinístico (semente fixa).

- ladrilho.ppm (256x256): 4x4 ladrilhos de pedra com rejunte e ruído leve.
- grade.ppm    (512x256): mapa equiretangular com meridianos a cada 30 graus e
  paralelos a cada 30 graus; hemisfério norte azul, sul verde, meridiano 0
  vermelho. Serve para conferir o mapeamento esférico.
- quadro.ppm   (320x200): pintura abstrata (céu, sol, colinas) com moldura,
  para o quadro da galeria.
"""
import math
import os
import random

DEST = os.path.join(os.path.dirname(__file__), "..", "scenes", "trabalho-final", "texturas")


def salvar(nome, w, h, pixel):
    os.makedirs(DEST, exist_ok=True)
    dados = bytearray()
    for y in range(h):
        for x in range(w):
            r, g, b = pixel(x, y)
            dados += bytes((max(0, min(255, int(r))), max(0, min(255, int(g))), max(0, min(255, int(b)))))
    with open(os.path.join(DEST, nome), "wb") as f:
        f.write(b"P6\n%d %d\n255\n" % (w, h))
        f.write(dados)
    print("gerado", os.path.normpath(os.path.join(DEST, nome)))


def ladrilho():
    rnd = random.Random(538867)
    w = h = 256
    lado = 64                    # 4 x 4 ladrilhos
    rejunte = 4
    tons = {(i, j): rnd.uniform(-18, 18) for i in range(4) for j in range(4)}
    ruido = [[rnd.uniform(-10, 10) for _ in range(w)] for _ in range(h)]

    def pixel(x, y):
        i, j = x // lado, y // lado
        lx, ly = x % lado, y % lado
        if lx < rejunte or ly < rejunte:
            return (70 + ruido[y][x] * 0.5,) * 3        # rejunte escuro
        base = 182 + tons[(i, j)] + ruido[y][x]
        return (base, base * 0.93, base * 0.84)         # pedra bege
    salvar("ladrilho.ppm", w, h, pixel)


def grade():
    w, h = 512, 256

    def pixel(x, y):
        lon = (x + 0.5) / w * 360.0 - 180.0             # u = 0.5 + lon/360
        lat = 90.0 - (y + 0.5) / h * 180.0              # linha 0 = topo = +90
        perto = lambda a, passo: abs((a + passo / 2) % passo - passo / 2) < 1.6
        if abs(lon) < 2.5:
            return (220, 30, 30)                         # meridiano 0 (u = 0.5)
        if perto(lon, 30) or perto(lat, 30):
            return (240, 240, 240)
        return (40, 90, 200) if lat > 0 else (40, 160, 70)
    salvar("grade.ppm", w, h, pixel)


def quadro():
    """Quadro abstrato 320x200: ceu em degrade, sol, duas colinas e moldura."""
    w, h = 320, 200
    moldura = 10

    def pixel(x, y):
        if x < moldura or y < moldura or x >= w - moldura or y >= h - moldura:
            return (110, 75, 35)                          # moldura de madeira
        t = y / h
        cor = (40 + 200 * t, 60 + 110 * t, 140 - 40 * t)  # ceu: azul -> laranja
        if (x - 215) ** 2 + (y - 95) ** 2 < 32 ** 2:
            cor = (250, 210, 90)                          # sol
        colina1 = 140 + 22 * math.sin(x / 38.0)
        colina2 = 160 + 14 * math.sin(x / 23.0 + 1.3)
        if y > colina1:
            cor = (60, 110, 70)
        if y > colina2:
            cor = (35, 75, 50)
        return cor
    salvar("quadro.ppm", w, h, pixel)


if __name__ == "__main__":
    ladrilho()
    grade()
    quadro()
