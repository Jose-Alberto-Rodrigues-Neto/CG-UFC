// =============================================================================
// Testes numericos das intersecoes (F2): cada caso tem resposta calculada a
// mao no comentario. Saida: uma linha por verificacao; codigo de saida 1 se
// alguma falhar.
// =============================================================================
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

#include "Cone.h"
#include "Cylinder.h"
#include "Mesh.h"
#include "OctantCheck.h"
#include "Plane.h"
#include "Sphere.h"

static int falhas = 0, total = 0;

static void check(bool ok, const std::string& nome)
{
    ++total;
    if (!ok) ++falhas;
    std::printf("[%s] %s\n", ok ? " ok " : "FALHA", nome.c_str());
}

static bool near(float a, float b, float tol = 1e-3f) { return std::fabs(a - b) <= tol; }
static bool nearV(const Vector3& a, const Vector3& b, float tol = 1e-3f)
{
    return near(a.x, b.x, tol) && near(a.y, b.y, tol) && near(a.z, b.z, tol);
}

static bool hitT(const Object& o, const Ray& r, float t, const Vector3& n, const std::string& nome)
{
    HitRecord h;
    bool acertou = o.intersect(r, 1e-4f, 1e30f, h);
    bool ok = acertou && near(h.t, t) && nearV(h.normal, n);
    if (!ok && acertou)
        std::printf("        obtido t=%.6f n=(%.4f, %.4f, %.4f)\n", h.t, h.normal.x, h.normal.y, h.normal.z);
    check(ok, nome);
    return ok;
}

static void miss(const Object& o, const Ray& r, const std::string& nome)
{
    HitRecord h;
    bool acertou = o.intersect(r, 1e-4f, 1e30f, h);
    if (acertou) std::printf("        obtido t=%.6f\n", h.t);
    check(!acertou, nome);
}

int main()
{
    const Material m(Color(1, 0, 0), Color(1, 0, 0), Color(1, 1, 1), 10);

    // ---------------------------------------------------------------------
    // Cilindro: base (10,0,10), eixo +y, R = 2, H = 5
    // ---------------------------------------------------------------------
    Cylinder cil(Vector3(10, 0, 10), Vector3(0, 1, 0), 2, 5, true, m);
    Cylinder cilAberto(Vector3(10, 0, 10), Vector3(0, 1, 0), 2, 5, false, m);
    // Raio de (10,2,0) em +z: lateral em z = 10 - 2 = 8 -> t = 8, n = -z
    hitT(cil, Ray(Vector3(10, 2, 0), Vector3(0, 0, 1)), 8, Vector3(0, 0, -1), "cilindro: lateral, t=8");
    // Raio de (10,10,10) em -y: tampa de cima y = 5 -> t = 5, n = +y
    hitT(cil, Ray(Vector3(10, 10, 10), Vector3(0, -1, 0)), 5, Vector3(0, 1, 0), "cilindro: tampa superior, t=5");
    // Mesmo raio sem tampas: desce pelo eixo e nunca toca a lateral
    miss(cilAberto, Ray(Vector3(10, 10, 10), Vector3(0, -1, 0)), "cilindro aberto: raio no eixo nao acerta");
    // Raio em y = 6 (acima de H): erra
    miss(cil, Ray(Vector3(10, 6, 0), Vector3(0, 0, 1)), "cilindro: acima da altura, erra");
    // Cilindro aberto visto por dentro: de (10,1,10) em +x acerta x = 12, t = 2,
    // normal virada para o raio (-x)
    hitT(cilAberto, Ray(Vector3(10, 1, 10), Vector3(1, 0, 0)), 2, Vector3(-1, 0, 0), "cilindro aberto: por dentro, t=2");
    // Eixo arbitrario d = (1,1,0)/sqrt2, base (5,5,5), R = 1, H = 10.
    // Ponto do eixo a s = 4: (5+2.828427, 5+2.828427, 5) = (7.828427, 7.828427, 5).
    // Raio de (7.828427, 7.828427, 20) em -z: perpendicular ao eixo, passa pelo
    // eixo -> t = 15 - 1 = 14, n = +z
    Cylinder cilInc(Vector3(5, 5, 5), Vector3(1, 1, 0), 1, 10, true, m);
    hitT(cilInc, Ray(Vector3(7.828427f, 7.828427f, 20), Vector3(0, 0, -1)), 14, Vector3(0, 0, 1), "cilindro inclinado: t=14");

    // ---------------------------------------------------------------------
    // Cone: base (10,0,10), eixo +y, R = 3, H = 6, vertice (10,6,10)
    // cos^2 = 36/45 = 0.8; raio a altura h: 3(6-h)/6
    // ---------------------------------------------------------------------
    Cone cone(Vector3(10, 0, 10), Vector3(0, 1, 0), 3, 6, true, m);
    Cone coneAberto(Vector3(10, 0, 10), Vector3(0, 1, 0), 3, 6, false, m);
    // Raio de (10,3,0) em +z: a h = 3 o raio e 1.5 -> z = 8.5, t = 8.5.
    // Normal: 0.8*(P-V) - ((P-V).d)d, P-V = (0,-3,-1.5) -> (0,0.6,-1.2) -> (0,0.4472,-0.8944)
    hitT(cone, Ray(Vector3(10, 3, 0), Vector3(0, 0, 1)), 8.5f, Vector3(0, 0.447214f, -0.894427f), "cone: lateral, t=8.5");
    // Raio de (10,-5,10) em +y: base em y = 0 -> t = 5, n = -y
    hitT(cone, Ray(Vector3(10, -5, 10), Vector3(0, 1, 0)), 5, Vector3(0, -1, 0), "cone: base, t=5");
    // Sem base, raio de (11,-5,10) em +y: lateral por dentro onde raio = 1 -> h = 4, t = 9
    {
        HitRecord h;
        bool ok = coneAberto.intersect(Ray(Vector3(11, -5, 10), Vector3(0, 1, 0)), 1e-4f, 1e30f, h) && near(h.t, 9);
        check(ok, "cone aberto: por dentro, t=9");
    }
    // Raio acima do vertice, em y = 7 (cone "sombra" deve ser descartado): erra
    miss(cone, Ray(Vector3(10, 7, 0), Vector3(0, 0, 1)), "cone: acima do vertice, erra");
    // Raio rasante paralelo a geratriz (a = 0): de (13,0,10)+(-0.5,1,0)k? Usamos a
    // direcao da geratriz u = (-3,6,0)/|.| partindo de (13.0,-0.0001,12): passa ao lado,
    // nao deve gerar NaN; so exigimos que nao "acerte" com t invalido.
    {
        HitRecord h;
        bool acertou = cone.intersect(Ray(Vector3(13, -1, 12), Vector3(-3, 6, 0)), 1e-4f, 1e30f, h);
        check(!acertou || std::isfinite(h.t), "cone: raio paralelo a geratriz sem NaN");
    }

    // ---------------------------------------------------------------------
    // Malha: caixa de (1,1,1) a (3,3,3)
    // ---------------------------------------------------------------------
    Mesh caixa = Mesh::box(Vector3(1, 1, 1), Vector3(3, 3, 3), m);
    hitT(caixa, Ray(Vector3(2, 2, 10), Vector3(0, 0, -1)), 7, Vector3(0, 0, 1), "caixa: face z=3, t=7");
    hitT(caixa, Ray(Vector3(0, 2, 2), Vector3(1, 0, 0)), 1, Vector3(-1, 0, 0), "caixa: face x=1, t=1");
    // Pela diagonal de uma face (aresta entre dois triangulos): sem fresta
    hitT(caixa, Ray(Vector3(2, 2, -5), Vector3(0, 0, 1)), 6, Vector3(0, 0, -1), "caixa: diagonal da face z=1, t=6");
    miss(caixa, Ray(Vector3(5, 5, 10), Vector3(0, 0, -1)), "caixa: fora, erra");
    // Normais geometricas (antes de virar para o raio) apontam para fora:
    {
        bool fora = true;
        const Vector3 centro(2, 2, 2);
        for (const auto& f : caixa.faces())
        {
            const Vector3& a = caixa.vertices()[f[0]];
            const Vector3& b = caixa.vertices()[f[1]];
            const Vector3& c = caixa.vertices()[f[2]];
            Vector3 n = (b - a).cross(c - a);
            if (n.dot(a - centro) <= 0) fora = false;
        }
        check(fora, "caixa: 12 triangulos com normal para fora");
    }

    // OBJ: quadrado (4 vertices, 1 face quadrilatera com "i/t/n") -> 2 triangulos
    {
        auto tmp = std::filesystem::temp_directory_path() / "cg_teste_quad.obj";
        {
            std::ofstream o(tmp);
            o << "# quadrado\nv 1 1 5\nv 4 1 5\nv 4 4 5\nv 1 4 5\nvt 0 0\nf 1/1/1 2/1/1 3/1/1 4/1/1\n";
        }
        Mesh q = Mesh::fromOBJ(tmp.string(), m);
        check(q.faces().size() == 2 && q.vertices().size() == 4, "OBJ: quadrilatero vira 2 triangulos");
        hitT(q, Ray(Vector3(3, 3, 10), Vector3(0, 0, -1)), 5, Vector3(0, 0, 1), "OBJ: quadrado em z=5, t=5");
        std::filesystem::remove(tmp);
    }

    // ---------------------------------------------------------------------
    // Caixas envolventes e primeiro octante
    // ---------------------------------------------------------------------
    {
        Vector3 mn, mx;
        cil.bounds(mn, mx);
        check(nearV(mn, Vector3(8, 0, 8)) && nearV(mx, Vector3(12, 5, 12)), "cilindro: caixa (8,0,8)-(12,5,12)");
        cone.bounds(mn, mx);
        check(nearV(mn, Vector3(7, 0, 7)) && nearV(mx, Vector3(13, 6, 13)), "cone: caixa (7,0,7)-(13,6,13)");
        // Eixo (1,1,0)/sqrt2, R = 1: extensao em x e y = sqrt(1-0.5) = 0.7071, em z = 1
        cilInc.bounds(mn, mx);
        check(nearV(mn, Vector3(5 - 0.707107f, 5 - 0.707107f, 4)) &&
              nearV(mx, Vector3(5 + 7.071068f + 0.707107f, 5 + 7.071068f + 0.707107f, 6)),
              "cilindro inclinado: caixa exata dos discos");
    }
    {
        Scene ok;
        ok.objects.push_back(std::make_shared<Sphere>(Vector3(10, 10, 10), 5, m));
        ok.objects.push_back(std::make_shared<Mesh>(Mesh::box(Vector3(1, 1, 1), Vector3(3, 3, 3), m)));
        check(checkFirstOctant(ok).empty(), "octante: esfera e caixa positivas passam");

        Scene ruim;
        ruim.objects.push_back(std::make_shared<Sphere>(Vector3(5, 5, 5), 6, m));            // x min = -1
        ruim.objects.push_back(std::make_shared<Cylinder>(cil));                              // y min = 0
        ruim.objects.push_back(std::make_shared<Plane>(Vector3(0, 1, 0), Vector3(0, 1, 0), m)); // ilimitado
        auto p = checkFirstOctant(ruim);
        for (const auto& s : p) std::printf("        %s\n", s.c_str());
        check(p.size() == 3, "octante: esfera negativa, cilindro em y=0 e plano sao acusados");
    }

    std::printf("\n%d/%d verificacoes ok\n", total - falhas, total);
    return falhas == 0 ? 0 : 1;
}
