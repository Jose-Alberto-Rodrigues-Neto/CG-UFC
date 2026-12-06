#pragma once
#include "Scene.h"
#include "Framebuffer.h"

class Renderer{
    float eps_=1e-4f;
    bool  closestHit(const Scene&,const Ray&,HitRecord&)const;
    // Raio de sombra de P (deslocado pela normal) na direcao L ate a fonte.
    bool  isInShadow(const Scene&,const Vector3&,const Vector3&,const LightSample&)const;
    Color shade(const Scene&,const Ray&,const HitRecord&)const;
public:
    void render(const Scene&,Framebuffer&)const;
    // Trabalho final: raios primarios gerados pela camera
    // (Eye, At, Up, d, xmin..ymax), sem usar a Janela da base.
    void renderWithCamera(const Scene&,Framebuffer&)const;
    // Tolerancia usada em tMin e no deslocamento do raio de sombra. Cenas
    // com coordenadas da ordem de 100 precisam de valor maior que 1e-4
    // (erro de float na interseção gera "shadow acne").
    void  setEpsilon(float e){eps_=e;}
    float epsilon()const{return eps_;}

    // Pick (requisito 5.1): lanca o raio primario do pixel (col, lin) de uma
    // imagem width x height e devolve o objeto mais proximo atingido.
    struct PickResult{
        bool      hit   = false;
        int       index = -1;       // posicao em scene.objects
        HitRecord record;
    };
    PickResult pick(const Scene&,int col,int lin,int width,int height)const;
};
