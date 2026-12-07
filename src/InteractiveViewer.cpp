#define GL_SILENCE_DEPRECATION
#include "InteractiveViewer.h"

#include <GLFW/glfw3.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <vector>

#include "Framebuffer.h"
#include "Matrix4.h"
#include "Renderer.h"
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl2.h"

namespace {

constexpr int PAINEL = 420;   // largura do painel de controles (unidades da janela)

// Textos da interface sem acentos: a fonte padrao do ImGui so tem ASCII.

struct Estado{
    Scene&    scene;
    Renderer  renderer;
    Framebuffer fb;
    std::vector<std::shared_ptr<Light>> todasLuzes;
    std::vector<char> luzLigada;           // vector<bool> nao funciona com Checkbox
    bool      sujo = true;
    double    tempoRender = 0;
    // Antialiasing: desligado durante a interacao (1 raio por pixel); ligado,
    // usa o "samples" da cena (ou 3 se a cena nao definir).
    int       samplesFinal = 3;
    bool      antialias = false;
    std::string mensagem;

    // camera editavel
    float eye[3], at[3], up[3], d, janela[4], beta, alpha;
    int   proj = 0;                        // 0 perspectiva, 1 ortografica, 2 obliqua

    // pick
    Renderer::PickResult escolhido;
    int   colClique = -1, linClique = -1;
    float trans[3] = {0, 0, 0};
    float angulo = 15.f;
    int   eixoGiro = 1;                    // 0 x, 1 y, 2 z
    float fatorEscala = 1.1f;

    explicit Estado(Scene& s):scene(s),fb(s.width,s.height),todasLuzes(s.lights),
        luzLigada(s.lights.size(),1){
        renderer.setEpsilon(s.epsilon);
        if (s.samples>1) samplesFinal=s.samples;
        const Camera& c=s.camera;
        const Vector3 e=c.getEye(), a=c.at(), u=c.upPoint();
        eye[0]=e.x; eye[1]=e.y; eye[2]=e.z;
        at[0]=a.x;  at[1]=a.y;  at[2]=a.z;
        up[0]=u.x;  up[1]=u.y;  up[2]=u.z;
        d=c.d(); janela[0]=c.xmin(); janela[1]=c.xmax(); janela[2]=c.ymin(); janela[3]=c.ymax();
        beta=c.obliqueBeta(); alpha=c.obliqueAlpha();
        proj = c.projection()==Camera::Projection::Orthographic ? 1
             : c.projection()==Camera::Projection::Oblique      ? 2 : 0;
    }

    // Reconstroi a camera a partir dos campos; se for invalida, mantem a anterior.
    void aplicarCamera(){
        try{
            Camera c({eye[0],eye[1],eye[2]},{at[0],at[1],at[2]},{up[0],up[1],up[2]},
                     d,janela[0],janela[1],janela[2],janela[3]);
            if (proj==1) c.setOrthographic();
            if (proj==2) c.setOblique(beta,alpha);
            scene.camera=c;
            mensagem.clear();
            sujo=true;
        }catch(const std::exception&e){
            mensagem=std::string("Camera invalida: ")+e.what();
        }
    }

    void renderizar(){
        scene.lights.clear();
        for (std::size_t k=0;k<todasLuzes.size();++k)
            if (luzLigada[k]) scene.lights.push_back(todasLuzes[k]);
        scene.samples = antialias ? samplesFinal : 1;
        const auto t0=std::chrono::steady_clock::now();
        renderer.renderWithCamera(scene,fb);
        tempoRender=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
        // o pick guardado aponta para o objeto, que pode ter mudado de lugar:
        // refaz o pick no mesmo pixel
        if (colClique>=0) escolhido=renderer.pick(scene,colClique,linClique,fb.width(),fb.height());
        sujo=false;
    }

    void pick(int col,int lin){
        colClique=col; linClique=lin;
        escolhido=renderer.pick(scene,col,lin,fb.width(),fb.height());
        if (escolhido.hit){
            const Object& o=*scene.objects[escolhido.index];
            std::printf("pick (%d, %d): objeto %d '%s' (%s), t = %.3f, ponto (%.2f, %.2f, %.2f)\n",
                        col,lin,escolhido.index,o.name.c_str(),o.typeName(),escolhido.record.t,
                        escolhido.record.point.x,escolhido.record.point.y,escolhido.record.point.z);
        }else{
            std::printf("pick (%d, %d): nenhum objeto\n",col,lin);
        }
        std::fflush(stdout);
    }

    void transformarEscolhido(const Matrix4& M){
        if (!escolhido.hit) return;
        try{
            scene.objects[escolhido.index]->transform(M);
            mensagem.clear();
            sujo=true;
        }catch(const std::exception&e){
            mensagem=e.what();
        }
    }

    Vector3 centroEscolhido()const{
        Vector3 mn,mx;
        if (scene.objects[escolhido.index]->bounds(mn,mx)) return (mn+mx)*0.5f;
        return escolhido.record.point;
    }
};

void painelCamera(Estado& st){
    if (!ImGui::CollapsingHeader("Camera",ImGuiTreeNodeFlags_DefaultOpen)) return;
    bool mudou=false;
    mudou|=ImGui::DragFloat3("Eye",st.eye,1.f);
    mudou|=ImGui::DragFloat3("At",st.at,1.f);
    mudou|=ImGui::DragFloat3("Up (ponto)",st.up,1.f);
    mudou|=ImGui::DragFloat("d (dist. focal)",&st.d,0.5f,0.1f,10000.f);
    mudou|=ImGui::DragFloat4("xmin xmax ymin ymax",st.janela,0.5f);
    if (ImGui::Button("Zoom in (janela x0.8)")){ for (float&w:st.janela) w*=0.8f; mudou=true; }
    ImGui::SameLine();
    if (ImGui::Button("Zoom out (x1.25)")){ for (float&w:st.janela) w*=1.25f; mudou=true; }
    const char* nomes[]={"Perspectiva","Ortografica","Obliqua"};
    mudou|=ImGui::Combo("Projecao",&st.proj,nomes,3);
    if (st.proj==2){
        mudou|=ImGui::SliderFloat("beta (projetor x plano)",&st.beta,5.f,85.f,"%.1f graus");
        mudou|=ImGui::SliderFloat("alpha (direcao)",&st.alpha,0.f,360.f,"%.0f graus");
        if (ImGui::Button("Cavaleira (45)")){ st.beta=45.f; mudou=true; }
        ImGui::SameLine();
        if (ImGui::Button("Cabinet (tg = 2)")){ st.beta=63.434949f; mudou=true; }
    }
    if (mudou) st.aplicarCamera();
}

void painelLuzes(Estado& st){
    if (!ImGui::CollapsingHeader("Luzes",ImGuiTreeNodeFlags_DefaultOpen)) return;
    float amb[3]={st.scene.ambientLight.r,st.scene.ambientLight.g,st.scene.ambientLight.b};
    if (ImGui::ColorEdit3("Ambiente",amb)){ st.scene.ambientLight=Color(amb[0],amb[1],amb[2]); st.sujo=true; }
    for (std::size_t k=0;k<st.todasLuzes.size();++k){
        char rotulo[64];
        std::snprintf(rotulo,sizeof rotulo,"Luz %zu (%s)",k,st.todasLuzes[k]->typeName());
        bool on=st.luzLigada[k]!=0;
        if (ImGui::Checkbox(rotulo,&on)){ st.luzLigada[k]=on; st.sujo=true; }
    }
}

void painelSelecao(Estado& st){
    if (!ImGui::CollapsingHeader("Selecao (pick)",ImGuiTreeNodeFlags_DefaultOpen)) return;
    if (!st.escolhido.hit){
        ImGui::TextWrapped("Clique em um objeto da imagem.");
        return;
    }
    Object& o=*st.scene.objects[st.escolhido.index];
    const HitRecord& h=st.escolhido.record;
    ImGui::Text("Objeto %d: %s", st.escolhido.index, o.name.empty()? "(sem nome)" : o.name.c_str());
    ImGui::Text("Tipo: %s", o.typeName());
    ImGui::Text("Pixel (%d, %d)   t = %.3f", st.colClique, st.linClique, h.t);
    ImGui::Text("Ponto  (%.2f, %.2f, %.2f)", h.point.x, h.point.y, h.point.z);
    ImGui::Text("Normal (%.3f, %.3f, %.3f)", h.normal.x, h.normal.y, h.normal.z);

    if (Material* m=o.materialPtr()){
        ImGui::SeparatorText("Material");
        bool mudou=false;
        mudou|=ImGui::ColorEdit3("ka",&m->ka.r);
        mudou|=ImGui::ColorEdit3("kd",&m->kd.r);
        mudou|=ImGui::ColorEdit3("ks",&m->ks.r);
        mudou|=ImGui::DragFloat("brilho",&m->shininess,1.f,1.f,1000.f);
        if (m->texture) ImGui::TextDisabled("(com textura: ka e kd multiplicam a imagem)");
        if (mudou) st.sujo=true;
    }

    ImGui::SeparatorText("Transformar");
    ImGui::DragFloat3("deslocamento",st.trans,0.5f);
    if (ImGui::Button("Transladar"))
        st.transformarEscolhido(Matrix4::translation({st.trans[0],st.trans[1],st.trans[2]}));
    const char* eixos[]={"x","y","z"};
    ImGui::Combo("eixo",&st.eixoGiro,eixos,3);
    ImGui::SliderFloat("angulo",&st.angulo,-180.f,180.f,"%.0f graus");
    if (ImGui::Button("Girar (pivo = centro do objeto)"))
        st.transformarEscolhido(Matrix4::rotationAbout("xyz"[st.eixoGiro],st.angulo,st.centroEscolhido()));
    ImGui::SliderFloat("fator",&st.fatorEscala,0.5f,2.f);
    if (ImGui::Button("Escala uniforme (centro fixo)")){
        const float f=st.fatorEscala;
        st.transformarEscolhido(Matrix4::scaleAbout(f,f,f,st.centroEscolhido()));
    }
}

void salvarJanela(int w,int h,const std::string& path){
    std::vector<unsigned char> px(std::size_t(w)*h*3);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    glReadBuffer(GL_BACK);
    glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,px.data());
    std::ofstream out(path,std::ios::binary);
    if (!out) throw std::runtime_error("Nao abriu para escrita: "+path);
    out<<"P6\n"<<w<<" "<<h<<"\n255\n";
    for (int y=h-1;y>=0;--y)              // OpenGL le de baixo para cima
        out.write(reinterpret_cast<const char*>(&px[std::size_t(y)*w*3]),std::streamsize(w)*3);
}

} // namespace

void InteractiveViewer::run(Scene& scene,const std::string& titulo,const Options& op){
    if (!glfwInit()) throw std::runtime_error("Could not initialize GLFW.");
    glfwWindowHint(GLFW_RESIZABLE,GLFW_FALSE);
    if (!op.screenshot.empty()) glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
    const int W=scene.width, H=scene.height;
    const int winW=W+PAINEL, winH=std::max(H,720);
    GLFWwindow* win=glfwCreateWindow(winW,winH,titulo.c_str(),nullptr,nullptr);
    if (!win){ glfwTerminate(); throw std::runtime_error("Could not create GLFW window."); }
    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename=nullptr;           // nao grava imgui.ini
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(win,true);
    ImGui_ImplOpenGL2_Init();

    Estado st(scene);
    int quadros=0;

    while (!glfwWindowShouldClose(win)){
        glfwPollEvents();
        if (glfwGetKey(win,GLFW_KEY_ESCAPE)==GLFW_PRESS) glfwSetWindowShouldClose(win,GLFW_TRUE);

        if (st.sujo) st.renderizar();
        if (quadros==0 && op.clickCol>=0) st.pick(op.clickCol,op.clickLin);

        ImGui_ImplOpenGL2_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // clique na imagem (fora dos paineis) = pick
        ImGuiIO& io=ImGui::GetIO();
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !io.WantCaptureMouse){
            const int col=int(io.MousePos.x), lin=int(io.MousePos.y);
            if (col>=0 && col<W && lin>=0 && lin<H) st.pick(col,lin);
        }

        ImGui::SetNextWindowPos(ImVec2(float(W),0));
        ImGui::SetNextWindowSize(ImVec2(float(PAINEL),float(winH)));
        ImGui::Begin("Controles",nullptr,ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoCollapse);
        ImGui::Text("Ray casting %d x %d: %.2f s", W, H, st.tempoRender);
        char rotuloAA[64];
        std::snprintf(rotuloAA,sizeof rotuloAA,"Antialiasing (%dx%d raios/pixel, lento)",st.samplesFinal,st.samplesFinal);
        if (ImGui::Checkbox(rotuloAA,&st.antialias)) st.sujo=true;
        if (ImGui::Button("Salvar imagem (PPM)")){
            try{
                std::filesystem::path p(op.savePath);
                if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path());
                st.fb.savePPM(op.savePath);
                st.mensagem="Salva em "+op.savePath;
            }catch(const std::exception&e){ st.mensagem=e.what(); }
        }
        if (!st.mensagem.empty()) ImGui::TextWrapped("%s",st.mensagem.c_str());
        painelCamera(st);
        painelLuzes(st);
        painelSelecao(st);
        ImGui::End();

        // marca o pixel escolhido
        if (st.colClique>=0 && st.escolhido.hit){
            ImGui::GetForegroundDrawList()->AddCircle(ImVec2(st.colClique+0.5f,st.linClique+0.5f),7.f,
                                                      IM_COL32(255,60,60,255),0,2.f);
        }
        ImGui::Render();

        // imagem do ray casting em (0,0) .. (W,H) da janela (como no Display)
        int fbw,fbh;
        glfwGetFramebufferSize(win,&fbw,&fbh);
        const float sx=float(fbw)/winW, sy=float(fbh)/winH;
        glViewport(0,0,fbw,fbh);
        glClearColor(0.08f,0.08f,0.09f,1.f);
        glClear(GL_COLOR_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION); glLoadIdentity();
        glOrtho(0.0,winW,winH,0.0,-1.0,1.0);
        glMatrixMode(GL_MODELVIEW);  glLoadIdentity();
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_LIGHTING);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1);
        glRasterPos2i(0,0);
        glPixelZoom(sx,-sy);
        glDrawPixels(W,H,GL_RGB,GL_UNSIGNED_BYTE,st.fb.data());
        glPixelZoom(1.f,1.f);

        ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());

        ++quadros;
        if (!op.screenshot.empty() && quadros>=4){
            salvarJanela(fbw,fbh,op.screenshot);   // antes do swap: le o back buffer
            glfwSetWindowShouldClose(win,GLFW_TRUE);
        }
        glfwSwapBuffers(win);
    }

    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(win);
    glfwTerminate();
}
