#include "Quaternion.h"
#include "Vec3d.h"
#include <cmath>
#include <stdexcept>

static constexpr double PI = 3.14159265358979323846;

Quaternion Quaternion::fromAxisAngle(const Vector3&eixo,double graus){
    const Vec3d u=Vec3d(eixo).normalized();
    if (u.length()<0.5) throw std::runtime_error("Quaternio: eixo nulo");
    const double h=graus*PI/360.0;          // theta/2
    const double s=std::sin(h);
    return {std::cos(h),u.x*s,u.y*s,u.z*s};
}

Quaternion Quaternion::operator*(const Quaternion&q)const{
    // (w1 + v1)(w2 + v2) = w1w2 - v1.v2 + w1 v2 + w2 v1 + v1 x v2
    return {
        w*q.w - x*q.x - y*q.y - z*q.z,
        w*q.x + x*q.w + y*q.z - z*q.y,
        w*q.y - x*q.z + y*q.w + z*q.x,
        w*q.z + x*q.y - y*q.x + z*q.w};
}

double Quaternion::norm()const{return std::sqrt(w*w+x*x+y*y+z*z);}

Vector3 Quaternion::rotate(const Vector3&v)const{
    const Quaternion p(0,v.x,v.y,v.z);
    const Quaternion r=(*this)*p*conjugate();
    return {float(r.x),float(r.y),float(r.z)};
}

Matrix4 Quaternion::toMatrix()const{
    // Matriz de q v q* para q unitario
    Matrix4 r;
    r.m[0][0]=1-2*(y*y+z*z); r.m[0][1]=2*(x*y-w*z);   r.m[0][2]=2*(x*z+w*y);
    r.m[1][0]=2*(x*y+w*z);   r.m[1][1]=1-2*(x*x+z*z); r.m[1][2]=2*(y*z-w*x);
    r.m[2][0]=2*(x*z-w*y);   r.m[2][1]=2*(y*z+w*x);   r.m[2][2]=1-2*(x*x+y*y);
    return r;
}

Matrix4 Quaternion::rotationAxis(const Vector3&p1,const Vector3&p2,double graus){
    const Quaternion q=fromAxisAngle(p2-p1,graus);
    return Matrix4::translation(p1)*q.toMatrix()*Matrix4::translation(-p1);
}
