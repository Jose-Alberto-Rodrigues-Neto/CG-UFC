#pragma once
#include "Vector3.h"
#include "Color.h"
#include "Light.h"

class PointLight: public Light{
    Vector3 position_;
    Color   intensity_;
public:
    Attenuation attenuation;   // trabalho final: padrao sem atenuacao
    PointLight();
    PointLight(const Vector3&,const Color&);
    const Vector3& position ()const{return position_;}
    const Color&   intensity()const{return intensity_;}

    bool illuminate(const Vector3& p,LightSample& out)const override{
        const Vector3 d=position_-p;
        out.distance =d.length();
        out.L        =d/out.distance;
        out.intensity=intensity_*attenuation.factor(out.distance);
        return true;
    }
    const char* typeName()const override{return "pontual";}
};
