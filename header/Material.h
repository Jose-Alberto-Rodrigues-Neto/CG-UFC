#pragma once
#include <memory>
#include "Color.h"
#include "Texture.h"

class Material{
public:
    Color ka,kd,ks;
    float shininess;
    Material();
    Material(const Color&, const Color&, const Color&,float);

    // Trabalho final: textura opcional. Quando presente, a cor da imagem no
    // ponto modula ka e kd (ka*texel, kd*texel); ks nao muda.
    std::shared_ptr<const Texture> texture;
    TextureMapping                 mapping;

    Color kaAt(const Vector3& p)const{return texture? ka*texelAt(p) : ka;}
    Color kdAt(const Vector3& p)const{return texture? kd*texelAt(p) : kd;}
    Color texelAt(const Vector3& p)const{
        float u,v;
        mapping.uv(p,u,v);
        return texture->sample(u,v);
    }
};
