#include "Camera.h"
#include <cmath>
#include <stdexcept>

Camera::Camera():eye_(0,0,0),lookAt_(0,0,-5),up_(0,1,0),fov_(45){updateBasis();}

Camera::Camera(const Vector3&e,const Vector3&l,const Vector3&u,float f):eye_(e),lookAt_(l),up_(u),fov_(f){updateBasis();}

Camera::Camera(const Vector3&e,const Vector3&at,const Vector3&upPoint,float d,
               float xmin,float xmax,float ymin,float ymax)
    :eye_(e),lookAt_(at),up_(upPoint-e),fov_(0),
     d_(d),xmin_(xmin),xmax_(xmax),ymin_(ymin),ymax_(ymax){
    if (d_<=0.f)                       throw std::runtime_error("Camera: d deve ser > 0");
    if (xmax_<=xmin_||ymax_<=ymin_)    throw std::runtime_error("Camera: janela invalida (xmax<=xmin ou ymax<=ymin)");
    if ((eye_-lookAt_).length()<1e-6f) throw std::runtime_error("Camera: Eye e At coincidem");
    updateBasis();
    if (u_.length()<1e-6f)             throw std::runtime_error("Camera: Up - Eye paralelo a direcao de visada");
}

void Camera::updateBasis(){
    w_ = (eye_-lookAt_).normalized();
    u_ = up_.cross(w_).normalized();
    v_ = w_.cross(u_).normalized();
}

Vector3 Camera::getEye()const{
    return eye_;
}

Ray Camera::generateRay(int px,int py,int width,int height)const{
 // STUDENT TODO 2: gerar raio primario para o centro do pixel.
    constexpr float PI = 3.14159265358979323846f;
    float  aspect      = float(width)/height;
    float  hh          = std::tan((fov_*PI/180.f)*.5f);
    float  hw          = aspect*hh;
    float  sx          = ((px+.5f)/width)*2.f - 1.f;
    float  sy          = 1.f - ((py+.5f)/height)*2.f;
    /*
    float  hj          = std::tan((fov_*PI/180.f)*.5f)*std::abs(eye_.z)*2.f;
    float  wj          = aspect*hj;
    float  deltax      = wj/width;
    float  deltay      = hj/height;
    float  cpx = -wj/2.f + deltax/2.f + px*deltax;
    float  cpy = -hj/2.f + deltay/2.f + py*deltay;
    float  cpz =  lookAt_.z;
    Vector3 dr = Vector3(cpx-eye_.x, cpy-eye_.y, cpz-eye_.z);
    return Ray(eye_,dr);
     */
    return Ray(eye_,(-w_)+u_*(sx*hw)+v_*(sy*hh));
}

Ray Camera::primaryRay(int col,int lin,int width,int height)const{
    // Centro do pixel na janela (coordenadas de camera):
    //   x = xmin + dx/2 + col*dx,   y = ymax - dy/2 - lin*dy,   z = -d
    float dx = (xmax_-xmin_)/width;
    float dy = (ymax_-ymin_)/height;
    float x  = xmin_ + dx*.5f + col*dx;
    float y  = ymax_ - dy*.5f - lin*dy;
    return rayThroughWindow(x,y);
}

Ray Camera::primaryRayAt(float fx,float fy,int width,int height)const{
    // (fx, fy) contínuos: fx = col + fracao, fy = lin + fracao (antialiasing).
    const float dx = (xmax_-xmin_)/width;
    const float dy = (ymax_-ymin_)/height;
    return rayThroughWindow(xmin_ + fx*dx, ymax_ - fy*dy);
}

Ray Camera::rayThroughWindow(float x,float y)const{
    switch (projection_){
    case Projection::Orthographic:
        // Direcao -k_c para todos os pixels. Nas projecoes paralelas, d e a
        // distancia do plano de corte anterior ("near" do glOrtho, cap. 5.8):
        // o raio comeca em z_c = -d; o que estiver antes dele nao aparece.
        return Ray(eye_ + u_*x + v_*y - w_*d_, -w_);
    case Projection::Oblique:{
        // Referencia: o plano que passa por At (profundidade p0 = |Eye-At|)
        // nao se desloca, para a cena continuar centrada ao trocar de
        // projecao. O raio passa por (x, y, -p0) e comeca no plano de corte
        // z_c = -d: origem = ref - D*(p0 - d) (D tem componente -1 em k_c).
        const float   p0  = (eye_-lookAt_).length();
        const Vector3 Dw  = u_*obliqueDir_.x + v_*obliqueDir_.y + w_*obliqueDir_.z;
        const Vector3 ref = eye_ + u_*x + v_*y - w_*p0;
        return Ray(ref - Dw*(p0-d_), Dw);
    }
    case Projection::Perspective:
    default:
        // Direcao no mundo: x*i_c + y*j_c - d*k_c
        return Ray(eye_, u_*x + v_*y - w_*d_);
    }
}

void Camera::setOblique(float betaGraus,float alphaGraus){
    if (betaGraus<=0.f||betaGraus>=90.f)
        throw std::runtime_error("Obliqua: beta (angulo projetor-plano) deve estar em (0, 90) graus");
    constexpr float PI=3.14159265358979323846f;
    const float L=1.f/std::tan(betaGraus*PI/180.f);
    const float a=alphaGraus*PI/180.f;
    obliqueDir_   = Vector3(-L*std::cos(a), -L*std::sin(a), -1.f);
    obliqueBeta_  = betaGraus;
    obliqueAlpha_ = alphaGraus;
    projection_   = Projection::Oblique;
}
