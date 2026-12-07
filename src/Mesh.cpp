#include "Mesh.h"
#include "Vec3d.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>

Mesh::Mesh(std::vector<Vector3> vertices,std::vector<std::array<int,3>> faces,
           const Material&m)
    :vertices_(std::move(vertices)),faces_(std::move(faces)),material_(m){
    if (vertices_.empty()||faces_.empty()) throw std::runtime_error("Malha vazia");
    for (const auto&f:faces_)
        for (int idx:f)
            if (idx<0||idx>=int(vertices_.size()))
                throw std::runtime_error("Malha: indice de vertice fora do intervalo");
    updateBounds();
}

void Mesh::updateBounds(){
    bbMin_=bbMax_=vertices_[0];
    for (const auto&v:vertices_){
        bbMin_=Vector3(std::min(bbMin_.x,v.x),std::min(bbMin_.y,v.y),std::min(bbMin_.z,v.z));
        bbMax_=Vector3(std::max(bbMax_.x,v.x),std::max(bbMax_.y,v.y),std::max(bbMax_.z,v.z));
    }
}

// Teste de "slabs" contra a caixa envolvente (com folga pequena).
static bool hitsBox(const Vec3d&O,const Vec3d&dr,const Vector3&mn,const Vector3&mx,
                    double tMin,double tMax){
    const double o[3]={O.x,O.y,O.z}, d[3]={dr.x,dr.y,dr.z};
    const double lo[3]={mn.x,mn.y,mn.z}, hi[3]={mx.x,mx.y,mx.z};
    for (int i=0;i<3;++i){
        const double pad=1e-6*(1.0+std::fabs(lo[i])+std::fabs(hi[i]));
        if (std::fabs(d[i])<1e-15){
            if (o[i]<lo[i]-pad||o[i]>hi[i]+pad) return false;
            continue;
        }
        double t0=(lo[i]-pad-o[i])/d[i], t1=(hi[i]+pad-o[i])/d[i];
        if (t0>t1) std::swap(t0,t1);
        tMin=std::max(tMin,t0); tMax=std::min(tMax,t1);
        if (tMin>tMax) return false;
    }
    return true;
}

bool Mesh::intersect(const Ray&ray,float tMin,float tMax,HitRecord&hit)const{
    const Vec3d O(ray.origin), dr(ray.direction);
    if (!hitsBox(O,dr,bbMin_,bbMax_,tMin,tMax)) return false;

    double bestT=std::numeric_limits<double>::infinity();
    Vec3d  bestN;
    constexpr double EPS=1e-12, EDGE=1e-9;   // EDGE evita frestas entre triangulos

    for (const auto&f:faces_){
        const Vec3d v0(vertices_[f[0]]), v1(vertices_[f[1]]), v2(vertices_[f[2]]);
        const Vec3d e1=v1-v0, e2=v2-v0;
        const Vec3d p =dr.cross(e2);
        const double det=e1.dot(p);
        if (std::fabs(det)<EPS) continue;          // raio paralelo ao triangulo
        const double inv=1.0/det;
        const Vec3d  s=O-v0;
        const double u=s.dot(p)*inv;
        if (u<-EDGE||u>1.0+EDGE) continue;
        const Vec3d  q=s.cross(e1);
        const double v=dr.dot(q)*inv;
        if (v<-EDGE||u+v>1.0+EDGE) continue;
        const double t=e2.dot(q)*inv;
        if (t>=tMin && t<=tMax && t<bestT){
            bestT=t;
            bestN=e1.cross(e2).normalized();
        }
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

Mesh Mesh::fromOBJ(const std::string&path,const Material&m){
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Nao abriu OBJ: "+path);
    std::vector<Vector3>           verts;
    std::vector<std::array<int,3>> faces;
    std::string line;
    int lineNo=0;
    while (std::getline(in,line)){
        ++lineNo;
        std::istringstream ls(line);
        std::string tag;
        if (!(ls>>tag)) continue;
        if (tag=="v"){
            float x,y,z;
            if (!(ls>>x>>y>>z)) throw std::runtime_error(path+": vertice invalido na linha "+std::to_string(lineNo));
            verts.emplace_back(x,y,z);
        }else if (tag=="f"){
            std::vector<int> idx;
            std::string tok;
            while (ls>>tok){
                int i=std::stoi(tok.substr(0,tok.find('/')));
                i = i>0 ? i-1 : int(verts.size())+i;       // OBJ: base 1 ou negativo
                idx.push_back(i);
            }
            if (idx.size()<3) throw std::runtime_error(path+": face com menos de 3 vertices na linha "+std::to_string(lineNo));
            for (std::size_t k=1;k+1<idx.size();++k) faces.push_back({idx[0],idx[k],idx[k+1]});
        }
        // demais linhas (vt, vn, o, g, s, usemtl, #...) sao ignoradas
    }
    return Mesh(std::move(verts),std::move(faces),m);
}

Mesh Mesh::box(const Vector3&a,const Vector3&b,const Material&m){
    const Vector3 mn(std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z));
    const Vector3 mx(std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z));
    std::vector<Vector3> v={
        {mn.x,mn.y,mn.z},{mx.x,mn.y,mn.z},{mx.x,mx.y,mn.z},{mn.x,mx.y,mn.z},
        {mn.x,mn.y,mx.z},{mx.x,mn.y,mx.z},{mx.x,mx.y,mx.z},{mn.x,mx.y,mx.z}};
    // Faces em sentido anti-horario vistas de fora (normal para fora).
    std::vector<std::array<int,3>> f={
        {0,3,2},{0,2,1},   // z = min  (normal -z)
        {4,5,6},{4,6,7},   // z = max  (normal +z)
        {0,4,7},{0,7,3},   // x = min  (normal -x)
        {1,2,6},{1,6,5},   // x = max  (normal +x)
        {0,1,5},{0,5,4},   // y = min  (normal -y)
        {3,7,6},{3,6,2}};  // y = max  (normal +y)
    return Mesh(std::move(v),std::move(f),m);
}
