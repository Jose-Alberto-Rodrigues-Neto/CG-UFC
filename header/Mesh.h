#pragma once
#include <array>
#include <string>
#include <vector>
#include "Object.h"

// Malha de triangulos: lista de vertices + lista de faces (indices).
// Intersecao por Moller-Trumbore (em double), com teste previo contra a
// caixa envolvente. Normal por face (flat), voltada para o lado do raio.
class Mesh: public Object{
    std::vector<Vector3>            vertices_;
    std::vector<std::array<int,3>>  faces_;
    Material                        material_;
    Vector3                         bbMin_, bbMax_;

    void updateBounds();
public:
    Mesh(std::vector<Vector3> vertices,std::vector<std::array<int,3>> faces,
         const Material&);

    // OBJ simples: linhas "v x y z" e "f i j k ..." (indices a partir de 1,
    // aceita "i/t/n", "i//n" e indices negativos; poligonos viram leque).
    static Mesh fromOBJ(const std::string& path,const Material&);
    // Paralelepipedo alinhado aos eixos de min a max (12 triangulos).
    static Mesh box(const Vector3& min,const Vector3& max,const Material&);

    const std::vector<Vector3>&           vertices()const{return vertices_;}
    const std::vector<std::array<int,3>>& faces()const{return faces_;}

    bool intersect(const Ray&,float,float,HitRecord&)const override;
    bool bounds(Vector3& mn,Vector3& mx)const override{mn=bbMin_;mx=bbMax_;return true;}
    const char* typeName()const override{return "malha";}
    Material* materialPtr()override{return &material_;}
    // Qualquer transformacao afim: aplica a matriz a cada vertice.
    void transform(const Matrix4&M)override{
        for (auto&v:vertices_) v=M.transformPoint(v);
        updateBounds();
        material_.mapping.transform(M);   // a textura acompanha o objeto
    }
};
