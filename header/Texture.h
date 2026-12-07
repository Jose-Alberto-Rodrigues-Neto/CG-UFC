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

class Matrix4;

// Como um ponto do mundo vira (u, v). Definido em coordenadas do mundo no
// momento em que a textura e declarada; quando o OBJETO e transformado, o
// mapeamento e transformado junto (transform), e a textura acompanha.
struct TextureMapping{
    enum Kind{Planar,Spherical} kind=Planar;
    // Planar: u = (P-O).U / tamU,  v = (P-O).V / tamV   (U, V normalizados)
    Vector3 origin{0,0,0}, U{1,0,0}, V{0,0,1};
    float   sizeU=1.f, sizeV=1.f;
    // Esferico em torno de center, com eixo polar "pole" e meridiano 0 em "ref":
    //   n = (P-C)/|P-C|,  x = n.ref,  y = n.pole,  z = n.(ref x pole)
    //   u = 0.5 + atan2(z, x)/(2 pi),  v = 0.5 + asin(y)/pi
    // Padrao pole = +y, ref = +x (o mesmo de antes).
    Vector3 center{0,0,0};
    Vector3 pole{0,1,0}, ref{1,0,0};

    void uv(const Vector3& p,float& u,float& v)const;
    void transform(const Matrix4& M);
};
