#include "Plane.h"
#include <cmath>

Plane::Plane(const Vector3&p,const Vector3&n,const Material&m)
    :point_(p),normal_(n.normalized()),material_(m){}

bool Plane::intersect(const Ray&ray,float tMin,float tMax,HitRecord&hit)const{
    // (P - point_) . normal_ = 0  com  P(t) = origin + t*direction
    //   t = (point_ - origin) . normal_ / (direction . normal_)
    float denom = ray.direction.dot(normal_);
    if (std::fabs(denom)<1e-6f) return false;           // raio paralelo
    float t = (point_-ray.origin).dot(normal_)/denom;
    if (t<tMin||t>tMax) return false;

    hit.t        = t;
    hit.point    = ray.at(t);
    // Normal voltada para o lado de onde vem o raio (plano visto dos dois lados).
    hit.normal   = denom<0.f ? normal_ : -normal_;
    hit.material = &material_;
    hit.object   = this;
    return true;
}
