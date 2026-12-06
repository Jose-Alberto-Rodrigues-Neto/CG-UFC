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
