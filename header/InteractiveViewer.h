#pragma once
#include <string>
#include "Scene.h"

// Janela interativa do trabalho final (requisitos 5.1 e 5.2):
//  - mostra a imagem do ray casting (renderiza de novo quando algo muda);
//  - clique na imagem = pick (objeto, nome, ponto, normal, t);
//  - paineis Dear ImGui para camera (Eye, At, Up, d, janela, projecao, zoom),
//    luzes (liga/desliga, ambiente), material e transformacoes do objeto
//    escolhido, e salvar a imagem.
class InteractiveViewer{
public:
    struct Options{
        int         clickCol = -1, clickLin = -1;  // pick automatico ao abrir (testes)
        std::string screenshot;                    // salva a janela inteira e fecha (testes)
        std::string savePath = "TrabalhoFinal-Output/interativo.ppm";
    };
    static void run(Scene& scene,const std::string& titulo,const Options& opcoes);
};
