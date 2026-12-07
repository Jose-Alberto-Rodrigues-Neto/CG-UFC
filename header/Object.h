#pragma once
#include "Ray.h"
#include "HitRecord.h"
#include "Matrix4.h"
#include <stdexcept>
#include <string>

class Object{
public:
    virtual ~Object() = default;
    virtual bool intersect(const Ray&, float, float, HitRecord&)const=0;

    // Trabalho final: caixa envolvente alinhada aos eixos (usada pelo
    // verificador de primeiro octante). Retorna false para objetos
    // ilimitados (ex.: plano infinito).
    virtual bool bounds(Vector3& /*min*/, Vector3& /*max*/)const{return false;}
    virtual const char* typeName()const{return "objeto";}

    // Trabalho final: aplica a matriz aos dados que definem o objeto
    // (vertices, centro, eixo...). Quadricas aceitam so semelhancas
    // (rotacao, translacao, espelho, escala uniforme); malhas aceitam
    // qualquer transformacao afim (inclusive cisalhamento).
    virtual void transform(const Matrix4&){
        throw std::runtime_error(std::string("transformacao nao suportada para ")+typeName());
    }

    // Nome mostrado pelo pick (token "name" na cena).
    std::string name;
    // false (token "noshadow"): o objeto nao bloqueia raios de sombra. Para
    // o bulbo que envolve uma luz pontual, que senao a apagaria.
    bool castsShadow = true;
    // Material editavel pela interface (nullptr se o objeto nao tiver).
    virtual Material* materialPtr(){return nullptr;}
};
