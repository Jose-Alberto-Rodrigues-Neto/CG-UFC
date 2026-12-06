#pragma once
#include <string>
#include <vector>
#include "Color.h"
#include "Vector3.h"

// Imagem de textura lida de PPM (P6 binario ou P3 texto, maxval <= 255).
// Amostragem bilinear com repeticao (u, v em qualquer valor real; a parte
// inteira e descartada). v = 0 e a linha de BAIXO da imagem.
class Texture{
    int width_=0, height_=0;
    std::vector<Color> texels_;     // linha 0 = topo do arquivo
public:
    Texture(int w,int h,std::vector<Color> texels);
    static Texture fromPPM(const std::string& path);

    int width ()const{return width_;}
    int height()const{return height_;}
    Color texel(int x,int y)const;               // com repeticao
    Color sample(float u,float v)const;          // bilinear
};

// Como um ponto do mundo vira (u, v). Mapeamento em coordenadas do MUNDO:
// funciona para qualquer objeto, mas nao acompanha transformacoes feitas
// depois no objeto.
struct TextureMapping{
    enum Kind{Planar,Spherical} kind=Planar;
    // Planar: u = (P-O).U / tamU,  v = (P-O).V / tamV   (U, V normalizados)
    Vector3 origin{0,0,0}, U{1,0,0}, V{0,0,1};
    float   sizeU=1.f, sizeV=1.f;
    // Esferico em torno de center (eixo polar +y):
    //   u = 0.5 + atan2(z, x)/(2 pi),  v = 0.5 + asin(y)/pi,  com (x,y,z) = (P-C)/|P-C|
    Vector3 center{0,0,0};

    void uv(const Vector3& p,float& u,float& v)const;
};
