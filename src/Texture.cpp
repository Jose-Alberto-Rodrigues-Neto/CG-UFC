#include "Texture.h"
#include "Matrix4.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <string>
#include <fstream>
#include <stdexcept>

Texture::Texture(int w,int h,std::vector<Color> t):width_(w),height_(h),texels_(std::move(t)){
    if (w<=0||h<=0||int(texels_.size())!=w*h) throw std::runtime_error("Textura com tamanho invalido");
}

// Le o proximo inteiro do cabecalho PPM, pulando espacos e comentarios '#'.
static int headerInt(std::istream&in){
    int c;
    while ((c=in.peek())!=EOF){
        if (std::isspace(c)) { in.get(); continue; }
        if (c=='#') { std::string l; std::getline(in,l); continue; }
        break;
    }
    int v;
    if (!(in>>v)) throw std::runtime_error("PPM: cabecalho invalido");
    return v;
}

Texture Texture::fromPPM(const std::string&path){
    std::ifstream in(path,std::ios::binary);
    if (!in) throw std::runtime_error("Nao abriu textura: "+path);
    std::string magic;
    in>>magic;
    if (magic!="P6"&&magic!="P3") throw std::runtime_error("Textura deve ser PPM P6 ou P3: "+path);
    const int w=headerInt(in), h=headerInt(in), maxv=headerInt(in);
    if (w<=0||h<=0||maxv<=0||maxv>255) throw std::runtime_error("PPM: tamanho/maxval nao suportado: "+path);
    std::vector<Color> t(std::size_t(w)*h);
    if (magic=="P6"){
        in.get();                                  // um unico espaco apos maxval
        std::vector<unsigned char> buf(std::size_t(w)*h*3);
        if (!in.read(reinterpret_cast<char*>(buf.data()),std::streamsize(buf.size())))
            throw std::runtime_error("PPM: dados incompletos: "+path);
        for (std::size_t i=0;i<t.size();++i)
            t[i]=Color(buf[3*i]/float(maxv),buf[3*i+1]/float(maxv),buf[3*i+2]/float(maxv));
    }else{
        for (auto&c:t){
            int r,g,b;
            if (!(in>>r>>g>>b)) throw std::runtime_error("PPM: dados incompletos: "+path);
            c=Color(r/float(maxv),g/float(maxv),b/float(maxv));
        }
    }
    return Texture(w,h,std::move(t));
}

Color Texture::texel(int x,int y)const{
    x%=width_;  if (x<0) x+=width_;
    y%=height_; if (y<0) y+=height_;
    return texels_[std::size_t(y)*width_+x];
}

Color Texture::sample(float u,float v)const{
    u-=std::floor(u);
    v-=std::floor(v);
    // centros dos texels em (i+0.5)/w; v cresce para cima (linha do arquivo invertida)
    const float fx=u*width_-0.5f;
    const float fy=(1.f-v)*height_-0.5f;
    const int   x0=int(std::floor(fx)), y0=int(std::floor(fy));
    const float ax=fx-x0, ay=fy-y0;
    const Color c00=texel(x0,y0),   c10=texel(x0+1,y0);
    const Color c01=texel(x0,y0+1), c11=texel(x0+1,y0+1);
    return (c00*(1-ax)+c10*ax)*(1-ay)+(c01*(1-ax)+c11*ax)*ay;
}

void TextureMapping::uv(const Vector3&p,float&u,float&v)const{
    if (kind==Planar){
        const Vector3 d=p-origin;
        u=d.dot(U)/sizeU;
        v=d.dot(V)/sizeV;
    }else{
        constexpr float PI=3.14159265358979323846f;
        const Vector3 n=(p-center).normalized();
        const float x=n.dot(ref), y=n.dot(pole), z=n.dot(ref.cross(pole));
        u=0.5f+std::atan2(z,x)/(2.f*PI);
        v=0.5f+std::asin(std::clamp(y,-1.f,1.f))/PI;
    }
}

void TextureMapping::transform(const Matrix4&M){
    if (kind==Planar){
        origin=M.transformPoint(origin);
        const Vector3 u=M.transformVector(U), v=M.transformVector(V);
        sizeU*=u.length(); sizeV*=v.length();   // a escala estica a textura junto
        U=u.normalized();  V=v.normalized();
    }else{
        center=M.transformPoint(center);
        pole=M.transformVector(pole).normalized();
        ref =M.transformVector(ref ).normalized();
    }
}
