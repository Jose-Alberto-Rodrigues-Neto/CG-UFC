# Equipe de CG
- JOSÉ ALBERTO RODRIGUES NETO - 547872
- PEDRO HENRIQUE DE OLIVEIRA GOMES - 557790
- PEDRO VINICIUS COELHO BELEM - 538867

# Trabalho final: museu de ciência e astronomia

![Museu de ciência e astronomia](docs/imagens/f8-museu.png)

Ray casting com esfera, cilindro, cone e malhas, transformações (inclusive
quatérnios, cisalhamento e espelho), luzes pontual, spot, direcional e ambiente com
sombra, câmera Eye/At/Up com `d` e janela, projeções perspectiva, ortográfica e
oblíqua, pick e interface gráfica (Dear ImGui).

```bash
cmake -B build && cmake --build build
./build/apps/trabalho_final scenes/trabalho-final/f8-museu.txt
ctest --test-dir build
```

Instalação das dependências, opções, testes, onde está cada requisito e o formato da
cena: **[TRABALHO_FINAL.md](TRABALHO_FINAL.md)**.

# Estrutura do projeto

```
CMakeLists.txt
cmake/            flags de aviso do compilador
src/              biblioteca cg_core (um módulo por pasta) e janela cg_viewer
  math/           vetores, pontos, ângulos, matrizes, transformações, quatérnios
  image/          cor, imagem, leitura e escrita de PPM
  material/       material de Phong, textura e mapeamentos
  geometry/       esfera, plano, cilindro, cone, malha de triângulos
  lighting/       luz pontual, spot e direcional
  camera/         frame look-at, janela e projeções
  scene/          objetos da cena e verificação do primeiro octante
  render/         ray casting, Phong, sombra e pick
  io/             leitura do arquivo de cena
  viewer/         janela interativa (GLFW + Dear ImGui)
apps/             programa trabalho_final
examples/         tarefas 1 a 3 da disciplina
tests/            testes por módulo (CTest)
scenes/           arquivos de cena
external/imgui/   Dear ImGui 1.92.9 (MIT)
```

Mapa dos módulos e decisões de projeto: **[docs/ARQUITETURA.md](docs/ARQUITETURA.md)**.

# Tarefas anteriores

As tarefas 1 a 3 estão em `examples/`, refeitas sobre a biblioteca, e geram as mesmas
imagens de antes. Cada uma salva `TarefaN-Output/canvas.ppm` (relativo à pasta de onde é
executada) e mostra a imagem numa janela (`--no-window` só salva; `--out` muda o arquivo):

```bash
./build/examples/tarefa1   # esfera pintada (acerta ou não acerta)
./build/examples/tarefa2   # esfera iluminada por uma fonte pontual (Phong)
./build/examples/tarefa3   # esfera e dois planos, luz ambiente e sombra
```

## O modelo de Phong

Para cada ponto visível:

```
I = ka Ia + ke + soma, para cada luz que chega ao ponto, de [ kd Il (n·l) + ks Il (r·v)^m ]

r = 2 (n·l) n − l
```

`ka`, `kd`, `ks`, `m` (brilho) e `ke` (emissão) vêm do material, `Ia` da luz ambiente e
`Il` de cada fonte; `n` é a normal, `l` aponta para a fonte e `v` para o observador. Uma
fonte não contribui quando está desligada, fora do cone do spot, atrás da superfície
(`n·l ≤ 0`) ou bloqueada por outro objeto (sombra). Implementação: `src/render/PhongShader.cpp`.
