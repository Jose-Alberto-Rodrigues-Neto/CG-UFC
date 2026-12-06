#pragma once
#include "Object.h"

// Plano infinito definido por um ponto e uma normal (mesma logica da
// classe local de Tarefa3.cpp, agora em arquivo proprio).
class Plane: public Object{
    Vector3  point_;
    Vector3  normal_;
    Material material_;
public:
    Plane(const Vector3&,const Vector3&,const Material&);
    bool intersect(const Ray&,float,float,HitRecord&)const override;
    const char* typeName()const override{return "plano";}
    Material* materialPtr()override{return &material_;}
    void transform(const Matrix4&M)override{
        point_  = M.transformPoint(point_);
        normal_ = M.transformNormal(normal_);
        material_.mapping.transform(M);   // a textura acompanha o objeto
    }
};
