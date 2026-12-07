#include "Renderer.h"
#include <limits>
#include <cmath>
#include <iostream>


bool Renderer::closestHit(const Scene&s,const Ray&r,HitRecord&hit)const{
    // STUDENT TODO 3: escolher a intersecao mais proxima.
    bool  found   = false;
    float closest = std::numeric_limits<float>::infinity();
    
    for(const auto&o:s.objects){
        HitRecord h;
        if(o->intersect(r,eps_,closest,h)){
            found   = true;
            closest = h.t;
            hit     = h;
        }
    }
    return found;
}

bool Renderer::isInShadow(const Scene&s,const Vector3&p,const Vector3&n,const LightSample&l)const{
 // STUDENT TODO 4: raio de sombra.
    // Vale para os tres tipos: a pontual e o spot dao a distancia ate a
    // fonte; a direcional da distancia infinita (qualquer objeto bloqueia).
    Ray   sr(p+n*eps_,l.L);
    float tMax = std::isfinite(l.distance) ? l.distance-eps_
                                           : std::numeric_limits<float>::infinity();
    for (const auto&o:s.objects){
        if (!o->castsShadow) continue;     // ex.: bulbo de uma lampada
        HitRecord h;
        if(o->intersect(sr,eps_,tMax,h)) return true;
    }
    return false;
}

Color Renderer::shade(const Scene&s, const Ray& r, const HitRecord& h)const{
 // STUDENT TODO 5: modelo de Phong (ambiente + difusa + especular).
    const Material&m = *h.material;
    // kaAt/kdAt devolvem ka/kd quando o material nao tem textura.
    const Color ka   = m.kaAt(h.point);
    const Color kd   = m.kdAt(h.point);
    Color out        = ka*s.ambientLight + m.ke;     // ke = emissao (0 por padrao)
    Vector3 N        = h.normal.normalized();
    Vector3 V        = (-r.direction).normalized();
    
    for (const auto&light:s.lights){
        LightSample l;
        if (!light->illuminate(h.point,l)) continue;   // ex.: fora do cone do spot
        const Vector3 L     = l.L;
        const float   ndotl = N.dot(L);
        // Fonte atras da superficie: nem difusa nem especular (antes o
        // especular podia "vazar" quando n.l < 0).
        if (ndotl<=0.f) continue;
        if (isInShadow(s,h.point,N,l)) continue;
        Color   diff  = (kd*l.intensity)*ndotl;
        Vector3 R     = (2.f*ndotl*N - L).normalized();
        float   rv    = std::max(0.f,R.dot(V));
        Color   spec  = (m.ks*l.intensity)*std::pow(rv,m.shininess);
        out          += diff + spec;
    }
    return out.clamped();
}
void Renderer::render(const Scene&s,Framebuffer&fb)const{
 // STUDENT TODO 6: loop sobre pixels.
    float wj = s.janela.getJanela().x; //2.f;
    float hj = s.janela.getJanela().y; //2.f;
    float delx = wj/fb.width();
    float dely = hj/fb.height();
    
    Vector3 cm;
    Vector3 dr;
    
    cm.z = s.janela.getJanela().z; //-3.f;
    std::cout << " H " << fb.height() << std::endl;
    std::cout << " W " << fb.width() << std::endl;
    
    for (int y=0; y<fb.height();++y)
    {
        cm.y = hj/2 - dely/2.f - dely*y;
        
        for(int x=0;x<fb.width();++x){
            cm.x = -wj/2.f + delx/2.f + delx*x;
            dr = cm - s.camera.getEye();
            dr = dr.normalized();
            //Ray       r = s.camera.generateRay(x,y,fb.width(),fb.height());
            Ray r = Ray(s.camera.getEye(), dr);
            
            HitRecord h;
            fb.setPixel(x,y,closestHit(s,r,h)?shade(s,r,h):s.background);
        }
    }
}

Renderer::PickResult Renderer::pick(const Scene&s,int col,int lin,int width,int height)const{
    PickResult r;
    if (col<0||lin<0||col>=width||lin>=height) return r;
    const Ray ray=s.camera.primaryRay(col,lin,width,height);
    if (!closestHit(s,ray,r.record)) return r;
    r.hit=true;
    for (std::size_t k=0;k<s.objects.size();++k)
        if (s.objects[k].get()==r.record.object){ r.index=int(k); break; }
    return r;
}

void Renderer::renderWithCamera(const Scene&s,Framebuffer&fb)const{
    // Cada linha e independente (Renderer e Scene so sao lidos; cada pixel
    // e escrito por uma unica iteracao): paraleliza com OpenMP se houver.
    #pragma omp parallel for schedule(dynamic,4)
    for (int lin=0; lin<fb.height(); ++lin){
        for (int col=0; col<fb.width(); ++col){
            if (s.samples<=1){
                // um raio pelo centro do pixel (caminho original)
                Ray       r = s.camera.primaryRay(col,lin,fb.width(),fb.height());
                HitRecord h;
                fb.setPixel(col,lin,closestHit(s,r,h)?shade(s,r,h):s.background);
                continue;
            }
            // Antialiasing: grade n x n de sub-pixels, media das cores.
            const int n=s.samples;
            Color soma;
            for (int a=0;a<n;++a)
                for (int b=0;b<n;++b){
                    Ray r = s.camera.primaryRayAt(col+(b+.5f)/n, lin+(a+.5f)/n, fb.width(), fb.height());
                    HitRecord h;
                    soma += closestHit(s,r,h)?shade(s,r,h):s.background;
                }
            fb.setPixel(col,lin,soma*(1.f/float(n*n)));
        }
    }
}
