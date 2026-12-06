#include "SceneLoader.h"
#include "Sphere.h"
#include "Plane.h"
#include "Cylinder.h"
#include "Cone.h"
#include "Mesh.h"
#include "Matrix4.h"
#include "Quaternion.h"
#include <filesystem>
#include <fstream>
#include <stdexcept>

static Vector3 v3(std::istream&i){
    float x,y,z;
    i>>x>>y>>z;
    return{x,y,z};
}

static Color col(std::istream&i){
    float r,g,b;
    i>>r>>g>>b;
    return{r,g,b};
}

// ka kd ks brilho
static Material mat(std::istream&i){
    auto ka=col(i),kd=col(i),ks=col(i);
    float n;
    i>>n;
    return Material(ka,kd,ks,n);
}

Scene SceneLoader::loadFromFile(const std::string&f){
    std::ifstream in(f);
    if(!in) throw std::runtime_error("Nao abriu: "+f);
    Scene s;
    std::string t;

    // Camera do trabalho final: montada no fim, depois de ler todos os
    // tokens eye/at/up/d/window (em qualquer ordem).
    bool    hasEye=false,hasAt=false,hasUp=false;
    Vector3 eye,at,upPoint;
    float   d=1.f,xmin=-1.f,xmax=1.f,ymin=-1.f,ymax=1.f;

    while(in>>t){
        if(t[0] == '#'){
            std::string line;
            std::getline(in,line);
            continue;
        }
        
        if(t=="camera"){
            auto  e=v3(in),l=v3(in),u=v3(in);
            float fov;
            in>>fov;
            s.camera = Camera(e,l,u,fov);
        }
        else if(t=="janela"){
            auto  j=v3(in);
            s.janela = Janela(j);
        }
        else if (t=="ambient")    s.ambientLight = col(in);
        else if (t=="background") s.background   = col(in);
        else if (t=="light"){
            auto p=v3(in);
            auto c=col(in);
            s.lights.emplace_back(p,c);
        }else if (t=="sphere"){
            auto c=v3(in);
            float r;
            in>>r;
            auto ka=col(in),kd=col(in),ks=col(in);
            float n;
            in>>n;
            s.objects.push_back(std::make_shared<Sphere>(c,r,Material(ka,kd,ks,n)));
        }
        // ------------------------- trabalho final -------------------------
        else if (t=="eye")   { eye=v3(in);     hasEye=true; }
        else if (t=="at")    { at=v3(in);      hasAt=true;  }
        else if (t=="up")    { upPoint=v3(in); hasUp=true;  }   // Up POINT
        else if (t=="d")     { in>>d; }
        else if (t=="window"){ in>>xmin>>xmax>>ymin>>ymax; }    // xmin xmax ymin ymax
        else if (t=="resolution"){ in>>s.width>>s.height; }
        else if (t=="epsilon")   { in>>s.epsilon; }
        else if (t=="plane"){
            auto p=v3(in),nrm=v3(in);
            auto ka=col(in),kd=col(in),ks=col(in);
            float n;
            in>>n;
            s.objects.push_back(std::make_shared<Plane>(p,nrm,Material(ka,kd,ks,n)));
        }
        // cylinder|cone  base(x y z)  eixo(x y z)  R  H  tampa(0/1)  ka kd ks brilho
        else if (t=="cylinder"||t=="cone"){
            auto  c=v3(in),ax=v3(in);
            float r,h;
            int   capped;
            in>>r>>h>>capped;
            auto  m=mat(in);
            if (!in) throw std::runtime_error("Valores faltando ou invalidos apos o token: "+t);
            if (t=="cylinder") s.objects.push_back(std::make_shared<Cylinder>(c,ax,r,h,capped!=0,m));
            else               s.objects.push_back(std::make_shared<Cone>(c,ax,r,h,capped!=0,m));
        }
        // mesh arquivo.obj ka kd ks brilho   (caminho relativo ao arquivo da cena)
        else if (t=="mesh"){
            std::string path;
            in>>path;
            auto m=mat(in);
            if (!in) throw std::runtime_error("Valores faltando ou invalidos apos o token: mesh");
            std::filesystem::path p(path);
            if (p.is_relative()) p=std::filesystem::path(f).parent_path()/p;
            s.objects.push_back(std::make_shared<Mesh>(Mesh::fromOBJ(p.string(),m)));
        }
        // box min(x y z) max(x y z) ka kd ks brilho   (malha de 12 triangulos)
        else if (t=="box"){
            auto a=v3(in),b=v3(in);
            auto m=mat(in);
            if (!in) throw std::runtime_error("Valores faltando ou invalidos apos o token: box");
            s.objects.push_back(std::make_shared<Mesh>(Mesh::box(a,b,m)));
        }
        // --------------- transformacoes (aplicadas ao ULTIMO objeto) ---------------
        else if (t=="translate"||t=="scale"||t=="rotate"||t=="rotate_axis"||
                 t=="shear"||t=="mirror"){
            if (s.objects.empty()) throw std::runtime_error(t+" antes de qualquer objeto");
            Matrix4 M;
            if (t=="translate"){                       // tx ty tz
                M=Matrix4::translation(v3(in));
            }else if (t=="scale"){                     // sx sy sz  ponto_fixo(x y z)
                auto f3=v3(in), fixo=v3(in);
                M=Matrix4::scaleAbout(f3.x,f3.y,f3.z,fixo);
            }else if (t=="rotate"){                    // x|y|z  graus  pivo(x y z)
                std::string eixo; float g;
                in>>eixo>>g;
                auto pivo=v3(in);
                if (eixo.size()!=1) throw std::runtime_error("rotate: eixo deve ser x, y ou z");
                M=Matrix4::rotationAbout(eixo[0],g,pivo);
            }else if (t=="rotate_axis"){               // graus  P1  P2  quat|base
                float g; in>>g;
                auto p1=v3(in), p2=v3(in);
                std::string metodo; in>>metodo;
                if      (metodo=="quat") M=Quaternion::rotationAxis(p1,p2,g);
                else if (metodo=="base") M=Matrix4::rotationAxisChangeOfBasis(p1,p2,g);
                else throw std::runtime_error("rotate_axis: metodo deve ser quat ou base");
            }else if (t=="shear"){                     // xy|xz|yz  direcao  graus  pivo
                std::string plano, dir; float g;
                in>>plano>>dir>>g;
                auto pivo=v3(in);
                if (dir.size()!=1) throw std::runtime_error("shear: direcao deve ser x, y ou z");
                M=Matrix4::shear(plano.c_str(),dir[0],g,pivo);
            }else{                                     // mirror  P0  normal
                auto p0=v3(in), n=v3(in);
                M=Matrix4::mirror(p0,n);
            }
            if (!in) throw std::runtime_error("Valores faltando ou invalidos apos o token: "+t);
            s.objects.back()->transform(M);
        }
        else throw std::runtime_error("Token desconhecido: "+t);

        if(!in) throw std::runtime_error("Valores faltando ou invalidos apos o token: "+t);
    }

    if (hasEye||hasAt||hasUp){
        if(!(hasEye&&hasAt&&hasUp))
            throw std::runtime_error("Camera incompleta: informe eye, at e up");
        s.camera        = Camera(eye,at,upPoint,d,xmin,xmax,ymin,ymax);
        s.hasViewCamera = true;
    }
    if (s.width<=0||s.height<=0) throw std::runtime_error("resolution deve ser positiva");
    return s;
}
