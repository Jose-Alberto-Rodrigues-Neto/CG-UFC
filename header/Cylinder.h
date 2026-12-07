#pragma once
#include "Object.h"

// Cilindro circular reto de eixo arbitrario (notacao da AP1):
//   C = centro da base, d = direcao do eixo (normalizada), R = raio, H = altura.
//   Lateral: |(P-C) - ((P-C).d) d|^2 = R^2,  0 <= (P-C).d <= H
//   Tampas (opcionais): discos em C (normal -d) e em C + H d (normal +d).
class Cylinder: public Object{
    Vector3  base_;
    Vector3  axis_;
    float    radius_;
    float    height_;
    bool     capped_;
    Material material_;
public:
    Cylinder(const Vector3& base,const Vector3& axis,float radius,float height,
             bool capped,const Material&);
    bool intersect(const Ray&,float,float,HitRecord&)const override;
    bool bounds(Vector3&,Vector3&)const override;
    const char* typeName()const override{return "cilindro";}
    Material* materialPtr()override{return &material_;}
    void transform(const Matrix4&)override;
};
