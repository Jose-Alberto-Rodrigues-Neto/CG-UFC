#pragma once
#include "Object.h"

// Cone circular reto de eixo arbitrario (notacao da AP1):
//   C = centro da base, d = direcao do eixo (normalizada), R = raio da base,
//   H = altura, V = C + H d (vertice), cos^2(theta) = H^2/(H^2 + R^2).
//   Lateral: ((V-P).d)^2 = |V-P|^2 cos^2(theta),  0 <= (P-C).d <= H
//   Base (opcional): disco em C com normal -d.
class Cone: public Object{
    Vector3  base_;
    Vector3  axis_;
    float    radius_;
    float    height_;
    bool     capped_;
    Material material_;
public:
    Cone(const Vector3& base,const Vector3& axis,float radius,float height,
         bool capped,const Material&);
    Vector3 apex()const{return base_+axis_*height_;}
    bool intersect(const Ray&,float,float,HitRecord&)const override;
    bool bounds(Vector3&,Vector3&)const override;
    const char* typeName()const override{return "cone";}
    Material* materialPtr()override{return &material_;}
    void transform(const Matrix4&)override;
};
