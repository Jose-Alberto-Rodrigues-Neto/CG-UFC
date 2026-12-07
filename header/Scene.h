#pragma once
#include <memory>
#include <vector>
#include "Camera.h"
#include "Janela.h"
#include "Object.h"
#include "PointLight.h"
#include "SpotLight.h"
#include "DirectionalLight.h"

class Scene{
public:
    Camera camera;
    Janela janela;
    Color  ambientLight{.1f,.1f,.1f};
    Color  background{.03f,.04f,.08f};
    std::vector<std::shared_ptr<Object>> objects;
    // Trabalho final: fontes de qualquer tipo (pontual, spot, direcional).
    std::vector<std::shared_ptr<Light>> lights;

    // Trabalho final: resolucao da imagem (token "resolution") e se a
    // camera foi dada por eye/at/up/d/window (usada por renderWithCamera).
    int    width  = 500;
    int    height = 500;
    bool   hasViewCamera = false;
    float  epsilon = 1e-4f;   // token "epsilon"; mesmo padrao do Renderer
    int    samples = 1;       // token "samples N": N x N raios por pixel (antialiasing)
};
