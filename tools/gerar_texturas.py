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


def ruido_periodico(rnd, nx, ny):
    """Ruído de valor suave, periódico em x (longitude): devolve f(x, y) em [0, 1]."""
    grade = [[rnd.random() for _ in range(nx)] for _ in range(ny + 1)]

    def suave(t):
        return t * t * (3 - 2 * t)

    def f(x, y):                       # x em [0, nx), y em [0, ny]
        x0, y0 = int(x) % nx, min(int(y), ny - 1)
        x1, y1 = (x0 + 1) % nx, y0 + 1
        tx, ty = suave(x - int(x)), suave(y - int(y))
        a = grade[y0][x0] * (1 - tx) + grade[y0][x1] * tx
        b = grade[y1][x0] * (1 - tx) + grade[y1][x1] * tx
        return a * (1 - ty) + b * ty
    return f


def globo():
    """Mapa equiretangular ESTILIZADO (continentes procedurais, não a Terra real)."""
    rnd = random.Random(23_44)
    w, h = 512, 256
    # (função de ruído, peso, células em x, células em y)
    oitavas = [(ruido_periodico(rnd, nx, ny), peso, nx, ny)
               for nx, ny, peso in ((8, 4, 1.0), (16, 8, 0.5), (32, 16, 0.25))]

    def pixel(x, y):
        lat = 90.0 - (y + 0.5) / h * 180.0
        lon = (x + 0.5) / w * 360.0 - 180.0
        n = sum(peso * f(x / w * nx, y / h * ny) for f, peso, nx, ny in oitavas) / 1.75
        if abs(lat) > 68:                                   # calotas polares
            return (235, 240, 245)
        if n > 0.50:                                        # terra
            k = (n - 0.50) / 0.50
            seco = max(0.0, 1 - abs(abs(lat) - 25) / 12)    # faixas "desérticas" perto de 25 graus
            cor = (70 + 60 * k + 90 * seco, 120 + 30 * k + 40 * seco, 60 + 10 * k + 20 * seco)
        else:                                               # oceano, mais escuro no fundo
            k = n / 0.50
            cor = (20 + 30 * k, 60 + 60 * k, 120 + 70 * k)
        perto = lambda a, passo: abs((a + passo / 2) % passo - passo / 2) < 0.7
        if perto(lon, 30) or perto(lat, 30):                # grade do globo didático
            cor = tuple(c * 0.65 + 255 * 0.35 for c in cor)
        return cor
    salvar("globo.ppm", w, h, pixel)


def carta_celeste():
    """Carta celeste 320x200: fundo azul-noite, estrelas, linhas de constelações
    inventadas e moldura dourada."""
    rnd = random.Random(1609)
    w, h = 320, 200
    moldura = 9
    estrelas = [(rnd.uniform(14, w - 14), rnd.uniform(14, h - 14), rnd.choice([0.8, 1.0, 1.3, 1.9]),
                 rnd.uniform(0.55, 1.0)) for _ in range(230)]
    # constelações: cadeias curtas entre estrelas brilhantes VIZINHAS
    brilhantes = sorted(estrelas, key=lambda e: -e[2] * e[3])[:45]
    usadas, linhas = set(), []
    for ancora in brilhantes[:7]:
        atual = ancora
        usadas.add(atual)
        for _ in range(4):
            vizinhas = [e for e in brilhantes if e not in usadas
                        and 12 < math.hypot(e[0] - atual[0], e[1] - atual[1]) < 55]
            if not vizinhas:
                break
            prox = min(vizinhas, key=lambda e: math.hypot(e[0] - atual[0], e[1] - atual[1]))
            linhas.append((atual, prox))
            usadas.add(prox)
            atual = prox

    def dist_seg(px, py, a, b):
        ax, ay, bx, by = a[0], a[1], b[0], b[1]
        vx, vy = bx - ax, by - ay
        t = max(0.0, min(1.0, ((px - ax) * vx + (py - ay) * vy) / (vx * vx + vy * vy)))
        return math.hypot(px - ax - t * vx, py - ay - t * vy)

    def pixel(x, y):
        if x < moldura or y < moldura or x >= w - moldura or y >= h - moldura:
            return (175, 135, 55)                               # moldura dourada
        cor = [12 + 10 * y / h, 18 + 12 * y / h, 48 + 20 * y / h]
        if any(dist_seg(x, y, a, b) < 0.6 for a, b in linhas):
            cor = [90, 120, 170]
        for (sx, sy, r, b) in estrelas:
            d = math.hypot(x - sx, y - sy)
            if d < r:
                k = b * (1 - d / r)
                cor = [c * (1 - k) + 250 * k for c in cor]
        return cor
    salvar("carta-celeste.ppm", w, h, pixel)


def madeira():
    """Assoalho 256x256: tábuas de 32 px com emendas desencontradas e veios."""
    rnd = random.Random(777)
    w = h = 256
    tabua = 32
    tons = [rnd.uniform(-14, 14) for _ in range(h // tabua * 4)]
    emendas = [rnd.randrange(0, w) for _ in range(h // tabua)]
    veio = ruido_periodico(rnd, 64, 16)

    def pixel(x, y):
        fileira = y // tabua
        xr = (x + emendas[fileira]) % w
        peca = fileira * 4 + xr // (w // 2) * 2 + (1 if xr % (w // 2) > w // 4 else 0)
        if y % tabua == 0 or xr % (w // 2) == 0:
            return (60, 38, 22)                                  # junta entre tábuas
        v = veio(x / w * 64, (y % tabua) / tabua * 3 + fileira * 3.0)
        listras = 0.5 + 0.5 * math.sin((y % tabua) * 0.9 + v * 6.0)
        base = 132 + tons[peca % len(tons)] + 22 * listras
        return (base, base * 0.68, base * 0.42)
    salvar("madeira.ppm", w, h, pixel)


if __name__ == "__main__":
    ladrilho()
    grade()
    quadro()
    globo()
    carta_celeste()
    madeira()
