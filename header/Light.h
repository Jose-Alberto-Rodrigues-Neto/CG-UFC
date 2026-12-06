#pragma once
#include <limits>
#include "Vector3.h"
#include "Color.h"

// Contribuicao de uma fonte em um ponto P da superficie.
struct LightSample{
    Vector3 L;                 // de P para a fonte, unitario
    float   distance = std::numeric_limits<float>::infinity(); // ate a fonte (inf = direcional)
    Color   intensity;         // intensidade que chega em P (ja atenuada)
};

// Fonte luminosa (cap. 6.2 dos slides). illuminate devolve false quando a
// fonte nao contribui em P (ex.: ponto fora do cone do spot).
class Light{
public:
    virtual ~Light() = default;
    virtual bool illuminate(const Vector3& p,LightSample& out)const=0;
    virtual const char* typeName()const=0;
};

// Atenuacao com a distancia (cap. 6.2.3): 1/(a + b d + c d^2).
// Padrao (1, 0, 0) = sem atenuacao, como na base do projeto.
struct Attenuation{
    float a=1.f, b=0.f, c=0.f;
    float factor(float d)const{return 1.f/(a+b*d+c*d*d);}
};
