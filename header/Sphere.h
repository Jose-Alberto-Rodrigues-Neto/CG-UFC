#pragma once
#include "Object.h"

class Sphere: public Object{
    Vector3 center_;
    float   radius_;
    Material material_;
public:
    Sphere(const Vector3&,float,const Material&);
    bool intersect(const Ray&,float,float,HitRecord&)const override;
    bool bounds(Vector3& mn,Vector3& mx)const override{
        Vector3 r(radius_,radius_,radius_);
        mn=center_-r; mx=center_+r; return true;
    }
    const char* typeName()const override{return "esfera";}
    Material* materialPtr()override{return &material_;}
    void transform(const Matrix4&)override;
};
