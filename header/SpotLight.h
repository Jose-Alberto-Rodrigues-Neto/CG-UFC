#pragma once
#include <cmath>
#include <stdexcept>
#include "Light.h"

// Spot (cap. 6.2.4 dos slides). Na figura do slide, l e o EIXO do spot e s a
// direcao da fonte ate o ponto; phi e o angulo entre eles e theta a abertura:
//   phi >  theta  ->  I = 0
//   phi <= theta  ->  I = I0 * (cos phi)^e = I0 * (l . s)^e
// e = 0 da o spot uniforme; e > 0 concentra a luz no eixo.
class SpotLight: public Light{
    Vector3 position_;
    Vector3 axis_;
    float   cosCutoff_;
    float   exponent_;
    Color   intensity_;
public:
    Attenuation attenuation;
    SpotLight(const Vector3& pos,const Vector3& axis,float cutoffGraus,float e,const Color& I)
        :position_(pos),axis_(axis.normalized()),exponent_(e),intensity_(I){
        if (axis.length()<1e-8f) throw std::runtime_error("Spot: direcao nula");
        if (cutoffGraus<=0.f||cutoffGraus>=90.f) throw std::runtime_error("Spot: abertura deve estar em (0, 90) graus");
        if (e<0.f) throw std::runtime_error("Spot: expoente deve ser >= 0");
        cosCutoff_=std::cos(cutoffGraus*3.14159265358979323846f/180.f);
    }
    const Vector3& position()const{return position_;}

    bool illuminate(const Vector3& p,LightSample& out)const override{
        const Vector3 d=position_-p;
        out.distance=d.length();
        out.L       =d/out.distance;
        const float cosPhi=axis_.dot(-out.L);       // l . s
        if (cosPhi<cosCutoff_) return false;        // fora do cone
        const float foco = exponent_>0.f ? std::pow(cosPhi,exponent_) : 1.f;
        out.intensity=intensity_*(foco*attenuation.factor(out.distance));
        return true;
    }
    const char* typeName()const override{return "spot";}
};
