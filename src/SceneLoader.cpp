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
#include <functional>
#include <map>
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

using MaterialMap = std::map<std::string,Material>;

// Material de um objeto: "ka(3) kd(3) ks(3) brilho" ou "use nome" (material
// declarado antes com o token "material").
static Material mat(std::istream&i,const MaterialMap&mats){
    std::string tok;
    if (!(i>>tok)) return Material();               // o chamador acusa o erro
    if (tok=="use"){
        std::string nome;
        i>>nome;
        auto it=mats.find(nome);
        if (it==mats.end()) throw std::runtime_error("Material nao declarado: "+nome);
        return it->second;
    }
    float r;
    try { r=std::stof(tok); }
    catch (const std::exception&) { throw std::runtime_error("Material: esperava numero ou 'use', veio: "+tok); }
    float g,b;
    i>>g>>b;
    Color ka(r,g,b);
    auto kd=col(i),ks=col(i);
    float n;
    i>>n;
    return Material(ka,kd,ks,n);
}

Scene SceneLoader::loadFromFile(const std::string&arquivoPrincipal){
    Scene s;

    // Camera do trabalho final: montada no fim, depois de ler todos os
    // tokens eye/at/up/d/window (em qualquer ordem).
    bool    hasEye=false,hasAt=false,hasUp=false;
    Vector3 eye,at,upPoint;
    float   d=1.f,xmin=-1.f,xmax=1.f,ymin=-1.f,ymax=1.f;

    MaterialMap mats;   // materiais nomeados (token "material")

    std::string projTipo="perspective";   // token "projection"
    float       projBeta=45.f, projAlpha=45.f;

    // Le um arquivo de cena; "include outro.txt" le outro arquivo no mesmo
    // estado (caminho relativo ao arquivo atual). Profundidade limitada.
    std::function<void(const std::string&,int)> parseFile=[&](const std::string&f,int nivel){
    if (nivel>8) throw std::runtime_error("include aninhado demais (ciclo?): "+f);
    std::ifstream in(f);
    if(!in) throw std::runtime_error("Nao abriu: "+f);
    std::string t;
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
            s.lights.push_back(std::make_shared<PointLight>(p,c));
        }
        // spotlight  posicao(3)  direcao_do_eixo(3)  abertura_graus  expoente  I(3)
        else if (t=="spotlight"){
            auto  p=v3(in),ax=v3(in);
            float ang,e;
            in>>ang>>e;
            auto  c=col(in);
            if (!in) throw std::runtime_error("Valores faltando ou invalidos apos o token: spotlight");
            s.lights.push_back(std::make_shared<SpotLight>(p,ax,ang,e,c));
        }
        // dirlight  direcao_em_que_a_luz_viaja(3)  I(3)
        else if (t=="dirlight"){
            auto D=v3(in);
            auto c=col(in);
            if (!in) throw std::runtime_error("Valores faltando ou invalidos apos o token: dirlight");
            s.lights.push_back(std::make_shared<DirectionalLight>(D,c));
        }
        // attenuation a b c  -> 1/(a + b d + c d^2) na ULTIMA luz pontual ou spot
        else if (t=="attenuation"){
            Attenuation at;
            in>>at.a>>at.b>>at.c;
            if (!in) throw std::runtime_error("Valores faltando ou invalidos apos o token: attenuation");
            if (at.a<0||at.b<0||at.c<0||at.a+at.b+at.c<=0)
                throw std::runtime_error("attenuation: coeficientes devem ser >= 0 e nao todos nulos");
            if (s.lights.empty()) throw std::runtime_error("attenuation antes de qualquer luz");
            if      (auto pl=std::dynamic_pointer_cast<PointLight>(s.lights.back())) pl->attenuation=at;
            else if (auto sl=std::dynamic_pointer_cast<SpotLight >(s.lights.back())) sl->attenuation=at;
            else throw std::runtime_error("attenuation nao se aplica a luz direcional");
        }
        else if (t=="sphere"){
            auto c=v3(in);
            float r;
            in>>r;
            auto m=mat(in,mats);                     // ka kd ks n  ou  use nome
            s.objects.push_back(std::make_shared<Sphere>(c,r,m));
        }
        // ------------------------- trabalho final -------------------------
        else if (t=="eye")   { eye=v3(in);     hasEye=true; }
        else if (t=="at")    { at=v3(in);      hasAt=true;  }
        else if (t=="up")    { upPoint=v3(in); hasUp=true;  }   // Up POINT
        else if (t=="d")     { in>>d; }
        else if (t=="window"){ in>>xmin>>xmax>>ymin>>ymax; }    // xmin xmax ymin ymax
        else if (t=="resolution"){ in>>s.width>>s.height; }
        else if (t=="epsilon")   { in>>s.epsilon; }
        else if (t=="samples")   {
            in>>s.samples;
            if (in && (s.samples<1||s.samples>8)) throw std::runtime_error("samples deve estar entre 1 e 8");
        }
        // projection perspective | orthographic | oblique beta_graus alpha_graus
        else if (t=="projection"){
            in>>projTipo;
            if (projTipo=="oblique") in>>projBeta>>projAlpha;
            else if (projTipo!="perspective"&&projTipo!="orthographic")
                throw std::runtime_error("projection deve ser perspective, orthographic ou oblique");
        }
        else if (t=="plane"){
            auto p=v3(in),nrm=v3(in);
            auto m=mat(in,mats);
            s.objects.push_back(std::make_shared<Plane>(p,nrm,m));
        }
        // material nome  ka(3) kd(3) ks(3) brilho
        else if (t=="material"){
            std::string nome;
            in>>nome;
            auto m=mat(in,mats);
            if (!in) throw std::runtime_error("Valores faltando ou invalidos no material "+nome);
            mats[nome]=m;
        }
        // texture nome_do_material arquivo.ppm planar    O(3) U(3) V(3) tamU tamV
        // texture nome_do_material arquivo.ppm spherical C(3)
        // (vale para os objetos declarados DEPOIS com "use nome")
        else if (t=="texture"){
            std::string nome, arquivo, tipo;
            in>>nome>>arquivo>>tipo;
            auto it=mats.find(nome);
            if (it==mats.end()) throw std::runtime_error("texture: material nao declarado: "+nome);
            TextureMapping mp;
            if (tipo=="planar"){
                mp.kind=TextureMapping::Planar;
                mp.origin=v3(in);
                mp.U=v3(in).normalized();
                mp.V=v3(in).normalized();
                in>>mp.sizeU>>mp.sizeV;
                if (in && (mp.sizeU<=0.f||mp.sizeV<=0.f)) throw std::runtime_error("texture: tamanhos devem ser > 0");
            }else if (tipo=="spherical"){
                mp.kind=TextureMapping::Spherical;
                mp.center=v3(in);
            }else throw std::runtime_error("texture: mapeamento deve ser planar ou spherical");
            if (!in) throw std::runtime_error("Valores faltando ou invalidos apos o token: texture");
            std::filesystem::path p(arquivo);
            if (p.is_relative()) p=std::filesystem::path(f).parent_path()/p;
            it->second.texture=std::make_shared<Texture>(Texture::fromPPM(p.string()));
            it->second.mapping=mp;
        }
        // cylinder|cone  base(x y z)  eixo(x y z)  R  H  tampa(0/1)  ka kd ks brilho
        else if (t=="cylinder"||t=="cone"){
            auto  c=v3(in),ax=v3(in);
            float r,h;
            int   capped;
            in>>r>>h>>capped;
            auto  m=mat(in,mats);
            if (!in) throw std::runtime_error("Valores faltando ou invalidos apos o token: "+t);
            if (t=="cylinder") s.objects.push_back(std::make_shared<Cylinder>(c,ax,r,h,capped!=0,m));
            else               s.objects.push_back(std::make_shared<Cone>(c,ax,r,h,capped!=0,m));
        }
        // mesh arquivo.obj ka kd ks brilho   (caminho relativo ao arquivo da cena)
        else if (t=="mesh"){
            std::string path;
            in>>path;
            auto m=mat(in,mats);
            if (!in) throw std::runtime_error("Valores faltando ou invalidos apos o token: mesh");
            std::filesystem::path p(path);
            if (p.is_relative()) p=std::filesystem::path(f).parent_path()/p;
            s.objects.push_back(std::make_shared<Mesh>(Mesh::fromOBJ(p.string(),m)));
        }
        // box min(x y z) max(x y z) ka kd ks brilho   (malha de 12 triangulos)
        else if (t=="box"){
            auto a=v3(in),b=v3(in);
            auto m=mat(in,mats);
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
        // name texto_sem_espacos   (nome do ULTIMO objeto, mostrado pelo pick)
        else if (t=="name"){
            if (s.objects.empty()) throw std::runtime_error("name antes de qualquer objeto");
            in>>s.objects.back()->name;
        }
        // noshadow   (o ULTIMO objeto nao bloqueia raios de sombra)
        else if (t=="noshadow"){
            if (s.objects.empty()) throw std::runtime_error("noshadow antes de qualquer objeto");
            s.objects.back()->castsShadow=false;
        }
        // emission nome_do_material r g b   (cor emitida; vale para objetos declarados depois)
        else if (t=="emission"){
            std::string nome;
            in>>nome;
            auto it=mats.find(nome);
            if (it==mats.end()) throw std::runtime_error("emission: material nao declarado: "+nome);
            it->second.ke=col(in);
        }
        // include arquivo.txt   (relativo ao arquivo atual)
        else if (t=="include"){
            std::string arq;
            in>>arq;
            std::filesystem::path p(arq);
            if (p.is_relative()) p=std::filesystem::path(f).parent_path()/p;
            parseFile(p.string(),nivel+1);
        }
        else throw std::runtime_error("Token desconhecido: "+t);

        if(!in) throw std::runtime_error("Valores faltando ou invalidos apos o token: "+t);
    }
    };
    parseFile(arquivoPrincipal,0);

    if (hasEye||hasAt||hasUp){
        if(!(hasEye&&hasAt&&hasUp))
            throw std::runtime_error("Camera incompleta: informe eye, at e up");
        s.camera        = Camera(eye,at,upPoint,d,xmin,xmax,ymin,ymax);
        s.hasViewCamera = true;
        if      (projTipo=="orthographic") s.camera.setOrthographic();
        else if (projTipo=="oblique")      s.camera.setOblique(projBeta,projAlpha);
    }
    if (s.width<=0||s.height<=0) throw std::runtime_error("resolution deve ser positiva");
    return s;
}
