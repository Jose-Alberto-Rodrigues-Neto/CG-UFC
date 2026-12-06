#pragma once
#include "Vector3.h"

// Matriz 4x4 em coordenadas homogeneas (cap. 4.7 dos slides), em double.
// Convencao: pontos sao colunas, P' = M P. A composicao A*B aplica B
// primeiro e depois A.
class Matrix4{
public:
    double m[4][4];

    Matrix4();                                   // identidade
    Matrix4 operator*(const Matrix4&)const;

    Vector3 transformPoint (const Vector3&)const; // w = 1 (sofre translacao)
    Vector3 transformVector(const Vector3&)const; // w = 0 (direcoes)
    Vector3 transformNormal(const Vector3&)const; // (L^-1)^T n, normalizada

    double  det3()const;                          // determinante da parte linear
    Matrix4 inverseAffine()const;                 // inversa de [L t; 0 1]
    // true se a parte linear for s*Q com Q ortogonal (rotacao/espelho e
    // escala uniforme): esferas, cilindros e cones continuam do mesmo tipo.
    bool    isSimilarity(double& s)const;

    // ------------------- transformacoes basicas -------------------
    static Matrix4 translation(const Vector3&);
    static Matrix4 scale(double sx,double sy,double sz);
    static Matrix4 scaleAbout(double sx,double sy,double sz,const Vector3& fixo);
    static Matrix4 rotationX(double graus);
    static Matrix4 rotationY(double graus);
    static Matrix4 rotationZ(double graus);
    // Rotacao em torno de um eixo paralelo a x/y/z passando pelo pivo.
    static Matrix4 rotationAbout(char eixo,double graus,const Vector3& pivo);
    // Rotacao em torno do eixo P1->P2 por mudanca de sistema de coordenadas
    // (cap. 4.8.4): T(P1) * B * Rz(theta) * B^T * T(-P1), B = [u v w], w = eixo.
    static Matrix4 rotationAxisChangeOfBasis(const Vector3& p1,const Vector3& p2,double graus);
    // Cisalhamento (cap. 4.7.4): plano "xy","xz","yz"; direcao = um dos dois
    // eixos do plano. Ex.: plano xy, direcao x -> x' = x + tg(gama)*y.
    // Feito em torno do pivo (o pivo nao se move).
    static Matrix4 shear(const char* plano,char direcao,double gamaGraus,const Vector3& pivo);
    // Espelho em relacao ao plano que passa por P0 com normal n (cap. 4.7.5):
    // T(P0) * (I - 2 n n^T) * T(-P0).
    static Matrix4 mirror(const Vector3& p0,const Vector3& n);
};
