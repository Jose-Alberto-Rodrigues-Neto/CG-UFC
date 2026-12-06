#pragma once
#include <limits>
#include <stdexcept>
#include "Light.h"

// Fonte distante / direcional (cap. 6.2.5): so importam a direcao em que a
// luz viaja (D) e a intensidade. L = -D em todo ponto; sem atenuacao; o
// raio de sombra vai ate o infinito.
class DirectionalLight: public Light{
    Vector3 dir_;      // direcao em que a luz viaja
    Color   intensity_;
public:
    DirectionalLight(const Vector3& D,const Color& I):dir_(D.normalized()),intensity_(I){
        if (D.length()<1e-8f) throw std::runtime_error("Luz direcional: direcao nula");
    }
    bool illuminate(const Vector3&,LightSample& out)const override{
        out.L        =-dir_;
        out.distance =std::numeric_limits<float>::infinity();
        out.intensity=intensity_;
        return true;
    }
    const char* typeName()const override{return "direcional";}
};
