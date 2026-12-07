# Trabalho final de Computação Gráfica: museu de ciência e astronomia

Ray casting em CPU (C++20), organizado como uma biblioteca (`cg_core`) com um módulo por
responsabilidade; a arquitetura está em [docs/ARQUITETURA.md](docs/ARQUITETURA.md). A cena é a
sala de exposição de um museu de ciência: cada primitiva compõe um objeto real e cada
fonte de luz tem uma luminária e um papel na composição.

![Vista principal do museu](docs/imagens/f8-museu.png)

*Vista principal (`scenes/trabalho-final/f8-museu.txt`), 500 × 500, antialiasing 3 × 3.*

## Sumário

1. [Como compilar](#como-compilar)
2. [Como rodar](#como-rodar)
3. [Testes](#testes)
4. [Onde está cada requisito](#onde-está-cada-requisito)
5. [A cena](#a-cena)
6. [Formato do arquivo de cena](#formato-do-arquivo-de-cena)
7. [Convenções e decisões](#convenções-e-decisões)
8. [Organização do código](#organização-do-código)
9. [Todas as vistas](#todas-as-vistas)

## Como compilar

Dependências: compilador C++20, CMake 3.20+, GLFW e OpenGL. O Dear
ImGui 1.92.9 (licença MIT) já está no repositório, em `external/imgui/`. OpenMP é
opcional: se o CMake encontrar, a renderização usa todos os núcleos.

**Windows (MSYS2, ambiente UCRT64)**, que é onde o projeto foi compilado e testado:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake \
  mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-glfw mingw-w64-ucrt-x86_64-libgomp
cmake -B build -G Ninja
cmake --build build
```

Sem o pacote `libgomp` o projeto compila igual, mas sem paralelismo (o CMake não
acha OpenMP e o `#pragma omp` é ignorado). Para rodar os `.exe` fora do terminal do
MSYS2, `C:\msys64\ucrt64\bin` precisa estar no `PATH` (DLLs do GLFW e do gcc).

**Linux e macOS**: `sudo apt install libglfw3-dev` ou `brew install glfw`. O código não usa
nada específico do Windows, mas **não foi compilado nesses sistemas** (no macOS, o Apple
Clang precisa suportar C++20). Sem GLFW, o CMake compila só a biblioteca e os testes.

## Como rodar

```bash
./build/apps/trabalho_final scenes/trabalho-final/f8-museu.txt
```

Sem argumento, abre `f8-museu.txt`. O programa carrega a cena, confere o primeiro octante, renderiza, salva a imagem em
`TrabalhoFinal-Output/<nome-da-cena>.ppm` e abre a janela interativa.

| Opção | Efeito |
| --- | --- |
| `--out arquivo.ppm` | salva a imagem em outro lugar |
| `--no-window` | só salva a imagem, sem abrir a janela |
| `--click col lin` | faz um pick automático nesse pixel ao abrir a janela |
| `--screenshot arquivo.ppm` | salva a janela inteira (imagem e painéis) e fecha |

As duas últimas servem para testar a janela sem usuário.

### Janela interativa

![Janela interativa](docs/imagens/janela-interativa.png)

- **Clique na imagem** faz o pick: mostra o objeto (nome, tipo, índice), o pixel, `t`,
  o ponto e a normal, e marca o ponto com um círculo vermelho.
- **Câmera**: Eye, At, Up (ponto), `d`, janela `xmin xmax ymin ymax`, botões de zoom
  in (janela × 0,8) e zoom out (× 1,25), projeção perspectiva, ortográfica ou oblíqua
  (com atalhos para cavaleira e cabinet).
- **Luzes**: cor da luz ambiente e liga/desliga cada fonte.
- **Seleção**: edita `ka`, `kd`, `ks` e o brilho do objeto escolhido; translada, gira
  (em x, y ou z, com pivô no centro do objeto) e aplica escala uniforme.
- **Antialiasing**: desligado durante a interação (cerca de 0,6 s por quadro no museu);
  ligado, usa o `samples` da cena (cerca de 5 s no museu).
- **Save image (PPM)** em `TrabalhoFinal-Output/interactive.ppm`. `ESC` fecha.

Os textos da janela e do terminal estão em inglês, como o código.

A janela foi testada por captura automática (`--click` e `--screenshot`): o pick e a
imagem exibida foram conferidos (idêntica ao PPM salvo). Os botões e campos dos
painéis não foram exercitados com mouse por teste automático.

## Testes

Um programa de teste por módulo, todos registrados no CTest. Cada um imprime uma linha
por verificação, com os valores esperados calculados à mão nos comentários, e sai com
código 1 se algo falhar.

| Programa | Verificações | O que cobre |
| --- | ---: | --- |
| `geometry_test` | 25 | cilindro, cone e malha (t e normal), OBJ, caixas envolventes, primeiro octante |
| `transforms_test` | 46 | translação, rotações, escala, cisalhamento, espelho, quatérnio = mudança de base |
| `texture_test` | 22 | PPM, amostragem bilinear, mapeamentos, textura acompanhando transformações |
| `lighting_test` | 20 | pontual com atenuação, spot, direcional, sombra, emissão, `noshadow`, luz desligada |
| `projection_test` | 10 | raios em perspectiva, ortográfica, oblíqua; plano de corte |
| `pick_test` | 8 | objeto escolhido, nome, ponto, material editável |
| `scene_loader_test` | 5 | erros do arquivo de cena com `arquivo:linha` |
| `tarefaN_matches_reference` | 3 | as tarefas 1 a 3 geram as mesmas imagens de `TarefaN-Output/` |

```bash
ctest --test-dir build --output-on-failure
```

Além disso, os pontos de fuga foram medidos nas imagens renderizadas (retas ajustadas
às arestas de um cubo e intersectadas): o erro em relação à fórmula
`VP = d (u·i, u·j) / (−u·k)` ficou em no máximo 2,5 pixels.

## Onde está cada requisito

Tudo abaixo está na própria cena do museu (`scenes/trabalho-final/museu/base.txt`),
exceto quando indicado.

| Requisito | Onde |
| --- | --- |
| 1.1 Coerência temática | museu de ciência e astronomia |
| 1.2 Primeiro octante | `findObjectsOutsideFirstOctant` (`src/scene/FirstOctantCheck.cpp`) confere ao carregar: "First octant: ok (76 objects)" |
| 1.3.1 Esfera, cilindro, cone, malha | globo e planetas; colunas, foguete, tripé; coifa, tubeira e cúpulas; caixas, aletas e OBJ (`TriangleMesh`) |
| 1.3.2 Materiais | 24 materiais nomeados (madeira, gesso, mármore, latão, tintas, vidro, planetas...) |
| 1.3.3 Textura | assoalho de madeira, globo, Terra do planetário, carta celeste |
| 1.4.1 Translação | pernas traseiras do banco |
| 1.4.2 Rotação em x, y ou z | órbitas dos planetas (y), anéis de Saturno (x), aletas (y) |
| 1.4.2 Eixo arbitrário | globo inclinado 23,44° por **quatérnio**; telescópio apontado para a claraboia por **mudança de sistema de coordenadas** |
| 1.4.3 Escala | Lua = esfera da Terra em escala 0,273 (razão real dos diâmetros) |
| 1.4.4 Cisalhamento | aletas do foguete |
| 1.4.5 Espelho em plano arbitrário | colunas, aletas e pernas do banco |
| 1.5.1 Luz pontual | lâmpada-Sol do planetário |
| 1.5.2 Spot | luminárias nos trilhos, uma por peça |
| 1.5.3 Direcional | luz do dia pela claraboia |
| 1.5.4 Ambiente | `ambient 0.20 0.20 0.22` |
| 2.1 e 2.2 Câmera (Eye, At, Up, d, janela) | tokens `eye`, `at`, `up`, `d`, `window` em todas as vistas |
| 3.1.1 Zoom in e out | `f8-zoom-in.txt`, `f8-zoom-out.txt` (e botões na janela) |
| 3.1.2 1, 2 e 3 pontos de fuga | `f8-1-ponto-de-fuga.txt`, `f8-2-pontos-de-fuga.txt`, `f8-3-pontos-de-fuga.txt` |
| 3.2 Ortográfica | `f8-ortografica.txt` (elevação 640 × 340) |
| 3.3 Oblíqua | `f8-obliqua-cavaleira.txt`, `f8-obliqua-cabinet.txt` |
| 4 Sombra | todas as fontes (`RayCaster::isOccluded`, `src/render/RayCaster.cpp`) |
| 5.1 Pick | clique na janela (`pickObject`, `src/render/Renderer.cpp`) |
| 5.2 Interface gráfica | painéis Dear ImGui (`src/viewer/panels/`) |
| 6 Imagem ≥ 500 × 500 | `f8-museu` em 500 × 500 |

## A cena

Sala de 400 × 320 unidades (x de 10 a 410, z de 10 a 330), piso em y = 5, teto em y = 205
com uma claraboia no meio.

| Peça | Composição | Transformações |
| --- | --- | --- |
| Globo terrestre de mesa | esfera com mapa (`globo.ppm`), base e haste de latão, eixo polar | eixo inclinado 23,44° por quatérnio; o mapa gira junto |
| Foguete | corpo e faixa (cilindros), coifa e tubeira (cones), escotilha (esfera), aletas (malhas), plataforma | aletas cisalhadas e copiadas por espelho e rotação de −90° em y |
| Telescópio | tubo, anel e ocular (cilindros), cabeça (esfera), tripé (cilindros) | tubo criado deitado e girado 51,25° por mudança de base |
| Planetário mecânico | mesa, haste, lâmpada-Sol, braços e planetas, anéis de Saturno, Lua | órbitas em y, anéis em x, Lua em escala |
| Arquitetura | piso, paredes, rodapés, teto com claraboia, colunas clássicas (base, fuste, capitel), trilhos | coluna direita = espelho da esquerda |
| Carta celeste e banco | quadro com textura; assento e quatro pernas | pernas transladadas e espelhadas |

**Iluminação**: a claraboia é a luz direcional (o teto só a deixa entrar pela
abertura, e ela desenha uma mancha de sol no assoalho); cada spot fica dentro de uma
cúpula cônica presa a um trilho e apontada para uma peça; a lâmpada-Sol do planetário
é a luz pontual (com atenuação, age só perto da mesa, e ilumina o lado "dia" dos
planetas); luz ambiente baixa.

As texturas são geradas por `tools/gerar_texturas.py` (só biblioteca padrão do
Python, resultado determinístico). O mapa do globo é **estilizado**: os continentes
são procedurais, não representam a Terra real.

## Formato do arquivo de cena

Texto livre separado por espaços; `#` comenta até o fim da linha. Erros saem com o
arquivo e a linha (por exemplo, `cena.txt:4: sphere: radius must be positive`). Cada palavra-chave
é uma diretiva registrada numa tabela (`src/io/directives/`).

**Câmera e imagem**

| Token | Parâmetros |
| --- | --- |
| `eye`, `at`, `up` | `x y z` (o `up` é um **ponto**: `v_up = up − eye`) |
| `d` | distância focal; nas projeções paralelas, plano de corte anterior |
| `window` | `xmin xmax ymin ymax` |
| `projection` | `perspective`, `orthographic` ou `oblique beta alpha` |
| `resolution` | `largura altura` |
| `samples` | `N`: N × N raios por pixel (antialiasing), de 1 a 8 |
| `epsilon` | tolerância de interseção/sombra (use `1e-2` com coordenadas da ordem de 100) |

**Objetos** (o material é `ka(3) kd(3) ks(3) brilho` ou `use nome`)

| Token | Parâmetros |
| --- | --- |
| `sphere` | `centro(3) raio material` |
| `plane` | `ponto(3) normal(3) material` (ilimitado: não passa no teste de octante) |
| `cylinder`, `cone` | `base(3) eixo(3) R H tampa(0/1) material` |
| `box` | `min(3) max(3) material` (malha de 12 triângulos) |
| `mesh` | `arquivo.obj material` (OBJ simples: `v` e `f`) |
| `name` | nome do último objeto (aparece no pick) |
| `noshadow` | o último objeto não bloqueia raios de sombra |

**Transformações** (aplicadas ao último objeto, na ordem do arquivo)

| Token | Parâmetros |
| --- | --- |
| `translate` | `tx ty tz` |
| `scale` | `sx sy sz ponto_fixo(3)` |
| `rotate` | `x\|y\|z graus pivo(3)` |
| `rotate_axis` | `graus P1(3) P2(3) quat\|base` |
| `shear` | `xy\|xz\|yz direcao graus pivo(3)` (ex.: `xy x`: x' = x + tg(γ)·y) |
| `mirror` | `ponto_do_plano(3) normal(3)` |

Esfera, cilindro e cone aceitam só semelhanças (rotação, translação, espelho, escala
uniforme); cisalhamento ou escala não uniforme neles dá erro. Malhas aceitam qualquer
transformação afim.

**Materiais, texturas e luzes**

| Token | Parâmetros |
| --- | --- |
| `material` | `nome ka(3) kd(3) ks(3) brilho` |
| `texture` | `nome arquivo.ppm planar O(3) U(3) V(3) tamU tamV` ou `nome arquivo.ppm spherical C(3)` |
| `emission` | `nome r g b` |
| `light` | `posicao(3) I(3)` (pontual) |
| `spotlight` | `posicao(3) eixo(3) abertura_graus expoente I(3)` |
| `dirlight` | `direcao_da_luz(3) I(3)` |
| `attenuation` | `a b c`: 1/(a + b·d + c·d²) na última pontual ou spot |
| `include` | `outro_arquivo.txt` (caminho relativo ao arquivo atual) |

`texture` e `emission` valem para os objetos declarados **depois** delas.

## Convenções e decisões

- **Câmera** (slides, cap. 5.3.3): `k = (Eye − At)/‖Eye − At‖`, `i = v_up × k`
  normalizado, `j = k × i`; a janela fica em `z_c = −d`.
- **Spot** (cap. 6.2.4): `I = I₀ (cos φ)^e` para φ ≤ abertura e 0 fora; no slide, `l`
  é o eixo do spot e `s` a direção da fonte ao ponto.
- **Phong** com `r = 2(n·l)n − l`; fontes com `n·l ≤ 0` não contribuem.
- **Oblíqua**: direção `D = (−L cos α, −L sen α, −1)` em coordenadas de câmera,
  `L = 1/tg β`; o plano que passa por At não se desloca, de modo que a cena continua
  centrada ao trocar de projeção.
- **Plano de corte nas projeções paralelas**: o raio começa em `z_c = −d` (como o
  `near` do `glOrtho`, cap. 5.8).
- **Textura** (os slides não definem): a cor da imagem multiplica `ka` e `kd`;
  mapeamentos planar e esférico em coordenadas do mundo, transformados junto com o
  objeto.
- **Tolerância**: o `1e-4` da base gera "shadow acne" com coordenadas da ordem de 100
  (medido: 292 pontos escuros numa esfera); as cenas usam `epsilon 1e-2`.
- As tarefas 1 a 3 foram refeitas sobre a biblioteca, em `examples/`, e geram as mesmas
  imagens de antes (conferido pelo CTest). O programa antigo da base (`raytracer`, com a
  câmera por campo de visão e a classe `Janela`) foi removido: o `trabalho_final` o substitui.

## Organização do código

| Caminho | Conteúdo |
| --- | --- |
| `src/math`, `image`, `material`, `geometry`, `lighting`, `camera`, `scene`, `render`, `io` | biblioteca `cg_core` (um módulo por pasta) |
| `src/viewer` | janela interativa (`cg_viewer`) |
| `apps/trabalho_final` | programa `trabalho_final` |
| `examples/tarefa1..3` | tarefas anteriores da disciplina |
| `tests/` | testes por módulo (CTest) |
| `scenes/trabalho-final/` | cenas (`f1` a `f6`: etapas; `f8-*`: museu) |
| `scenes/trabalho-final/museu/base.txt` | conteúdo do museu |
| `tools/gerar_texturas.py` | gerador das texturas |
| `external/imgui/` | Dear ImGui 1.92.9 (MIT), sem alterações |
| `TrabalhoFinal-Output/` | imagens PPM geradas |

Detalhes de cada módulo e das decisões de projeto: [docs/ARQUITETURA.md](docs/ARQUITETURA.md).

## Todas as vistas

| | | |
| --- | --- | --- |
| ![zoom in](docs/imagens/f8-zoom-in.png) zoom in | ![zoom out](docs/imagens/f8-zoom-out.png) zoom out | ![1 ponto de fuga](docs/imagens/f8-1-ponto-de-fuga.png) 1 ponto de fuga |
| ![2 pontos de fuga](docs/imagens/f8-2-pontos-de-fuga.png) 2 pontos de fuga | ![3 pontos de fuga](docs/imagens/f8-3-pontos-de-fuga.png) 3 pontos de fuga | ![cavaleira](docs/imagens/f8-obliqua-cavaleira.png) oblíqua cavaleira |
| ![cabinet](docs/imagens/f8-obliqua-cabinet.png) oblíqua cabinet | | |

![Elevação ortográfica](docs/imagens/f8-ortografica.png)

*Elevação ortográfica de frente (640 × 340).*
