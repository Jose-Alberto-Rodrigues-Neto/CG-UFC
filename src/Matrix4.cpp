#include "Matrix4.h"
#include "Vec3d.h"
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <string>

static constexpr double PI = 3.14159265358979323846;
static double rad(double g){return g*PI/180.0;}

Matrix4::Matrix4(){
    for (int i=0;i<4;++i) for (int j=0;j<4;++j) m[i][j]=(i==j)?1.0:0.0;
}

Matrix4 Matrix4::operator*(const Matrix4&o)const{
    Matrix4 r;
    for (int i=0;i<4;++i)
        for (int j=0;j<4;++j){
            double s=0;
            for (int k=0;k<4;++k) s+=m[i][k]*o.m[k][j];
            r.m[i][j]=s;
        }
    return r;
}

Vector3 Matrix4::transformPoint(const Vector3&p)const{
    double x=m[0][0]*p.x+m[0][1]*p.y+m[0][2]*p.z+m[0][3];
    double y=m[1][0]*p.x+m[1][1]*p.y+m[1][2]*p.z+m[1][3];
    double z=m[2][0]*p.x+m[2][1]*p.y+m[2][2]*p.z+m[2][3];
    return {float(x),float(y),float(z)};   // transformacoes afins: w continua 1
}

Vector3 Matrix4::transformVector(const Vector3&v)const{
    double x=m[0][0]*v.x+m[0][1]*v.y+m[0][2]*v.z;
    double y=m[1][0]*v.x+m[1][1]*v.y+m[1][2]*v.z;
    double z=m[2][0]*v.x+m[2][1]*v.y+m[2][2]*v.z;
    return {float(x),float(y),float(z)};
}

Vector3 Matrix4::transformNormal(const Vector3&n)const{
    Matrix4 inv=inverseAffine();
    // (L^-1)^T n
    double x=inv.m[0][0]*n.x+inv.m[1][0]*n.y+inv.m[2][0]*n.z;
    double y=inv.m[0][1]*n.x+inv.m[1][1]*n.y+inv.m[2][1]*n.z;
    double z=inv.m[0][2]*n.x+inv.m[1][2]*n.y+inv.m[2][2]*n.z;
    return Vec3d(x,y,z).normalized().toFloat();
}

double Matrix4::det3()const{
    return m[0][0]*(m[1][1]*m[2][2]-m[1][2]*m[2][1])
          -m[0][1]*(m[1][0]*m[2][2]-m[1][2]*m[2][0])
          +m[0][2]*(m[1][0]*m[2][1]-m[1][1]*m[2][0]);
}

Matrix4 Matrix4::inverseAffine()const{
    const double d=det3();
    if (std::fabs(d)<1e-14) throw std::runtime_error("Matriz singular (escala zero?)");
    Matrix4 r;
    // inversa da parte linear pela adjunta
    r.m[0][0]= (m[1][1]*m[2][2]-m[1][2]*m[2][1])/d;
    r.m[0][1]=-(m[0][1]*m[2][2]-m[0][2]*m[2][1])/d;
    r.m[0][2]= (m[0][1]*m[1][2]-m[0][2]*m[1][1])/d;
    r.m[1][0]=-(m[1][0]*m[2][2]-m[1][2]*m[2][0])/d;
    r.m[1][1]= (m[0][0]*m[2][2]-m[0][2]*m[2][0])/d;
    r.m[1][2]=-(m[0][0]*m[1][2]-m[0][2]*m[1][0])/d;
    r.m[2][0]= (m[1][0]*m[2][1]-m[1][1]*m[2][0])/d;
    r.m[2][1]=-(m[0][0]*m[2][1]-m[0][1]*m[2][0])/d;
    r.m[2][2]= (m[0][0]*m[1][1]-m[0][1]*m[1][0])/d;
    // translacao: -L^-1 t
    for (int i=0;i<3;++i)
        r.m[i][3]=-(r.m[i][0]*m[0][3]+r.m[i][1]*m[1][3]+r.m[i][2]*m[2][3]);
    return r;
}

bool Matrix4::isSimilarity(double&s)const{
    // L^T L deve ser s^2 I
    double g[3][3];
    for (int i=0;i<3;++i)
        for (int j=0;j<3;++j){
            g[i][j]=0;
            for (int k=0;k<3;++k) g[i][j]+=m[k][i]*m[k][j];
        }
    const double s2=(g[0][0]+g[1][1]+g[2][2])/3.0;
    if (s2<1e-14) return false;
    for (int i=0;i<3;++i)
        for (int j=0;j<3;++j)
            if (std::fabs(g[i][j]-(i==j?s2:0.0))>1e-6*s2) return false;
    s=std::sqrt(s2);
    return true;
}

// ------------------------------------------------------------------------
Matrix4 Matrix4::translation(const Vector3&t){
    Matrix4 r; r.m[0][3]=t.x; r.m[1][3]=t.y; r.m[2][3]=t.z; return r;
}

Matrix4 Matrix4::scale(double sx,double sy,double sz){
    Matrix4 r; r.m[0][0]=sx; r.m[1][1]=sy; r.m[2][2]=sz; return r;
}

Matrix4 Matrix4::scaleAbout(double sx,double sy,double sz,const Vector3&f){
    return translation(f)*scale(sx,sy,sz)*translation(-f);
}

Matrix4 Matrix4::rotationX(double g){
    const double c=std::cos(rad(g)), s=std::sin(rad(g));
    Matrix4 r;                       // y' = y c - z s ; z' = y s + z c
    r.m[1][1]=c; r.m[1][2]=-s;
    r.m[2][1]=s; r.m[2][2]= c;
    return r;
}

Matrix4 Matrix4::rotationY(double g){
    const double c=std::cos(rad(g)), s=std::sin(rad(g));
    Matrix4 r;                       // z' = z c - x s ; x' = z s + x c
    r.m[0][0]= c; r.m[0][2]=s;
    r.m[2][0]=-s; r.m[2][2]=c;
    return r;
}

Matrix4 Matrix4::rotationZ(double g){
    const double c=std::cos(rad(g)), s=std::sin(rad(g));
    Matrix4 r;                       // x' = x c - y s ; y' = x s + y c
    r.m[0][0]=c; r.m[0][1]=-s;
    r.m[1][0]=s; r.m[1][1]= c;
    return r;
}

Matrix4 Matrix4::rotationAbout(char eixo,double g,const Vector3&p){
    Matrix4 R;
    if      (eixo=='x') R=rotationX(g);
    else if (eixo=='y') R=rotationY(g);
    else if (eixo=='z') R=rotationZ(g);
    else throw std::runtime_error(std::string("Eixo de rotacao invalido: ")+eixo);
    return translation(p)*R*translation(-p);
}

Matrix4 Matrix4::rotationAxisChangeOfBasis(const Vector3&p1,const Vector3&p2,double g){
    const Vec3d w=Vec3d(p2-p1).normalized();
    if (w.length()<0.5) throw std::runtime_error("Eixo de rotacao nulo (P1 = P2)");
    // vetor auxiliar nao paralelo a w
    const Vec3d a = std::fabs(w.x)<0.9 ? Vec3d(1,0,0) : Vec3d(0,1,0);
    const Vec3d u = a.cross(w).normalized();
    const Vec3d v = w.cross(u);
    // B: colunas u, v, w (do sistema do eixo para o mundo); B^T: mundo -> eixo
    Matrix4 B, Bt;
    const Vec3d cols[3]={u,v,w};
    for (int j=0;j<3;++j){
        B.m[0][j]=cols[j].x; B.m[1][j]=cols[j].y; B.m[2][j]=cols[j].z;
        Bt.m[j][0]=cols[j].x; Bt.m[j][1]=cols[j].y; Bt.m[j][2]=cols[j].z;
    }
    // passos 1..5: T(-P1), alinhar eixo com z, Rz, desfazer alinhamento, T(P1)
    return translation(p1)*B*rotationZ(g)*Bt*translation(-p1);
}

Matrix4 Matrix4::shear(const char*plano,char dir,double gama,const Vector3&p){
    const double k=std::tan(rad(gama));
    const std::string pl(plano);
    auto idx=[](char c){return c=='x'?0:c=='y'?1:c=='z'?2:-1;};
    if (pl.size()!=2) throw std::runtime_error("Plano de cisalhamento invalido: "+pl);
    const int a=idx(pl[0]), b=idx(pl[1]), d=idx(dir);
    if (a<0||b<0||a==b||(d!=a&&d!=b))
        throw std::runtime_error("Cisalhamento invalido: plano "+pl+", direcao "+dir);
    const int outro = (d==a)? b : a;     // coordenada que causa o deslocamento
    Matrix4 S;
    S.m[d][outro]=k;                     // ex.: xy, x -> x' = x + k*y
    return translation(p)*S*translation(-p);
}

Matrix4 Matrix4::mirror(const Vector3&p0,const Vector3&nIn){
    const Vec3d n=Vec3d(nIn).normalized();
    if (n.length()<0.5) throw std::runtime_error("Espelho: normal nula");
    const double nv[3]={n.x,n.y,n.z};
    Matrix4 S;
    for (int i=0;i<3;++i)
        for (int j=0;j<3;++j)
            S.m[i][j]=(i==j?1.0:0.0)-2.0*nv[i]*nv[j];
    return translation(p0)*S*translation(-p0);
}
