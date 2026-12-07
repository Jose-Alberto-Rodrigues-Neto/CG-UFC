#pragma once
#include "Vector3.h"
#include "Matrix4.h"

// Quaternio Q = w + x i + y j + z k (cap. 4.11 dos slides).
// Rotacao de um vetor v por um angulo theta em torno do eixo unitario u:
//   q = cos(theta/2) + u sen(theta/2),   v' = q v q*
// (nos slides: Q = cos(th) + u sen(th) gira 2*th).
class Quaternion{
public:
    double w=1,x=0,y=0,z=0;
    Quaternion()=default;
    Quaternion(double W,double X,double Y,double Z):w(W),x(X),y(Y),z(Z){}

    static Quaternion fromAxisAngle(const Vector3& eixo,double graus);

    Quaternion operator*(const Quaternion&)const;   // produto de Hamilton
    Quaternion conjugate()const{return{w,-x,-y,-z};}
    double     norm()const;

    Vector3 rotate(const Vector3& v)const;           // q v q*
    Matrix4 toMatrix()const;                        // matriz 3x3 equivalente

    // Rotacao em torno do eixo P1->P2 (reta qualquer):
    //   T(P1) * R(q) * T(-P1)
    static Matrix4 rotationAxis(const Vector3& p1,const Vector3& p2,double graus);
};
