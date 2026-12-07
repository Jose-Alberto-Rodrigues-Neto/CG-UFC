// =============================================================================
// Testes da F4: leitura de PPM, amostragem bilinear com repeticao, mapeamentos
// planar e esferico, modulacao de ka/kd e materiais nomeados no SceneLoader.
// =============================================================================
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

#include "Material.h"
#include "Matrix4.h"
#include "SceneLoader.h"
#include "Texture.h"

namespace fs = std::filesystem;
static int falhas = 0, total = 0;

static void check(bool ok, const std::string& nome)
{
    ++total;
    if (!ok) ++falhas;
    std::printf("[%s] %s\n", ok ? " ok " : "FALHA", nome.c_str());
}
static bool nearC(const Color& a, const Color& b, float tol = 1e-4f)
{
    bool ok = std::fabs(a.r - b.r) <= tol && std::fabs(a.g - b.g) <= tol && std::fabs(a.b - b.b) <= tol;
    if (!ok) std::printf("        obtido (%.4f, %.4f, %.4f)\n", a.r, a.g, a.b);
    return ok;
}
static bool nearF(float a, float b, float tol = 1e-4f)
{
    bool ok = std::fabs(a - b) <= tol;
    if (!ok) std::printf("        obtido %.6f, esperado %.6f\n", a, b);
    return ok;
}

int main()
{
    const Color R(1, 0, 0), G(0, 1, 0), B(0, 0, 1), W(1, 1, 1);
    // linha de cima: vermelho, verde; linha de baixo: azul, branco
    Texture t(2, 2, {R, G, B, W});

    // --------------------------- amostragem ---------------------------
    check(nearC(t.sample(0.25f, 0.75f), R), "centro do texel de cima/esquerda (u=.25, v=.75) = vermelho");
    check(nearC(t.sample(0.75f, 0.25f), W), "centro do texel de baixo/direita (u=.75, v=.25) = branco");
    check(nearC(t.sample(0.50f, 0.75f), Color(0.5f, 0.5f, 0)), "meio entre vermelho e verde = (0.5, 0.5, 0)");
    check(nearC(t.sample(0.50f, 0.50f), Color(0.5f, 0.5f, 0.5f)), "centro da imagem = media dos 4 = (0.5, 0.5, 0.5)");
    check(nearC(t.sample(1.25f, 0.75f), R) && nearC(t.sample(-0.75f, 0.75f), R), "repeticao: u=1.25 e u=-0.75 = vermelho");

    // --------------------------- leitura de PPM ---------------------------
    fs::path dir = fs::temp_directory_path();
    {
        std::ofstream o(dir / "cg_t_p3.ppm");
        o << "P3\n# comentario\n2 1\n255\n255 0 0   0 0 255\n";
    }
    {
        std::ofstream o(dir / "cg_t_p6.ppm", std::ios::binary);
        o << "P6\n2 1\n255\n";
        const unsigned char px[6] = {0, 255, 0, 51, 102, 153};
        o.write(reinterpret_cast<const char*>(px), 6);
    }
    {
        std::ofstream o(dir / "cg_t_ruim.ppm");
        o << "P5\n1 1\n255\n0";
    }
    Texture p3 = Texture::fromPPM((dir / "cg_t_p3.ppm").string());
    check(p3.width() == 2 && p3.height() == 1 && nearC(p3.texel(0, 0), R) && nearC(p3.texel(1, 0), B), "PPM P3 com comentario");
    Texture p6 = Texture::fromPPM((dir / "cg_t_p6.ppm").string());
    check(nearC(p6.texel(0, 0), G) && nearC(p6.texel(1, 0), Color(0.2f, 0.4f, 0.6f)), "PPM P6 (51,102,153)/255 = (0.2,0.4,0.6)");
    {
        bool lancou = false;
        try { Texture::fromPPM((dir / "cg_t_ruim.ppm").string()); } catch (const std::exception&) { lancou = true; }
        check(lancou, "PPM P5 (cinza) e recusado");
    }

    // --------------------------- mapeamentos ---------------------------
    {
        TextureMapping m;
        m.kind = TextureMapping::Planar;
        m.origin = {10, 0, 10}; m.U = {1, 0, 0}; m.V = {0, 0, 1}; m.sizeU = 20; m.sizeV = 20;
        float u, v;
        m.uv({15, 5, 30}, u, v);     // (5, 5, 20) -> u = 5/20, v = 20/20
        check(nearF(u, 0.25f) && nearF(v, 1.0f), "planar: (15,5,30) -> (0.25, 1.0)");
    }
    {
        TextureMapping m;
        m.kind = TextureMapping::Spherical;
        m.center = {5, 5, 5};
        float u, v;
        m.uv({6, 5, 5}, u, v);
        check(nearF(u, 0.5f) && nearF(v, 0.5f), "esferico: +x -> (0.5, 0.5)");
        m.uv({5, 5, 6}, u, v);
        check(nearF(u, 0.75f) && nearF(v, 0.5f), "esferico: +z -> (0.75, 0.5)");
        m.uv({5, 6, 5}, u, v);
        check(nearF(v, 1.0f), "esferico: polo +y -> v = 1");
    }

    // --------------------------- material ---------------------------
    {
        Material m(Color(0.2f, 0.2f, 0.2f), Color(0.5f, 1, 1), Color(1, 1, 1), 10);
        check(nearC(m.kdAt({0, 0, 0}), Color(0.5f, 1, 1)), "sem textura: kdAt = kd");
        m.texture = std::make_shared<Texture>(Texture(1, 1, {R}));
        check(nearC(m.kdAt({0, 0, 0}), Color(0.5f, 0, 0)) && nearC(m.kaAt({0, 0, 0}), Color(0.2f, 0, 0)),
              "com textura vermelha: kd*(1,0,0) e ka*(1,0,0)");
    }

    // --------------------------- SceneLoader ---------------------------
    {
        std::ofstream o(dir / "cg_t_cena.txt");
        o << "eye 10 10 50\nat 10 10 10\nup 10 20 50\n"
             "material pedra  0.5 0.5 0.5  1 1 1  0 0 0  1\n"
             "texture pedra cg_t_p6.ppm planar  0 0 0  1 0 0  0 1 0  2 2\n"
             "sphere 10 10 10 2  use pedra\n"
             "sphere 20 10 10 2  0.1 0.1 0.1  0.2 0.2 0.2  0 0 0  1\n";
    }
    Scene s = SceneLoader::loadFromFile((dir / "cg_t_cena.txt").string());
    HitRecord h1, h2;
    bool a1 = s.objects.size() == 2 && s.objects[0]->intersect(Ray({10, 10, 50}, {0, 0, -1}), 1e-4f, 1e30f, h1);
    bool a2 = s.objects.size() == 2 && s.objects[1]->intersect(Ray({20, 10, 50}, {0, 0, -1}), 1e-4f, 1e30f, h2);
    check(a1 && h1.material->texture != nullptr, "loader: 'use pedra' traz a textura");
    check(a2 && h2.material->texture == nullptr && nearC(h2.material->kd, Color(0.2f, 0.2f, 0.2f)),
          "loader: formato numerico antigo continua valendo");
    {
        std::ofstream o(dir / "cg_t_cena2.txt");
        o << "sphere 10 10 10 2  use inexistente\n";
    }
    {
        bool lancou = false;
        try { SceneLoader::loadFromFile((dir / "cg_t_cena2.txt").string()); } catch (const std::exception&) { lancou = true; }
        check(lancou, "loader: material nao declarado e recusado");
    }
    for (auto n : {"cg_t_p3.ppm", "cg_t_p6.ppm", "cg_t_ruim.ppm", "cg_t_cena.txt", "cg_t_cena2.txt"})
        fs::remove(dir / n);

    // --------------------------- mapeamento acompanha a transformacao ---------------------------
    {
        // esferico em (5,5,5); gira 90 graus em z pelo centro: o polo (+y) vai para -x
        TextureMapping m;
        m.kind = TextureMapping::Spherical;
        m.center = {5, 5, 5};
        m.transform(Matrix4::rotationAbout('z', 90, {5, 5, 5}));
        float u, v;
        m.uv({4, 5, 5}, u, v);
        check(nearF(v, 1.0f, 1e-3f), "esferico girado 90 em z: polo agora em -x (v = 1)");
        // o antigo +x (u = 0.5, v = 0.5) foi para +y
        m.uv({5, 6, 5}, u, v);
        check(nearF(u, 0.5f, 1e-3f) && nearF(v, 0.5f, 1e-3f), "esferico girado: antigo +x agora em +y (u = v = 0.5)");
        // translacao leva o centro junto
        m.transform(Matrix4::translation({10, 0, 0}));
        m.uv({14, 5, 5}, u, v);
        check(nearF(v, 1.0f, 1e-3f), "esferico transladado: centro acompanha");
    }
    {
        // planar com ladrilho de 10; escala 2 -> ladrilho de 20
        TextureMapping m;
        m.kind = TextureMapping::Planar;
        m.origin = {0, 0, 0}; m.U = {1, 0, 0}; m.V = {0, 1, 0}; m.sizeU = 10; m.sizeV = 10;
        m.transform(Matrix4::scaleAbout(2, 2, 2, {0, 0, 0}));
        float u, v;
        m.uv({10, 5, 0}, u, v);
        check(nearF(u, 0.5f) && nearF(v, 0.25f), "planar escalado 2x: (10,5) -> (0.5, 0.25)");
    }
    {
        // padrao (pole +y, ref +x) da o mesmo resultado da formula antiga
        TextureMapping m;
        m.kind = TextureMapping::Spherical;
        float u, v;
        m.uv({0.3f, -0.4f, 0.8660254f}, u, v);
        const float uAntigo = 0.5f + std::atan2(0.8660254f, 0.3f) / (2 * 3.14159265f);
        const float vAntigo = 0.5f + std::asin(-0.4f / std::sqrt(0.09f + 0.16f + 0.75f)) / 3.14159265f;
        check(nearF(u, uAntigo) && nearF(v, vAntigo), "esferico padrao = formula da F4");
    }

    std::printf("\n%d/%d verificacoes ok\n", total - falhas, total);
    return falhas == 0 ? 0 : 1;
}
