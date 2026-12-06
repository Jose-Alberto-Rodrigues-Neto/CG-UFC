#pragma once
#include "Ray.h"
#include "HitRecord.h"

class Object{
public:
    virtual ~Object() = default;
    virtual bool intersect(const Ray&, float, float, HitRecord&)const=0;

    // Trabalho final: caixa envolvente alinhada aos eixos (usada pelo
    // verificador de primeiro octante). Retorna false para objetos
    // ilimitados (ex.: plano infinito).
    virtual bool bounds(Vector3& /*min*/, Vector3& /*max*/)const{return false;}
    virtual const char* typeName()const{return "objeto";}
};
