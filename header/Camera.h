#pragma once
#include "Ray.h"

// -----------------------------------------------------------------------
// Trabalho final: camera "look-at" do cap. 5.3.3 dos slides.
//   k_c  = (Eye - At)/|Eye - At|     (a camera olha para -k_c)
//   v_up = Up - Eye                   (Up e um PONTO auxiliar)
//   i_c  = (v_up x k_c)/|v_up x k_c|
//   j_c  = k_c x i_c
// A janela fica no plano z_c = -d (coordenadas de camera), de (xmin,ymin)
// a (xmax,ymax). O construtor antigo (eye, lookAt, up-VETOR, fov) continua
// igual para os alvos raytracer/tarefa1..3.
// -----------------------------------------------------------------------
class Camera{
    Vector3 eye_,lookAt_,up_,u_,v_,w_;
    float   fov_;
    float   d_    = 1.f;
    float   xmin_ = -1.f, xmax_ = 1.f, ymin_ = -1.f, ymax_ = 1.f;
public:
    // Trabalho final (cap. 5.1 e 5.8): tipo de projecao.
    //  Perspective : raios saem do olho e passam pela janela em z_c = -d.
    //  Orthographic: raios paralelos a -k, por (x, y) da janela (medida em
    //                unidades do mundo). Nas paralelas, d e o plano de corte
    //                anterior (near do glOrtho): o raio comeca em z_c = -d.
    //  Oblique     : raios paralelos a D = (-L cos a, -L sin a, -1) (camera),
    //                L = 1/tg(beta), beta = angulo entre projetor e plano;
    //                o plano por At (p0 = |Eye-At|) nao se desloca; um ponto
    //                a profundidade p aparece deslocado L*(p - p0) na direcao a.
    //                Cavaleira: beta = 45 (L = 1); cabinet: L = 1/2.
    enum class Projection{Perspective,Orthographic,Oblique};
private:
    Projection projection_ = Projection::Perspective;
    Vector3    obliqueDir_{0,0,-1};   // D em coordenadas de camera
public:
    float      obliqueBeta_ = 45.f, obliqueAlpha_ = 45.f;  // ultimos angulos dados
    Vector3 upPoint()const{return eye_+up_;}   // valido para o construtor com Up point
    float obliqueBeta ()const{return obliqueBeta_;}
    float obliqueAlpha()const{return obliqueAlpha_;}
    void setPerspective(){projection_=Projection::Perspective;}
    void setOrthographic(){projection_=Projection::Orthographic;}
    void setOblique(float betaGraus,float alphaGraus);
    Projection projection()const{return projection_;}
    const Vector3& obliqueDirection()const{return obliqueDir_;}

    Camera();
    Camera(const Vector3&,const Vector3&,const Vector3&,float);
    // eye, at, upPoint, d, xmin, xmax, ymin, ymax
    Camera(const Vector3&,const Vector3&,const Vector3&,float,float,float,float,float);
    void updateBasis();
    Vector3 getEye()const;
    Ray generateRay(int,int,int,int)const;

    // Raio primario (perspectiva) pelo centro do pixel (col, lin) de uma
    // imagem width x height; lin = 0 e a linha de cima.
    Ray primaryRay(int,int,int,int)const;
    // Raio por um ponto qualquer do pixel (fx = col + fracao, fy = lin + fracao),
    // para antialiasing por supersampling.
    Ray primaryRayAt(float fx,float fy,int width,int height)const;
    // Raio pelo ponto (x, y) da janela, conforme a projecao.
    Ray rayThroughWindow(float x,float y)const;

    const Vector3& at()const{return lookAt_;}
    const Vector3& i ()const{return u_;}
    const Vector3& j ()const{return v_;}
    const Vector3& k ()const{return w_;}
    float d   ()const{return d_;}
    float xmin()const{return xmin_;}
    float xmax()const{return xmax_;}
    float ymin()const{return ymin_;}
    float ymax()const{return ymax_;}
};
