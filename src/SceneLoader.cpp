#include "SceneLoader.h"
#include "Sphere.h"
#include "Plane.h"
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
