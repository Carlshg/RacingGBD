#include "ui.hpp"
#include "audio.hpp"
#include "control.hpp"
#include "../tests/checks.hpp"
void capture(const char* path,int w,int h){
    vector<u8> pixels(w*h*3);
    glReadPixels(0,0,w,h,0x1907,0x1401,pixels.data());
    FILE* file=fopen(path,"wb");if(!file)return;
    fprintf(file,"P6\n%d %d\n255\n",w,h);
    for(int y=h-1;y>=0;y--)fwrite(&pixels[w*y*3],w*3,1,file);
    fclose(file);
}
double seconds(){return double(SDL_GetPerformanceCounter())/double(SDL_GetPerformanceFrequency());}
void smoke(Game& g,Renderer& r,Hud& ui,bool snapshots){
    auto draw=[&](const char* name){
        r.render(g);ui.draw(g,r,0);glFinish();
        if(snapshots)capture(fmt("%s.ppm",name).c_str(),r.width,r.heightPx);
        if(auto err=glGetError()){fprintf(stderr,"Render error %x on %s\n",err,name);exit(1);}
        u8 pixel[4]{};
        glReadPixels(640,400,1,1,0x1908,0x1401,pixel);
        if(!pixel[0]&&!pixel[1]&&!pixel[2])exit(1);
    };
    driveRoutes(&g.map);
    g.gamepad=true;
    draw("start");
    command(g,GARAGE_KEY);draw("garage");
    g.preview=stock(BUS);draw("bus");command(g,CANCEL);
    command(g,MAP_KEY);draw("map");command(g,GARAGE_KEY);command(g,DOWN);draw("directory");command(g,GARAGE_KEY);command(g,ACCEPT);draw("race");
    g.countdown=0;g.teleport(flat(-3,485),0);g.checkpoint=9;draw("bridge");
    g.finishActivity();g.teleport(flat(-6,-330),0);g.timeOfDay=23;g.weather=130;g.tick(.01f,{});draw("night");
    command(g,MENU_KEY);draw("pause");command(g,DOWN);command(g,ACCEPT);draw("guide");command(g,CANCEL);command(g,CANCEL);
    g.user.car=TRUCK;g.car.build=stock(TRUCK);g.startJob();draw("work");
    g.earned=g.job.paid=5100;g.job.delivered=6;g.mode=RESULT;draw("result");
    g.finishActivity();g.car.build=stock(EXOTIC);g.user.car=EXOTIC;
    g.timeOfDay=11;g.weather=0;g.tick(.01f,{});
    auto& path=g.map.races[2].path;
    g.teleport(path.atDistance(3400),yaw(path.dir(3400)));draw("pass");
    puts("PASS: 13 rendered scenes and menus");
}
void benchmark(Game& g,Renderer& r,Hud& ui,SDL_Window* window,int frames){
    printf("Benchmark %dx%d, quality %d\n",r.width,r.heightPx,g.user.quality);
    for(int i=0;i<3;i++){
        g.event=i;g.startRace();g.countdown=0;
        auto& path=g.race().path;
        g.timeOfDay=i==1?22:14;g.mist=g.rain=i==1?1.f:0.f;
        vector<double> frameTimes;
        for(int j=-3;j<frames;j++){
            SDL_Event e;while(SDL_PollEvent(&e))if(e.type==0x100||(e.type==0x300&&e.key.scancode==ESC))return;
            double begin=seconds();
            float d=path.total*std::max(0,j)/frames;
            g.teleport(path.atDistance(d),yaw(path.dir(d,14)));
            g.checkpoint=std::upper_bound(g.race().gates.begin(),g.race().gates.end(),d)-g.race().gates.begin();
            for(auto& b:g.bots){b.along=std::min(path.total,d+42+b.lane*9);b.follow(path,0,0,0,false);}
            r.render(g);ui.draw(g,r,0);SDL_GL_SwapWindow(window);glFinish();
            if(j>=0)frameTimes.push_back(seconds()-begin);
        }
        std::sort(frameTimes.begin(),frameTimes.end());
        double total=0;for(double dt:frameTimes)total+=dt;
        printf("%s: avg %.1f fps, 99th percentile %.2f ms, worst %.2f ms\n",g.race().name,frames/total,1000*frameTimes[int(.99f*frames)],1000*frameTimes.back());
        fflush(stdout);
    }
}
int main(int argc,char** argv){
    auto flag=[&](const char* arg){for(int i=1;i<argc;i++)if(!strcmp(arg,argv[i]))return true;return false;};
    if(flag("--test")){checks();return 0;}
    bool snapshots=flag("--screenshots"),test=flag("--smoke")||snapshots,bench=flag("--benchmark");
    if(SDL_Init(0x20|0x2000)){fprintf(stderr,"%s\n",SDL_GetError());return 1;}
    SDL_GL_SetAttribute(17,3);SDL_GL_SetAttribute(18,3);SDL_GL_SetAttribute(21,1);
    SDL_GL_SetAttribute(6,24);SDL_GL_SetAttribute(5,1);
    bool fullscreen=!flag("--windowed")&&!test;
    auto window=SDL_CreateWindow("Kaze Drive",0x2fff0000,0x2fff0000,1280,800,
        SDL_OPENGL|SDL_RESIZABLE|(fullscreen?SDL_FULLSCREEN_DESKTOP:0));
    auto context=window?SDL_GL_CreateContext(window):nullptr;
    if(!context){fprintf(stderr,"OpenGL 3.3 required: %s\n",SDL_GetError());SDL_Quit();return 1;}
    SDL_GL_SetSwapInterval(bench||test?0:1);SDL_ShowCursor(0);
    printf("Renderer: %s, OpenGL %s\n",glGetString(0x1f01),glGetString(0x1f02));
    {
        Game g;
        if(!test&&!bench&&!flag("--autoclose")){
            char* pref=SDL_GetPrefPath("KazeDrive","KazeDrive");
            if(pref){g.savePath=string(pref)+"driver.bin";SDL_free(pref);g.user.load(g.savePath);}
            g.car.build=g.user.builds[g.user.car];
        }
        if(flag("--fast"))g.user.quality=0;
        Renderer renderer(g.map);Hud ui;
        SDL_GL_GetDrawableSize(window,&renderer.width,&renderer.heightPx);
        if(test)smoke(g,renderer,ui,snapshots);
        else if(bench)benchmark(g,renderer,ui,window,flag("--quick")?18:360);
        else{
            Audio sound;sound.start();
            Controls controls{};controls.window=window;controls.fullscreen=fullscreen;controls.connect();
            g.gamepad=controls.pad;
            double then=seconds(),accum=0,avg=0;
            int frames=0;float fps=0;
            constexpr float fixed=1.f/120;
            while(!g.quit){
                double now=seconds();
                avg+=now-then;frames++;
                float dt=clamp(float(now-then),0,.1f);then=now;
                if(avg>=.5){
                    fps=frames/avg;frames=0;avg=0;
                    if(g.mode==DRIVE)renderer.adapt(fps,g.user.quality);
                }
                Input in=controls.read(g);
                g.orbit=damp(g.orbit,controls.look*2.88f,9,dt);
                if(g.mode==GARAGE){g.showroom+=dt*(controls.look*2.45f+.164f);g.toastLife-=dt;}
                accum+=dt;
                while(accum>=fixed){g.tick(fixed,in);accum-=fixed;}
                sound.update(g,in);
                SDL_GL_GetDrawableSize(window,&renderer.width,&renderer.heightPx);
                if(renderer.width<=0||renderer.heightPx<=0){SDL_Delay(50);continue;}
                renderer.render(g);ui.draw(g,renderer,fps);SDL_GL_SwapWindow(window);
                if(flag("--autoclose")&&g.worldTime>1.3f)g.quit=true;
            }
            g.save();
        }
    }
    SDL_GL_DeleteContext(context);SDL_DestroyWindow(window);SDL_Quit();
}
