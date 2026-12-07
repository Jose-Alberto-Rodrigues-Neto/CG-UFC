// =============================================================================
// Testes da F6: raios primarios em perspectiva, ortografica e obliqua.
// Camera: eye (0,0,10), at (0,0,0), up (0,1,10) -> i=(1,0,0), j=(0,1,0),
// k=(0,0,1). Janela [-1,1]x[-1,1], imagem 2x2: centros dos pixels em +-0.5.
// =============================================================================
#include <cmath>
#include <cstdio>
#include <string>

#include "Camera.h"

static int falhas = 0, total = 0;

static void check(bool ok, const std::string& nome)
{
    ++total;
    if (!ok) ++falhas;
    std::printf("[%s] %s\n", ok ? " ok " : "FALHA", nome.c_str());
}
static bool nearV(const Vector3& a, const Vector3& b, float tol = 1e-5f)
{
    bool ok = std::fabs(a.x - b.x) <= tol && std::fabs(a.y - b.y) <= tol && std::fabs(a.z - b.z) <= tol;
    if (!ok) std::printf("        obtido (%.6f, %.6f, %.6f), esperado (%.6f, %.6f, %.6f)\n", a.x, a.y, a.z, b.x, b.y, b.z);
    return ok;
}

int main()
{
    const float d = 2;
    Camera c({0, 0, 10}, {0, 0, 0}, {0, 1, 10}, d, -1, 1, -1, 1);

    // pixel (col 1, lin 0) = canto superior direito: (x, y) = (0.5, 0.5)
    Ray rp = c.primaryRay(1, 0, 2, 2);
    check(nearV(rp.origin, {0, 0, 10}) && nearV(rp.direction, Vector3(0.5f, 0.5f, -2).normalized()),
          "perspectiva: origem no olho, direcao (0.5, 0.5, -d)");

    c.setOrthographic();
    Ray ro = c.primaryRay(1, 0, 2, 2);
    Ray ro2 = c.primaryRay(0, 1, 2, 2);
    // nas paralelas o raio comeca no plano de corte z_c = -d (z = 10 - 2 = 8)
    check(nearV(ro.origin, {0.5f, 0.5f, 8}) && nearV(ro.direction, {0, 0, -1}),
          "ortografica: origem (0.5, 0.5, 8) no plano de corte d, direcao -k");
    check(nearV(ro2.origin, {-0.5f, -0.5f, 8}) && nearV(ro2.direction, ro.direction),
          "ortografica: todos os raios paralelos");

    // cavaleira (beta = 45, L = 1) com alpha = 0: D = (-1, 0, -1).
    // Referencia: plano por At (z = 0, p0 = 10). O raio do pixel (0.5, 0.5)
    // passa por (0.5, 0.5, 0) e comeca no plano de corte z = 8: (0.5 + 8, 0.5, 8).
    c.setOblique(45, 0);
    Ray rq = c.primaryRay(1, 0, 2, 2);
    check(nearV(rq.origin, {8.5f, 0.5f, 8}, 1e-4f) && nearV(rq.direction, Vector3(-1, 0, -1).normalized()),
          "obliqua cavaleira (alpha=0): D = (-1, 0, -1), origem (8.5, 0.5, 8)");
    {
        Vector3 P0 = rq.at(std::sqrt(2.f) * 8);    // desce 8 em z: plano de At
        Vector3 P4 = rq.at(std::sqrt(2.f) * 12);   // 4 mais fundo
        check(nearV(P0, {0.5f, 0.5f, 0}, 1e-4f), "obliqua: plano de At nao se desloca");
        check(std::fabs(P4.z + 4) < 1e-4f && std::fabs((0.5f - P4.x) - 4) < 1e-4f,
              "obliqua cavaleira: 4 mais fundo que At -> deslocamento 4 na imagem");
    }
    // cabinet: tg(beta) = 2 -> L = 1/2; alpha = 90 -> D = (0, -0.5, -1)
    c.setOblique(std::atan(2.f) * 180 / 3.14159265f, 90);
    check(nearV(c.obliqueDirection(), {0, -0.5f, -1}, 1e-5f), "obliqua cabinet (alpha=90): D = (0, -0.5, -1)");
    {
        bool lancou = false;
        try { c.setOblique(90, 0); } catch (const std::exception&) { lancou = true; }
        check(lancou, "obliqua: beta = 90 (seria ortografica) e recusado");
    }
    c.setPerspective();
    check(nearV(c.primaryRay(1, 0, 2, 2).direction, rp.direction), "volta para perspectiva");

    std::printf("\n%d/%d verificacoes ok\n", total - falhas, total);
    return falhas == 0 ? 0 : 1;
}
