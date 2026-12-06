// =============================================================================
// Testes do pick (F7): carrega uma cena com nomes, clica em pixels conhecidos
// e confere objeto, nome e ponto; edita o material pelo ponteiro do objeto.
// =============================================================================
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

#include "Renderer.h"
#include "SceneLoader.h"

namespace fs = std::filesystem;
static int falhas = 0, total = 0;

static void check(bool ok, const std::string& nome)
{
    ++total;
    if (!ok) ++falhas;
    std::printf("[%s] %s\n", ok ? " ok " : "FALHA", nome.c_str());
}

int main()
{
    // Camera em z = 300 olhando -z; janela +-60, d = 100, 500 x 500 (0.24 por pixel).
    // Esfera "frente" em (100,100,150) r 10 esconde a esfera "fundo" (100,100,100)
    // no centro; caixa "lateral" a direita: x de 130 a 150 -> na janela x de
    // 100*(30..50)/(300-110) ... basta acertar o pixel do centro dela.
    fs::path cena = fs::temp_directory_path() / "cg_pick.txt";
    {
        std::ofstream o(cena);
        o << "eye 100 100 300\nat 100 100 100\nup 100 200 300\nd 100\nwindow -60 60 -60 60\n"
             "sphere 100 100 100 20  0.1 0.1 0.1  0.5 0.5 0.5  0 0 0 1\nname fundo\n"
             "sphere 100 100 150 10  0.1 0.1 0.1  0.5 0.5 0.5  0 0 0 1\nname frente\n"
             "box 140 90 90  160 110 110  0.1 0.1 0.1  0.5 0.5 0.5  0 0 0 1\nname lateral\n";
    }
    Scene s = SceneLoader::loadFromFile(cena.string());
    fs::remove(cena);
    Renderer r;
    r.setEpsilon(1e-2f);

    // centro da imagem (pixel 249/250): esfera da frente, t = 300 - 150 - 10 = 140
    auto p = r.pick(s, 250, 250, 500, 500);
    check(p.hit && p.index == 1 && s.objects[p.index]->name == "frente", "centro: acerta a esfera da frente (indice 1)");
    check(p.hit && std::fabs(p.record.point.z - 160) < 0.05f, "centro: ponto na frente da esfera (z ~ 160)");

    // um pouco fora da esfera da frente (raio aparente 100*10/150 = 6.7 na janela
    // = 28 px) mas dentro da do fundo (100*20/200 = 10 -> 42 px): pixel 250+35
    auto p2 = r.pick(s, 285, 250, 500, 500);
    check(p2.hit && p2.index == 0 && s.objects[p2.index]->name == "fundo", "35 px a direita: acerta a esfera do fundo");

    // caixa lateral: centro (150,100,90) a profundidade 210 -> x_janela = 100*50/210 = 23.8
    // -> coluna 249.5 + 23.8/0.24 = 348.7
    auto p3 = r.pick(s, 349, 250, 500, 500);
    check(p3.hit && s.objects[p3.index]->name == "lateral" && std::string(s.objects[p3.index]->typeName()) == "malha",
          "coluna 349: acerta a caixa (malha) 'lateral'");

    auto p4 = r.pick(s, 5, 5, 500, 500);
    check(!p4.hit && p4.index == -1, "canto: nao acerta nada");
    auto p5 = r.pick(s, -1, 600, 500, 500);
    check(!p5.hit, "pixel fora da imagem: nao acerta nada");

    // material editavel pelo ponteiro do objeto escolhido
    Material* m = s.objects[p.index]->materialPtr();
    check(m != nullptr, "objeto escolhido expoe o material");
    if (m) m->kd = Color(1, 0, 0);
    auto p6 = r.pick(s, 250, 250, 500, 500);
    check(p6.hit && std::fabs(p6.record.material->kd.r - 1) < 1e-6f && p6.record.material->kd.g == 0,
          "edicao do material aparece no proximo pick");

    std::printf("\n%d/%d verificacoes ok\n", total - falhas, total);
    return falhas == 0 ? 0 : 1;
}
