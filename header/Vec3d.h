#pragma once
#include <cmath>
#include "Vector3.h"

// Vetor em double usado SO dentro das intersecoes (cilindro, cone, malha):
// com coordenadas da ordem de 100, o float perde precisao no discriminante.
struct Vec3d{
    double x=0,y=0,z=0;
    Vec3d()=default;
    Vec3d(double X,double Y,double Z):x(X),y(Y),z(Z){}
    explicit Vec3d(const Vector3&v):x(v.x),y(v.y),z(v.z){}
    Vec3d  operator+(const Vec3d&o)const{return{x+o.x,y+o.y,z+o.z};}
    Vec3d  operator-(const Vec3d&o)const{return{x-o.x,y-o.y,z-o.z};}
    Vec3d  operator-()const{return{-x,-y,-z};}
    Vec3d  operator*(double s)const{return{x*s,y*s,z*s};}
    double dot(const Vec3d&o)const{return x*o.x+y*o.y+z*o.z;}
    Vec3d  cross(const Vec3d&o)const{return{y*o.z-z*o.y,z*o.x-x*o.z,x*o.y-y*o.x};}
    double length()const{return std::sqrt(dot(*this));}
    Vec3d  normalized()const{double l=length();return l<1e-12?Vec3d():*this*(1.0/l);}
    Vector3 toFloat()const{return{float(x),float(y),float(z)};}
};
