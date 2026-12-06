#include "Cylinder.h"
#include "Vec3d.h"
#include <cmath>
#include <limits>
#include <stdexcept>
#include <algorithm>

Cylinder::Cylinder(const Vector3&base,const Vector3&axis,float radius,float height,
                   bool capped,const Material&m)
    :base_(base),axis_(axis.normalized()),radius_(radius),height_(height),
     capped_(capped),material_(m){
    if (axis.length()<1e-8f) throw std::runtime_error("Cilindro: eixo nulo");
    if (radius_<=0.f||height_<=0.f) throw std::runtime_error("Cilindro: R e H devem ser > 0");
}

bool Cylinder::intersect(const Ray&ray,float tMin,float tMax,HitRecord&hit)const{
    const Vec3d O(ray.origin), dr(ray.direction), C(base_), d(axis_);
    const double R=radius_, H=height_;

    double bestT = std::numeric_limits<double>::infinity();
    Vec3d  bestN;

    auto consider=[&](double t,const Vec3d&n){
        if (t>=tMin && t<=tMax && t<bestT){ bestT=t; bestN=n; }
    };

    // ---------------- superficie lateral ----------------
    //   w = O - C
    //   a = dr.dr - (dr.d)^2
    //   b = w.dr - (w.d)(dr.d)
    //   c = w.w - (w.d)^2 - R^2          a t^2 + 2 b t + c = 0
    const Vec3d  w   = O-C;
    const double drd = dr.dot(d), wd = w.dot(d);
    const double a   = dr.dot(dr) - drd*drd;
    const double b   = w.dot(dr)  - wd*drd;
    const double c   = w.dot(w)   - wd*wd - R*R;
    if (std::fabs(a)>1e-12){
        const double disc=b*b-a*c;
        if (disc>=0.0){
            const double s=std::sqrt(disc);
            for (double t : {(-b-s)/a, (-b+s)/a}){
                const Vec3d  P = O+dr*t;
                const double h = (P-C).dot(d);
                if (h>=0.0 && h<=H){
                    const Vec3d v = P-C;
                    consider(t,(v-d*v.dot(d)).normalized());
                }
            }
        }
    }

    // ---------------- tampas ----------------
    if (capped_ && std::fabs(drd)>1e-12){
        const Vec3d tops[2]    = {C, C+d*H};
        const Vec3d normals[2] = {-d, d};
        for (int k=0;k<2;++k){
            const double t=(tops[k]-O).dot(d)/drd;
            const Vec3d  P=O+dr*t;
            const Vec3d  q=P-tops[k];
            if (q.dot(q)<=R*R) consider(t,normals[k]);
        }
    }

    if (!std::isfinite(bestT)) return false;

    // Normal voltada para o lado de onde vem o raio (cilindro aberto visto por dentro).
    if (bestN.dot(dr)>0.0) bestN=-bestN;

    hit.t        = float(bestT);
    hit.point    = ray.at(hit.t);
    hit.normal   = bestN.toFloat();
    hit.material = &material_;
    hit.object   = this;
    return true;
}

void Cylinder::transform(const Matrix4&M){
    double s;
    if (!M.isSimilarity(s))
        throw std::runtime_error("cilindro: cisalhamento/escala nao uniforme deixariam de ser cilindro circular (use uma malha)");
    base_   = M.transformPoint(base_);
    axis_   = M.transformVector(axis_).normalized();
    radius_ = float(radius_*s);
    height_ = float(height_*s);
    material_.mapping.transform(M);   // a textura acompanha o objeto
}

bool Cylinder::bounds(Vector3&mn,Vector3&mx)const{
    // Caixa exata dos dois discos: no eixo i, o disco de normal d se estende
    // R*sqrt(1 - d_i^2) para cada lado do centro.
    const Vector3 top = base_+axis_*height_;
    const float ex = radius_*std::sqrt(std::max(0.f,1.f-axis_.x*axis_.x));
    const float ey = radius_*std::sqrt(std::max(0.f,1.f-axis_.y*axis_.y));
    const float ez = radius_*std::sqrt(std::max(0.f,1.f-axis_.z*axis_.z));
    mn = Vector3(std::min(base_.x,top.x)-ex, std::min(base_.y,top.y)-ey, std::min(base_.z,top.z)-ez);
    mx = Vector3(std::max(base_.x,top.x)+ex, std::max(base_.y,top.y)+ey, std::max(base_.z,top.z)+ez);
    return true;
}
