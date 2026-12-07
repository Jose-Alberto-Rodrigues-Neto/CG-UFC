# Arquitetura do ray caster

O código é uma biblioteca (`cg_core`), uma janela (`cg_viewer`) e programas finos que as
usam. Cada pasta de `src/` é um módulo com uma responsabilidade; as dependências vão só
de cima para baixo na tabela.

| Módulo | Responsabilidade | Principais tipos |
| --- | --- | --- |
| `src/math` | álgebra afim | `Vec3<T>` e `Point3<T>` (tipos distintos), `Degrees`, `Axis`, `Matrix4`, `cg::transform::*`, `Quaternion`, `Ray`, `Interval`, `Aabb`, `solveQuadraticHalfB` |
| `src/image` | cor e imagem | `Color`, `Image`, `ppm::read` / `ppm::write` (único leitor e escritor de PPM) |
| `src/material` | aparência | `Material` (ka, kd, ks, brilho, ke), `Texture`, `TextureMapping` (`std::variant` de planar e esférico) |
| `src/geometry` | geometria pura | `Shape` (interface), `Sphere`, `Plane`, `Cylinder`, `Cone`, `TriangleMesh`, `mesh::makeBox`, `mesh::readObj` |
| `src/lighting` | fontes de luz | `Light` (interface), `PositionalLight` (com atenuação), `PointLight`, `SpotLight`, `DirectionalLight` |
| `src/camera` | geração de raios | `CameraFrame` (look-at), `ViewWindow` (d e janela), `Projection` (`std::variant` de perspectiva, ortográfica e oblíqua), `Camera` |
| `src/scene` | o que é renderizado | `SceneObject` (forma + material + nome + sombra), `Scene`, `RenderSettings`, verificador do primeiro octante |
| `src/render` | ray casting | `RayCaster` (interseção mais próxima e oclusão), `shadePhong`, `renderImage`, `pickObject` |
| `src/io` | arquivo de cena | `TokenReader` (erros com `arquivo:linha`), `SceneParser` (tabela de diretivas), diretivas agrupadas por assunto em `io/directives/` |
| `src/viewer` | janela interativa | wrappers RAII de GLFW e ImGui (`platform/`), `ViewerSession` (estado e lógica, sem ImGui), `CameraEditor`, um arquivo por painel (`panels/`), `ImageView`, `WindowCapture`, `showImage` |
| `apps/trabalho_final` | programa do trabalho | linha de comando (`CommandLine`) e `main` |
| `examples/` | tarefas 1 a 3 da disciplina | refeitas sobre `cg_core`, com as mesmas imagens |
| `tests/` | um programa de teste por módulo | registrados no CTest |

## Decisões de projeto

- **Ponto e vetor são tipos diferentes.** `Point3 − Point3 = Vec3` e `Point3 + Vec3 = Point3`;
  somar dois pontos não compila. `Matrix4::transform` aplica a translação a pontos e não a
  vetores, escolhida pelo tipo do argumento; normais usam `transformNormal` (inversa
  transposta).
- **Ângulos têm unidade no tipo.** Arquivos de cena e interface falam em graus; a conversão
  para radianos é sempre explícita (`Degrees::radians<T>()`).
- **Forma não conhece aparência.** `Shape` só sabe interceptar raios, dar a caixa envolvente
  e se transformar; material, nome e sombra ficam em `SceneObject`, que transforma forma e
  mapeamento de textura juntos, num lugar só.
- **Interseção sem parâmetro de saída.** `Shape::intersect(ray, interval)` devolve
  `std::optional<SurfaceHit>`.
- **Projeção como variante.** Cada projeção é um tipo; `Camera::rayThroughWindow` faz
  `std::visit`, sem `switch` nem enum de estado.
- **Parser por tabela.** Cada diretiva do arquivo de cena é uma função curta registrada pelo
  nome; o laço do parser só lê a palavra-chave e despacha. Erros de construtores (raio
  negativo, eixo nulo) saem com o arquivo e a linha da diretiva.
- **Interface separada da lógica.** `ViewerSession` guarda estado e regras (renderizar de novo,
  pick, transformar o selecionado) sem chamar ImGui; os painéis só desenham e chamam a sessão.
  GLFW, janela e contexto ImGui são objetos RAII: nada vaza se algo lançar exceção.
- **Constantes com nome.** Tolerâncias numéricas ficam junto do código que protegem, com nome
  e comentário (`kParallelCosine`, `kSingularDeterminant`...); medidas da interface ficam em
  `viewer/ViewerLayout.h`.
- **Precisão.** Cilindro, cone e malha calculam a interseção em `double` (com coordenadas da
  ordem de 100, `float` perde dígitos no discriminante); o resto usa `float`.

## Regressão

O refactor não mudou nenhuma imagem: as 22 cenas de `scenes/trabalho-final/` geram PPMs
idênticos byte a byte aos de `TrabalhoFinal-Output/`, e os exemplos geram os mesmos
`TarefaN-Output/canvas.ppm` (conferido também pelo CTest).
