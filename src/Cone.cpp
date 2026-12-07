#include "Cone.h"
#include "Vec3d.h"
#include <cmath>
#include <limits>
#include <stdexcept>
#include <algorithm>

Cone::Cone(const Vector3&base,const Vector3&axis,float radius,float height,
           bool capped,const Material&m)
    :base_(base),axis_(axis.normalized()),radius_(radius),height_(height),
     capped_(capped),material_(m){
    if (axis.length()<1e-8f) throw std::runtime_error("Cone: eixo nulo");
    if (radius_<=0.f||height_<=0.f) throw std::runtime_error("Cone: R e H devem ser > 0");
}

bool Cone::intersect(const Ray&ray,float tMin,float tMax,HitRecord&hit)const{
    const Vec3d  O(ray.origin), dr(ray.direction), C(base_), d(axis_);
    const double R=radius_, H=height_;
    const Vec3d  V    = C+d*H;
    const double cos2 = H*H/(H*H+R*R);

    double bestT = std::numeric_limits<double>::infinity();
    Vec3d  bestN;

    auto consider=[&](double t,const Vec3d&n){
        if (t>=tMin && t<=tMax && t<bestT){ bestT=t; bestN=n; }
    };
    auto lateral=[&](double t){
        const Vec3d  P = O+dr*t;
        const double h = (P-C).dot(d);            // descarta o "cone sombra"
        if (h<0.0 || h>H) return;
        const Vec3d  w = P-V;
        Vec3d n = (w*cos2 - d*w.dot(d)).normalized();
        if (n.length()<0.5) n=d;                  // exatamente no vertice
        consider(t,n);
    };

    // ---------------- superficie lateral ----------------
    //   vc = V - O
    //   a = (dr.d)^2 - cos2 (dr.dr)
    //   b = (vc.dr) cos2 - (vc.d)(dr.d)
    //   c = (vc.d)^2 - (vc.vc) cos2       a t^2 + 2 b t + c = 0
    const Vec3d  vc  = V-O;
    const double drd = dr.dot(d), vcd = vc.dot(d);
    const double a   = drd*drd - cos2*dr.dot(dr);
    const double b   = vc.dot(dr)*cos2 - vcd*drd;
    const double c   = vcd*vcd - vc.dot(vc)*cos2;
    if (std::fabs(a)>1e-12){
        const double disc=b*b-a*c;
        if (disc>=0.0){
            const double s=std::sqrt(disc);
            lateral((-b-s)/a);
            lateral((-b+s)/a);
        }
    }else if (std::fabs(b)>1e-12){
        lateral(-c/(2.0*b));                      // raio paralelo a uma geratriz
    }

    // ---------------- base ----------------
    if (capped_ && std::fabs(drd)>1e-12){
        const double t=(C-O).dot(d)/drd;
        const Vec3d  q=(O+dr*t)-C;
        if (q.dot(q)<=R*R) consider(t,-d);
    }

    if (!std::isfinite(bestT)) return false;
    if (bestN.dot(dr)>0.0) bestN=-bestN;

    hit.t        = float(bestT);
    hit.point    = ray.at(hit.t);
    hit.normal   = bestN.toFloat();
    hit.material = &material_;
    hit.object   = this;
    return true;
}

void Cone::transform(const Matrix4&M){
    double s;
    if (!M.isSimilarity(s))
        throw std::runtime_error("cone: cisalhamento/escala nao uniforme deixariam de ser cone circular (use uma malha)");
    base_   = M.transformPoint(base_);
    axis_   = M.transformVector(axis_).normalized();
    radius_ = float(radius_*s);
    height_ = float(height_*s);
    material_.mapping.transform(M);   // a textura acompanha o objeto
}

bool Cone::bounds(Vector3&mn,Vector3&mx)const{
    // Caixa do disco da base unida ao vertice.
    const Vector3 V  = apex();
    const float ex = radius_*std::sqrt(std::max(0.f,1.f-axis_.x*axis_.x));
    const float ey = radius_*std::sqrt(std::max(0.f,1.f-axis_.y*axis_.y));
    const float ez = radius_*std::sqrt(std::max(0.f,1.f-axis_.z*axis_.z));
    mn = Vector3(std::min(base_.x-ex,V.x), std::min(base_.y-ey,V.y), std::min(base_.z-ez,V.z));
    mx = Vector3(std::max(base_.x+ex,V.x), std::max(base_.y+ey,V.y), std::max(base_.z+ez,V.z));
    return true;
}
