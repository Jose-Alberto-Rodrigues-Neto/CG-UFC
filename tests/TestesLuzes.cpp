// =============================================================================
// Testes da F5: luz pontual (com atenuacao), spot (cap. 6.2.4) e direcional
// (cap. 6.2.5), mais sombra e "luz atras da superficie" passando pelo
// Renderer de verdade (imagem 1x1 olhando para um ponto do chao).
// =============================================================================
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>

#include "Framebuffer.h"
#include "Plane.h"
#include "Renderer.h"
#include "Scene.h"
#include "Sphere.h"

static int falhas = 0, total = 0;

static void check(bool ok, const std::string& nome)
{
    ++total;
    if (!ok) ++falhas;
    std::printf("[%s] %s\n", ok ? " ok " : "FALHA", nome.c_str());
}
static bool nearF(float a, float b, float tol = 1e-4f)
{
    bool ok = std::fabs(a - b) <= tol;
    if (!ok) std::printf("        obtido %.6f, esperado %.6f\n", a, b);
    return ok;
}
static bool nearV(const Vector3& a, const Vector3& b, float tol = 1e-5f)
{
    return std::fabs(a.x - b.x) <= tol && std::fabs(a.y - b.y) <= tol && std::fabs(a.z - b.z) <= tol;
}

// Chao y = 0 com kd = 1, ka = ks = 0; ambiente 0; camera 1x1 olhando (5,0,5).
static Scene cenaChao()
{
    Scene s;
    s.ambientLight = Color(0, 0, 0);
    s.background   = Color(0, 0, 0);
    s.camera = Camera({5, 10, 5}, {5, 0, 5}, {5, 10, 6}, 1, -1e-3f, 1e-3f, -1e-3f, 1e-3f);
    s.objects.push_back(std::make_shared<Plane>(Vector3(0, 0, 0), Vector3(0, 1, 0),
                                                Material(Color(0, 0, 0), Color(1, 1, 1), Color(0, 0, 0), 1)));
    return s;
}
static int pixel(const Scene& s)
{
    Framebuffer fb(1, 1);
    Renderer r;
    r.setEpsilon(1e-3f);
    r.renderWithCamera(s, fb);
    return fb.data()[0];        // canal vermelho
}

int main()
{
    LightSample l;

    // ------------------------------ pontual ------------------------------
    PointLight p({0, 10, 0}, {1, 1, 1});
    check(p.illuminate({0, 0, 0}, l) && nearV(l.L, {0, 1, 0}) && nearF(l.distance, 10) && nearF(l.intensity.r, 1),
          "pontual: L=(0,1,0), d=10, I=1 (sem atenuacao)");
    p.attenuation = {1, 0, 0.01f};      // 1/(1 + 0.01*100) = 0.5
    check(p.illuminate({0, 0, 0}, l) && nearF(l.intensity.r, 0.5f), "pontual: atenuacao 1/(1+0.01 d^2) em d=10 = 0.5");

    // ------------------------------ spot ------------------------------
    // fonte (0,10,0), eixo -y, abertura 30 graus, e = 2
    SpotLight sp({0, 10, 0}, {0, -1, 0}, 30, 2, {1, 1, 1});
    check(sp.illuminate({0, 0, 0}, l) && nearF(l.intensity.r, 1), "spot: no eixo (phi=0), I = 1");
    const float x20 = 10 * std::tan(20 * 3.14159265f / 180);       // phi = 20 graus
    check(sp.illuminate({x20, 0, 0}, l) && nearF(l.intensity.r, 0.883022f), "spot: phi=20, I = cos^2(20) = 0.883022");
    check(!sp.illuminate({10, 0, 0}, l), "spot: phi=45 > 30 fica fora do cone");
    const float x29 = 10 * std::tan(29.9f * 3.14159265f / 180), x31 = 10 * std::tan(30.1f * 3.14159265f / 180);
    check(sp.illuminate({x29, 0, 0}, l) && !sp.illuminate({x31, 0, 0}, l), "spot: borda (29.9 dentro, 30.1 fora)");
    SpotLight unif({0, 10, 0}, {0, -1, 0}, 30, 0, {1, 1, 1});
    check(unif.illuminate({x20, 0, 0}, l) && nearF(l.intensity.r, 1), "spot uniforme (e=0): I = 1 dentro do cone");

    // ------------------------------ direcional ------------------------------
    DirectionalLight dl({0, -2, 0}, {1, 1, 1});
    check(dl.illuminate({123, 4, 5}, l) && nearV(l.L, {0, 1, 0}) && std::isinf(l.distance), "direcional: L = -D, distancia infinita");

    // ------------------------------ pelo Renderer ------------------------------
    {
        Scene s = cenaChao();
        s.lights.push_back(std::make_shared<DirectionalLight>(Vector3(0, -1, 0), Color(1, 1, 1)));
        check(pixel(s) == 255, "render: direcional vertical, n.l = 1 -> 255");
    }
    {
        Scene s = cenaChao();   // 60 graus da normal: n.l = 0.5 -> 255*0.5 = 127.5 -> 127
        s.lights.push_back(std::make_shared<DirectionalLight>(Vector3(std::sin(1.0471976f), -0.5f, 0), Color(1, 1, 1)));
        check(pixel(s) == 127, "render: direcional a 60 graus -> 127");
    }
    {
        // esfera MUITO acima do ponto: bloqueia a direcional (raio de sombra
        // infinito), mas nao a pontual que esta ABAIXO dela
        Scene s = cenaChao();
        s.objects.push_back(std::make_shared<Sphere>(Vector3(5, 1000, 5), 5, Material()));
        s.lights.push_back(std::make_shared<DirectionalLight>(Vector3(0, -1, 0), Color(1, 1, 1)));
        check(pixel(s) == 0, "render: esfera em y=1000 faz sombra da direcional");
        Scene s2 = cenaChao();
        s2.objects.push_back(std::make_shared<Sphere>(Vector3(5, 1000, 5), 5, Material()));
        s2.lights.push_back(std::make_shared<PointLight>(Vector3(5, 20, 5), Color(1, 1, 1)));
        check(pixel(s2) == 255, "render: mesma esfera nao bloqueia a pontual em y=20");
    }
    {
        Scene s = cenaChao();   // spot acima, eixo apontando para longe do ponto
        s.lights.push_back(std::make_shared<SpotLight>(Vector3(5, 20, 5), Vector3(1, -1, 0), 20, 0, Color(1, 1, 1)));
        check(pixel(s) == 0, "render: ponto fora do cone do spot -> 0");
        Scene s2 = cenaChao();
        s2.lights.push_back(std::make_shared<SpotLight>(Vector3(5, 20, 5), Vector3(0, -1, 0), 20, 0, Color(1, 1, 1)));
        check(pixel(s2) == 255, "render: ponto no eixo do spot uniforme -> 255");
        Scene s3 = cenaChao();  // bloqueio do spot por esfera entre fonte e ponto
        s3.objects.push_back(std::make_shared<Sphere>(Vector3(5, 10, 5), 2, Material()));
        s3.lights.push_back(std::make_shared<SpotLight>(Vector3(5, 20, 5), Vector3(0, -1, 0), 20, 0, Color(1, 1, 1)));
        // a camera em y=10 esta DENTRO da esfera; afasta a camera
        s3.camera = Camera({5, 30, 25}, {5, 0, 5}, {5, 31, 25}, 1, -1e-3f, 1e-3f, -1e-3f, 1e-3f);
        check(pixel(s3) == 0, "render: esfera entre spot e ponto faz sombra");
    }
    {
        // Pontual ABAIXO do chao, camera acima: o resultado tem de ser 0.
        // Obs.: este teste NAO isola o "if (ndotl<=0) continue" do shade; sem
        // ele o raio de sombra tambem cruza o proprio chao e da 0 (verificado
        // por mutacao). A regra fica como protecao para casos de borda numerica.
        Scene s = cenaChao();
        s.lights.push_back(std::make_shared<PointLight>(Vector3(5, -10, 5), Color(1, 1, 1)));
        s.objects[0] = std::make_shared<Plane>(Vector3(0, 0, 0), Vector3(0, 1, 0),
                                               Material(Color(0, 0, 0), Color(1, 1, 1), Color(1, 1, 1), 1));
        check(pixel(s) == 0, "render: luz atras da superficie -> 0");
    }
    {
        // Bulbo: pontual DENTRO de uma esfera. Com sombra normal a esfera
        // bloqueia a luz (0); com noshadow a luz chega ao chao (255).
        Scene s = cenaChao();
        s.objects.push_back(std::make_shared<Sphere>(Vector3(5, 20, 5), 3, Material()));
        s.lights.push_back(std::make_shared<PointLight>(Vector3(5, 20, 5), Color(1, 1, 1)));
        s.camera = Camera({5, 10, 25}, {5, 0, 5}, {5, 11, 25}, 1, -1e-3f, 1e-3f, -1e-3f, 1e-3f);
        const int comSombra = pixel(s);
        s.objects.back()->castsShadow = false;
        const int semSombra = pixel(s);
        // ponto (5,0,5), luz (5,20,5): n.l = 1, sem atenuacao -> 255
        check(comSombra == 0 && semSombra == 255, "noshadow: bulbo deixa de apagar a propria luz (0 -> 255)");
    }
    {
        // Emissao: chao com ke = (0.5, 0, 0), sem luz nenhuma -> 255*0.5 = 127
        Scene s = cenaChao();
        Material m(Color(0, 0, 0), Color(1, 1, 1), Color(0, 0, 0), 1);
        m.ke = Color(0.5f, 0, 0);
        s.objects[0] = std::make_shared<Plane>(Vector3(0, 0, 0), Vector3(0, 1, 0), m);
        check(pixel(s) == 127, "emissao: ke = 0.5 sem luz -> 127");
    }

    std::printf("\n%d/%d verificacoes ok\n", total - falhas, total);
    return falhas == 0 ? 0 : 1;
}
