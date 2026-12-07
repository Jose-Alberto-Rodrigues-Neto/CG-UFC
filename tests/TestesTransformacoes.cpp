// =============================================================================
// Testes numericos das transformacoes (F3). Valores esperados calculados a
// mao nos comentarios. Codigo de saida 1 se alguma verificacao falhar.
// =============================================================================
#include <cmath>
#include <cstdio>
#include <string>

#include "Cone.h"
#include "Cylinder.h"
#include "Matrix4.h"
#include "Mesh.h"
#include "Quaternion.h"
#include "Sphere.h"

static int falhas = 0, total = 0;

static void check(bool ok, const std::string& nome)
{
    ++total;
    if (!ok) ++falhas;
    std::printf("[%s] %s\n", ok ? " ok " : "FALHA", nome.c_str());
}

static bool nearV(const Vector3& a, const Vector3& b, float tol = 1e-4f)
{
    return std::fabs(a.x - b.x) <= tol && std::fabs(a.y - b.y) <= tol && std::fabs(a.z - b.z) <= tol;
}

static void ponto(const Matrix4& M, const Vector3& p, const Vector3& esperado, const std::string& nome)
{
    Vector3 r = M.transformPoint(p);
    bool ok = nearV(r, esperado);
    if (!ok) std::printf("        obtido (%.6f, %.6f, %.6f)\n", r.x, r.y, r.z);
    check(ok, nome);
}

static bool matrizesIguais(const Matrix4& A, const Matrix4& B, double tol = 1e-9)
{
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            if (std::fabs(A.m[i][j] - B.m[i][j]) > tol) return false;
    return true;
}

static float tHit(const Object& o, const Ray& r, Vector3* n = nullptr)
{
    HitRecord h;
    if (!o.intersect(r, 1e-4f, 1e30f, h)) return -1.f;
    if (n) *n = h.normal;
    return h.t;
}

int main()
{
    // ------------------------- translacao -------------------------
    ponto(Matrix4::translation({1, 2, 3}), {4, 5, 6}, {5, 7, 9}, "translacao: (4,5,6) + (1,2,3) = (5,7,9)");
    check(nearV(Matrix4::translation({1, 2, 3}).transformVector({4, 5, 6}), {4, 5, 6}), "translacao: vetor (w=0) nao muda");

    // ------------------------- rotacoes basicas -------------------------
    ponto(Matrix4::rotationZ(90), {1, 0, 0}, {0, 1, 0}, "Rz(90): x -> y");
    ponto(Matrix4::rotationX(90), {0, 1, 0}, {0, 0, 1}, "Rx(90): y -> z");
    ponto(Matrix4::rotationY(90), {0, 0, 1}, {1, 0, 0}, "Ry(90): z -> x");
    ponto(Matrix4::rotationAbout('z', 90, {10, 10, 0}), {11, 10, 0}, {10, 11, 0}, "Rz(90) com pivo (10,10,0)");
    ponto(Matrix4::rotationAbout('z', 90, {10, 10, 0}), {10, 10, 5}, {10, 10, 5}, "Rz com pivo: ponto do eixo fica parado");

    // ------------------------- escala -------------------------
    ponto(Matrix4::scaleAbout(2, 3, 4, {1, 1, 1}), {2, 2, 2}, {3, 4, 5}, "escala (2,3,4) com ponto fixo (1,1,1)");
    ponto(Matrix4::scaleAbout(2, 3, 4, {1, 1, 1}), {1, 1, 1}, {1, 1, 1}, "escala: ponto fixo nao se move");

    // ------------------------- cisalhamento (x' = x + tg(gama) y etc.) -------------------------
    ponto(Matrix4::shear("xy", 'x', 45, {0, 0, 0}), {0, 2, 0}, {2, 2, 0}, "shear xy/x 45: x += y");
    ponto(Matrix4::shear("xy", 'y', 45, {0, 0, 0}), {3, 0, 0}, {3, 3, 0}, "shear xy/y 45: y += x");
    ponto(Matrix4::shear("xz", 'z', 30, {0, 0, 0}), {2, 0, 0}, {2, 0, 1.154701f}, "shear xz/z 30: z += tg30*x");
    ponto(Matrix4::shear("yz", 'y', 45, {0, 0, 0}), {0, 0, 4}, {0, 4, 4}, "shear yz/y 45: y += z");
    ponto(Matrix4::shear("xy", 'x', 45, {0, 1, 0}), {0, 3, 0}, {2, 3, 0}, "shear com pivo (0,1,0): x += (y-1)");
    {
        bool lancou = false;
        try { Matrix4::shear("xy", 'z', 10, {0, 0, 0}); } catch (const std::exception&) { lancou = true; }
        check(lancou, "shear: direcao fora do plano e recusada");
    }

    // ------------------------- espelho -------------------------
    ponto(Matrix4::mirror({0, 0, 5}, {0, 0, 1}), {1, 2, 8}, {1, 2, 2}, "espelho no plano z=5");
    ponto(Matrix4::mirror({0, 0, 0}, {1, -1, 0}), {3, 1, 0}, {1, 3, 0}, "espelho no plano x=y");
    // plano x - y = 2 (passa por (2,0,0)): (5,1,0) -> (3,3,0)
    ponto(Matrix4::mirror({2, 0, 0}, {1, -1, 0}), {5, 1, 0}, {3, 3, 0}, "espelho no plano x-y=2");
    {
        Matrix4 S = Matrix4::mirror({2, 0, 0}, {1, -1, 0});
        check(matrizesIguais(S * S, Matrix4()), "espelho aplicado duas vezes = identidade");
        check(std::fabs(S.det3() + 1.0) < 1e-12, "espelho: det = -1");
    }

    // ------------------------- quaternios -------------------------
    {
        Quaternion q = Quaternion::fromAxisAngle({0, 0, 1}, 90);
        check(std::fabs(q.norm() - 1.0) < 1e-12, "quaternio unitario");
        check(nearV(q.rotate({1, 0, 0}), {0, 1, 0}), "q v q*: 90 graus em z leva x em y");
        check(matrizesIguais(q.toMatrix(), Matrix4::rotationZ(90)), "matriz do quaternio = Rz(90)");
        // 120 graus em torno de (1,1,1) permuta os eixos: x -> y -> z -> x
        Quaternion q3 = Quaternion::fromAxisAngle({1, 1, 1}, 120);
        check(nearV(q3.rotate({1, 0, 0}), {0, 1, 0}) && nearV(q3.rotate({0, 1, 0}), {0, 0, 1}),
              "q v q*: 120 graus em (1,1,1) permuta x->y->z");
    }

    // ------------------------- eixo arbitrario: quaternio x mudanca de base -------------------------
    {
        const Vector3 p1(1, 2, 3), p2(4, 6, 8);
        Matrix4 Mq = Quaternion::rotationAxis(p1, p2, 37);
        Matrix4 Mb = Matrix4::rotationAxisChangeOfBasis(p1, p2, 37);
        check(matrizesIguais(Mq, Mb), "eixo arbitrario: quaternio e mudanca de base dao a mesma matriz");
        ponto(Mb, {7, 10, 13}, {7, 10, 13}, "eixo arbitrario: ponto do eixo (P1 + 2(P2-P1)) fica parado");
        // distancia ao eixo preservada
        auto dist = [&](const Vector3& p) {
            Vector3 d = (p2 - p1).normalized(), w = p - p1;
            return (w - d * w.dot(d)).length();
        };
        Vector3 x(10, -3, 5);
        check(std::fabs(dist(x) - dist(Mb.transformPoint(x))) < 1e-4f, "eixo arbitrario: distancia ao eixo preservada");
        // eixo paralelo a x usa o outro vetor auxiliar: deve coincidir com Rx
        check(matrizesIguais(Matrix4::rotationAxisChangeOfBasis({0, 0, 0}, {1, 0, 0}, 90), Matrix4::rotationX(90)),
              "mudanca de base com eixo x = Rx(90)");
    }

    // ------------------------- inversa e semelhanca -------------------------
    {
        Matrix4 M = Matrix4::translation({3, -2, 7}) * Matrix4::shear("xz", 'x', 30, {1, 1, 1}) * Matrix4::rotationY(25);
        check(matrizesIguais(M * M.inverseAffine(), Matrix4(), 1e-12), "M * M^-1 = I (com cisalhamento)");
        double s = 0;
        check(Matrix4::scaleAbout(2, 2, 2, {0, 0, 0}).isSimilarity(s) && std::fabs(s - 2) < 1e-12, "escala uniforme 2: semelhanca, s=2");
        check(!Matrix4::shear("xy", 'x', 20, {0, 0, 0}).isSimilarity(s), "cisalhamento nao e semelhanca");
        check(!Matrix4::scale(1, 2, 1).isSimilarity(s), "escala nao uniforme nao e semelhanca");
        check(Matrix4::mirror({0, 0, 0}, {1, 2, 3}).isSimilarity(s) && std::fabs(s - 1) < 1e-12, "espelho e semelhanca, s=1");
    }

    // ------------------------- transformacoes aplicadas aos objetos -------------------------
    const Material m(Color(1, 0, 0), Color(1, 0, 0), Color(1, 1, 1), 10);
    {
        Sphere e({10, 10, 10}, 2, m);
        e.transform(Matrix4::translation({5, 0, 0}));        // centro (15,10,10)
        check(std::fabs(tHit(e, Ray({15, 10, 0}, {0, 0, 1})) - 8) < 1e-3f, "esfera transladada: t=8");
        e.transform(Matrix4::scaleAbout(2, 2, 2, {15, 10, 10})); // raio 4
        check(std::fabs(tHit(e, Ray({15, 10, 0}, {0, 0, 1})) - 6) < 1e-3f, "esfera escalada (r=4): t=6");
        bool lancou = false;
        try { e.transform(Matrix4::shear("xy", 'x', 20, {0, 0, 0})); } catch (const std::exception&) { lancou = true; }
        check(lancou, "esfera: cisalhamento recusado");
    }
    {
        // eixo +y girado 90 graus em z (pivo na base) vira -x: cilindro de x=5 a x=10
        Cylinder c({10, 10, 10}, {0, 1, 0}, 1, 5, true, m);
        c.transform(Matrix4::rotationAbout('z', 90, {10, 10, 10}));
        Vector3 n;
        float t = tHit(c, Ray({7, 10, 0}, {0, 0, 1}), &n);
        check(std::fabs(t - 9) < 1e-3f && nearV(n, {0, 0, -1}), "cilindro girado (eixo -x): lateral t=9");
        check(tHit(c, Ray({11, 10, 0}, {0, 0, 1})) < 0, "cilindro girado: x=11 fica fora");
    }
    {
        // cone base (10,0,10), eixo +y, R=3, H=6, espelhado no plano y=20:
        // base (10,40,10), eixo -y, vertice (10,34,10). A y=37 (h=3) o raio e 1.5
        Cone k({10, 0, 10}, {0, 1, 0}, 3, 6, true, m);
        k.transform(Matrix4::mirror({0, 20, 0}, {0, 1, 0}));
        check(std::fabs(tHit(k, Ray({10, 37, 0}, {0, 0, 1})) - 8.5f) < 1e-3f, "cone espelhado em y=20: t=8.5");
    }
    {
        // caixa (0,0,0)-(2,2,2) com shear xy/x 45: na altura y, x vai de y a 2+y
        Mesh b = Mesh::box({0, 0, 0}, {2, 2, 2}, m);
        b.transform(Matrix4::shear("xy", 'x', 45, {0, 0, 0}));
        check(std::fabs(tHit(b, Ray({3.2f, 1.5f, 10}, {0, 0, -1})) - 8) < 1e-3f, "caixa cisalhada: em y=1.5, x=3.2 acerta (t=8)");
        check(tHit(b, Ray({3.2f, 0.5f, 10}, {0, 0, -1})) < 0, "caixa cisalhada: em y=0.5, x=3.2 erra");
        Vector3 mn, mx;
        b.bounds(mn, mx);
        check(nearV(mx, {4, 2, 2}), "caixa cisalhada: caixa envolvente atualizada (max x = 4)");
    }

    std::printf("\n%d/%d verificacoes ok\n", total - falhas, total);
    return falhas == 0 ? 0 : 1;
}
