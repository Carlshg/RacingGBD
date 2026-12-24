// Capture the real title view, chase camera and menu graphics offscreen.
// Run with make artwork. Uses the game's geometry, shaders and font atlas.
#include "../src/ui.hpp"
#include <cassert>

void saveFrame(const char* name,int w,int h,bool transparent=false){
    vector<u8> pixels(w*h*4);
    glReadPixels(0,0,w,h,0x1908,0x1401,pixels.data());
    assert(glGetError()==0);
    FILE* file=fopen(fmt("build/%s.pam",name).c_str(),"wb");
    assert(file);
    fprintf(file,"P7\nWIDTH %d\nHEIGHT %d\nDEPTH 4\nMAXVAL 255\nTUPLTYPE RGB_ALPHA\nENDHDR\n",w,h);
    for(int y=h-1;y>=0;y--){
        u8* row=&pixels[y*w*4];
        for(int x=0;x<w;x++){
            u8* p=row+x*4;
            if(!transparent)p[3]=255;
            else if(p[3])for(int c=0;c<3;c++)p[c]=std::min(255,(p[c]*255+p[3]/2)/p[3]);
        }
        fwrite(row,4,w,file);
    }
    fclose(file);
}
void overlay(Hud& hud,int w,int h,float x,float y,float zoom){
    using Blend=void(*)(u32,u32,u32,u32);
    auto blend=reinterpret_cast<Blend>(SDL_GL_GetProcAddress("glBlendFuncSeparate"));
    glViewport(0,0,w,h);glEnable(GL_BLEND);
    blend(0x302,0x303,1,0x303);
    for(auto& v:hud.m.v)v.p=xy(640-w*.5f+x+v.p.x*zoom,400-h*.5f+y+v.p.y*zoom);
    hud.shapes.upload(hud.m,true);
    glUseProgram(hud.prog);
    uniform(hud.prog,"scale",V{2.f/w,2.f/h,1});
    hud.shapes.draw();
}
int main(){
    SDL_SetMainReady();
    if(SDL_Init(0x20))return 1;
    SDL_GL_SetAttribute(17,3);SDL_GL_SetAttribute(18,3);SDL_GL_SetAttribute(21,1);
    SDL_GL_SetAttribute(6,24);SDL_GL_SetAttribute(3,8);
    auto window=SDL_CreateWindow("Kaze Drive",0,0,1920,1200,SDL_OPENGL);
    if(!window||!SDL_GL_CreateContext(window)||!loadGL())return 1;
    Game g;Renderer r(g.map);Hud hud;
    g.user.quality=EXTREME;
    g.mode=TITLE;
    r.width=1920;r.heightPx=620;r.render(g);saveFrame("hero",1920,620);
    r.width=1840;r.heightPx=860;r.render(g);
    hud.shadeLeft(340);hud.wordmark();
    overlay(hud,1840,860,-39,154,1.97f);
    saveFrame("banner",1840,860);
    g.mode=DRIVE;g.teleport(flat(-3,1048),-.57f);
    g.lookH=.04f;g.cam=1;g.lookUp=.145f;g.timeOfDay=6.58f;
    g.clearTraffic(75);
    r.width=800;r.heightPx=1200;r.render(g);
    hud.wordmark();overlay(hud,800,1200,22,-20,1.59f);
    saveFrame("cover",800,1200);
    glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);
    hud.wordmark();overlay(hud,1280,664,-134,-126,3.28f);
    saveFrame("logo",1280,664,true);
    glClear(GL_COLOR_BUFFER_BIT);
    hud.menuMark(0,0,"",48);overlay(hud,768,768,39,24,15);
    saveFrame("icon",768,768,true);
    SDL_Quit();
}
