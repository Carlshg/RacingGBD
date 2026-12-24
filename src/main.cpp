#include "ui.hpp"
#include "audio.hpp"
#include "control.hpp"
#include "../tests/checks.hpp"
#include "../tests/lighting.hpp"
#include "../tests/island.hpp"
#include "../tests/drive.hpp"
#include "../tests/island_loop.hpp"
#include "../tests/waterfront.hpp"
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
    int frames=0;
    auto draw=[&](const char* name){
        frames++;
        r.render(g);ui.draw(g,r,0);glFinish();
        if(snapshots)capture(fmt("%s.ppm",name).c_str(),r.width,r.heightPx);
        if(auto err=glGetError()){fprintf(stderr,"Render error %x on %s\n",err,name);exit(1);}
        u8 pixel[4]{};
        glReadPixels(640,400,1,1,0x1908,0x1401,pixel);
        if(!pixel[0]&&!pixel[1]&&!pixel[2])exit(1);
    };
    lampChecks();bodyworkChecks();islandChecks(&g.map);
    cherryChecks(g.map,r.world.blossoms);
    waterfrontChecks(g.map);rivalryChecks(&g.map);
    driveRoutes(&g.map);playSpaceChecks(&g.map);
    // At Aobane the previous cell centre is over 160 m behind the driver
    // in the far corner. Check the real uploaded meshes in all camera modes.
    for(auto& lot:parking){
        const auto& chunk=r.world.chunk(lot.center);
        for(int floor=1;floor<=3;floor++)for(int cam=0;cam<3;cam++)
            for(float x:{-68.f,68.f})for(float z:{-69.f,27.f})for(int a=0;a<12;a++){
                Car test=g.car;
                test.place(lot.center+flat(x,z),a*tau/12,floor);
                g.lookH=test.h;g.cam=cam;
                r.view(g,test,false);
                assert(chunk.visible(r.vp)&&chunk.distance2(r.eye)<sq(10));
                assert(fabsf(r.eye.y-test.base().y)<7);
            }
    }
    g.cam=0;g.lookH=g.car.h;
    puts("PASS: 1728 parking views covering all floors, corners, cameras and headings.");
    g.gamepad=true;
    g.mode=TITLE;draw("title");
    g.titleRow=5;command(g,ACCEPT);draw("settings");
    command(g,DOWN);command(g,RIGHT);draw("custom");
    command(g,NEXT_TAB);draw("video");command(g,ACCEPT);command(g,DOWN);draw("display");command(g,CANCEL);
    command(g,NEXT_TAB);g.options.row=1;g.user.music=1;draw("audio");g.user.music=0;
    command(g,NEXT_TAB);g.options.row=8;g.options.device=1;draw("controls");
    command(g,ACCEPT);draw("binding");command(g,CANCEL);
    g.options.select(Options::lastBind);draw("clearbinding");command(g,CANCEL);g.user.quality=DECK;
    g.titleRow=0;command(g,ACCEPT);draw("sunrise");
    g.timeOfDay=14.75f;draw("start");
    command(g,GARAGE_KEY);draw("garage");
    g.showroom=2.24f;
    g.preview=stock(EXOTIC);draw("enma");
    g.preview=stock(HYPER);draw("raijin");
    g.showroom=.83f;
    g.preview=stock(BUS);g.showroom=1.28f;draw("bus");
    g.preview=stock(COUPE);g.showroom=.83f;
    g.row=NITRO;g.preview[NITRO]=2;draw("tuning");
    g.row=ART;g.preview[ART]=1;draw("art");command(g,CANCEL);
    command(g,MAP_KEY);command(g,GARAGE_KEY);draw("map");
    g.atlas.point(g.map,stampFirst+1);draw("places");
    g.atlas.point(g.map,1);draw("directory");
    g.atlas.point(g.map,parkFirst+1);command(g,NEXT_TAB);draw("zoom");
    command(g,PREVIOUS_TAB);g.atlas.point(g.map,raceFirst+raceCount-1);draw("islandloop");
    g.atlas.point(g.map,raceFirst);draw("routestart");
    command(g,ACCEPT);g.teleport(flat(-3,1203),0);g.followDirections(.1f);draw("roadstart");
    command(g,GARAGE_KEY);draw("entry");command(g,ACCEPT);draw("race");
    command(g,MAP_KEY);draw("raceatlas");command(g,CANCEL);
    g.countdown=0;g.teleport(flat(-3,485),0);g.checkpoint=9;draw("bridge");
    auto& course=g.race().path;
    g.checkpoint=int(g.race().gates.size())-1;g.teleport(course.atDistance(course.total-35),yaw(course.dir(course.total)));
    draw("lastgate");
    g.checkpoint=int(g.race().gates.size())-1;g.timer=93.12f;
    g.teleport(g.race().path.points.back(),pi);g.car.v=flat(0,37);
    for(int i=0;i<opponents;i++){
        auto& b=g.bots[i];auto& r=g.race().path;
        b.grid(r,r.total-(i?12+i*24:0),32);
        if(!i){b.arrived=91.83f;b.car.p+=flat(0,42);}
    }
    g.tick(.008f,{});
    g.finish.age=4;draw("finish");
    g.finishActivity();
    // Every finish location must be empty without a live, accepted race.
    for(const auto& item:g.map.races){
        g.teleport(item.path.points.back(),0);
        r.marker(g);assert(r.moving.v.empty()&&r.effects.v.empty());
    }
    g.teleport(course.atDistance(course.total-35),yaw(course.dir(course.total)));draw("freeroam");
    // A cross-slope on Shiro Pass puts the two post feet at different heights.
    g.event=2;g.startRace();g.countdown=0;
    auto& pass=g.race();
    float bank=0;
    for(int i=1;i<int(pass.gates.size())-1;i++){
        float d=pass.gates[i];
        RoadGate gate(pass.path.atDistance(d),pass.path.dir(d,12));
        if(fabsf(gate.frame.x.y)>bank){bank=fabsf(gate.frame.x.y);g.checkpoint=i;}
    }
    float beforeGate=pass.gates[g.checkpoint]-31;
    g.teleport(pass.path.atDistance(beforeGate),yaw(pass.path.dir(beforeGate)));
    draw("camber");g.finishActivity();
    g.teleport(flat(-3,48),0);g.clearTraffic(86);g.waypoint=flat(395,0);g.navigate(waypointId);draw("guidance");
    g.teleport(flat(-3,23),.24f);g.followDirections(.1f);draw("turnarrows");
    g.tracked=-1;
    g.teleport(flat(-3,-860),0);g.waypoint=flat(0,-1130);g.navigate(waypointId);draw("climbarrows");
    g.tracked=-1;
    g.teleport(flat(-6,-330),0);g.timeOfDay=23;g.weather=130;g.tick(.01f,{});draw("night");
    command(g,MENU_KEY);command(g,DOWN);draw("pause");command(g,ACCEPT);
    assert(g.mode==SETTINGS);g.user.quality=EXTREME;draw("setup");g.user.quality=DECK;
    command(g,CANCEL);command(g,DOWN);command(g,ACCEPT);draw("guide");command(g,CANCEL);command(g,CANCEL);
    g.teleport(flat(-78,804),-pi/2);g.user.car=TRUCK;g.car.build=stock(TRUCK);g.startJob();draw("work");
    command(g,MAP_KEY);draw("shiftatlas");command(g,CANCEL);
    g.earned=g.job.paid=5100;g.job.delivered=6;g.mode=RESULT;draw("result");
    g.finishActivity();g.car.build=stock(EXOTIC);g.user.car=EXOTIC;
    g.timeOfDay=11;g.weather=0;g.tick(.01f,{});
    auto& path=g.map.races[2].path;
    g.teleport(path.atDistance(3400),yaw(path.dir(3400)));draw("pass");
    g.teleport(flat(-4,1010),0);g.car.v=flat(0,-29);g.car.build=stock(COUPE);g.user.car=COUPE;
    for(int i=0;i<46;i++)g.tick(.008f,{.88f,0,.58f,i==0,false});
    draw("drift");
    g.car.build[ART]=1;g.car.build[NITRO]=2;g.weather=118;g.updateWeather();
    for(int i=0;i<28;i++)g.tick(1.f/120,{1,0,.61f,false,true,true});
    assert(g.focus&&g.car.drifting()&&g.car.boosting);
    draw("sakura");assert(r.mirroredCount>0&&r.liveReflections);
    g.car.build[ART]=2;g.timeOfDay=20;draw("lightning");
    g.car.build[ART]=3;draw("embers");
    g.car.build=stock(COUPE);g.car.jet=0;g.focus=false;g.weather=0;g.updateWeather();
    g.driftLife=0;g.car.rearAngle=0;g.timeOfDay=17.2f;
    g.teleport(flat(-4,717),.20f);g.lookUp=.061f;g.navigate(workshopCount+1);draw("wheel");
    g.tracked=-1;
    g.teleport(flat(13,514),1.37f);g.lookUp=.22f;g.timeOfDay=18.45f;draw("pier");
    g.teleport(flat(131,514),.68f);g.lookUp=.23f;g.timeOfDay=14.5f;draw("coaster");
    g.teleport(flat(212,517),-.33f);g.lookUp=.22f;g.timeOfDay=18.41f;draw("swings");
    g.teleport(flat(149,518),-.81f);g.lookUp=.32f;g.timeOfDay=19.75f;draw("midway");
    g.teleport(flat(233,511),-1.f);g.lookUp=.30f;g.timeOfDay=18.45f;draw("pierback");
    g.teleport(flat(144,267),pi);g.lookUp=.23f;g.timeOfDay=15.45f;draw("rides");
    g.teleport(flat(-1196,1100),-pi/2);g.lookUp=.181f;g.timeOfDay=17.94f;draw("market");
    g.teleport(flat(800,1404),-pi/2);g.orbit=-.62f;g.timeOfDay=15.3f;draw("homes");
    g.teleport(flat(200,-29),-.92f);g.lookUp=.687f;g.timeOfDay=18.22f;draw("tower");
    g.teleport(flat(969,768),-1.11f);g.lookUp=.18f;g.timeOfDay=10;draw("docks");
    g.teleport(flat(827,611),-2.63f);g.lookUp=.19f;draw("freighter");
    g.teleport(flat(849,783),-.59f);g.lookUp=.23f;g.timeOfDay=17.8f;draw("maru");g.timeOfDay=10;
    g.teleport(flat(1002,695),-pi/2);g.lookUp=.12f;draw("terminal");
    g.teleport(flat(926,689),-.55f);g.lookUp=.14f;draw("freight");
    g.teleport(flat(883,692),-.92f);g.lookUp=.29f;g.timeOfDay=18.2f;draw("loader");
    g.teleport(flat(918,681),.75f);g.lookUp=.12f;g.timeOfDay=13;draw("shed");
    g.teleport(flat(94,276),pi-.49f);g.lookUp=.14f;draw("ferry");
    g.teleport(flat(97,1703),pi-.21f);g.lookUp=.107f;draw("coast");
    g.teleport(g.map.surface(flat(-754,-1735),true).center,-.87f);g.lookUp=.19f;draw("dome");
    command(g,MAP_KEY);g.atlas.point(g.map,stuntFirst);draw("spots");command(g,CANCEL);
    g.tracked=-1;g.weather=0;g.rain=g.mist=0;g.timeOfDay=12;
    g.traffic.clear();g.localCars.clear();
    g.teleport(parking[0].center+flat(0,105),0);g.lookUp=.17f;draw("entrance");
    g.teleport(parking[2].center+flat(0,104),0);g.lookUp=.19f;draw("portgate");
    g.timeOfDay=20;g.teleport(parking[3].center+flat(-28,105),.58f);g.lookUp=.24f;draw("innnight");
    g.timeOfDay=12;g.teleport(parking[0].center+flat(0,23),.24f);draw("firstdeck");
    g.teleport(parking[0].center+flat(64,22),0);draw("ramp");
    g.teleport(parking[0].center+flat(64,-24),0,2,1);draw("midramp");
    g.teleport(parking[0].center+flat(36,-56),-pi/2,2);draw("seconddeck");
    g.teleport(parking[0].center+flat(-32,21),.55f,3);draw("rooftop");
    g.teleport(parking[0].center+flat(-64,-65),pi,3);draw("returnentry");
    g.teleport(parking[0].center+flat(-64,-18),pi,2,2);draw("returnramp");
    g.teleport(parking[0].center+flat(-64,16),pi,1);draw("westgate");
    g.teleport(parking[2].center+flat(-66,-65),-.84f,2);draw("aobane");
    g.teleport(parking[2].center+flat(-66,-65),-.84f,3);draw("aobaneroof");
    g.teleport(parking[0].center+flat(-30,-19),pi,1);draw("parked");
    g.teleport(parking[1].center+flat(-47,105),.68f);g.lookUp=.36f;draw("mall");
    g.teleport(parking[3].center+flat(-44,105),.61f);g.lookUp=.29f;draw("inn");
    g.teleport(parking[1].center+flat(0,51),0);draw("garageentry");
    g.teleport(parking[1].center+flat(0,23),-.16f);draw("basement");
    g.teleport(parking[1].center+flat(-64,-60),pi,2);draw("lowramp");
    g.teleport(parking[1].center+flat(-6,-25),.8f,3);draw("bottom");
    g.teleport(parking[1].center+flat(-64,43),pi,1);draw("basementexit");
    auto& jump=stunts[0];
    g.teleport(jump.at(43),jump.heading);g.car.v=jump.axis()*31;
    draw("jump");
    for(int i=0;i<320&&jump.length(g.car.p)<108;i++)g.tick(1.f/120,{.85f});
    draw("air");
    for(int i=0;i<61;i++)g.tick(1.f/120,{.85f});
    draw("smash");g.shards.clear();
    g.teleport(flat(-3,40),0);g.toastLife=0;g.lookUp=.07f;
    g.timeOfDay=19.3f;g.worldTime=15;draw("signal");
    g.teleport(flat(-3,810),0);
    g.timeOfDay=15.3f;g.toastLife=0;
    Bot npc;npc.road=6;npc.car.build=stock(SPORT);npc.car.build[PRIMARY]=3;npc.cruise=18;npc.lane=-3.3f;
    npc.grid(g.map.loops[6],609,17);g.traffic.push_back(npc);g.car.v=flat(0,-18);
    g.encounter.cooldown=0;g.tick(.01f,{});draw("invitation");
    command(g,JOB_KEY);draw("duel");
    if(g.dueling())g.finishActivity();
    g.tracked=-1;g.mode=DRIVE;g.weather=0;g.timeOfDay=15.5f;g.toastLife=0;
    for(int i:{0,1,4}){
        auto& trail=g.map.trails[i];
        g.teleport(trail[3],yaw(trail[4]-trail[3]));draw(i==0?"grove":i==1?"maple":"country");
    }
    g.teleport(flat(-4,1018),0);g.weather=128;g.timeOfDay=20.1f;g.tick(.008f,{});draw("lanterns");
    g.user.quality=ULTRA;draw("ultra");
    assert(r.sceneWidth==1600&&r.sceneHeight==1000&&r.shadowPixels==4096);
    g.user.quality=EXTREME;draw("extreme");
    assert(r.sceneWidth==1920&&r.sceneHeight==1200&&r.liveReflections);
    g.teleport(flat(-3,-330),0);g.rain=1;g.mist=.3f;draw("afterrain");
    g.rain=0;draw("dry");assert(!r.liveReflections);
    g.teleport(flat(-4,1018),0);
    g.user.quality=CUSTOM;g.user.custom=presets[EXTREME];g.user.custom[SCALE]=6;
    draw("maxscale");assert(r.sceneWidth==2240&&r.sceneHeight==1400&&r.surfaceReady);
    g.user.quality=HIGH;draw("high");assert(r.shadowPixels==2048);
    g.user.quality=CUSTOM;g.user.custom=presets[FAST];g.user.custom[SCALE]=5;
    draw("supersample");assert(r.sceneWidth==1920&&r.sceneHeight==1200);
    g.user.quality=DECK;
    g.car.build=stock(COUPE);g.user.car=COUPE;g.timeOfDay=13;
    g.weather=0;g.updateWeather();g.toastLife=0;
    g.teleport(flat(596,173),pi-.1f);g.cam=1;draw("junction");
    g.teleport(flat(-6,818),-.6f);draw("quayturn");
    g.cam=0;g.teleport(parking[0].center+flat(64,-5),0,1,1);draw("guardrail");
    g.teleport(parking[1].center+flat(-6,74),0);draw("retainingwall");
    g.worldTime=0;
    g.teleport(flat(106,276),pi-.4f);draw("river");
    g.teleport(flat(12,1043),1.47f);draw("harbour");
    g.teleport(flat(19,1051),pi/2);g.car.v=flat(16,0);
    for(int i=0;i<330&&g.dip.age<.287f;i++)g.tick(1.f/120,{});
    assert(g.dip.active&&g.dip.age>=.28f);draw("splash");
    for(int i=0;i<240&&g.dip.active;i++)g.tick(1.f/120,{});
    assert(!water(g.car.p));g.dip.fade=0;draw("recovery");
    g.teleport(flat(-3,1044),0);g.toastLife=0;
    g.weather=150;g.updateWeather();g.car.v=flat(0,-37);draw("storm");
    assert(r.sceneWidth==1920&&r.sceneHeight==1200&&r.shadowPixels==4096&&r.liveReflections&&r.drops.visible>20);
    g.orbit=1.55f;draw("gust");
    g.teleport(parking[0].center,0,1);draw("shelter");assert(!r.drops.visible&&!r.liveReflections);
    g.teleport(flat(-3,-335),0);g.weather=201;g.updateWeather();draw("fog");assert(!r.drops.visible);
    command(g,MENU_KEY);g.menu=5;draw("climate");command(g,CANCEL);
    g.weather=0;g.updateWeather();
    g.user.quality=CUSTOM;g.user.custom=presets[DECK];g.user.custom[ADAPTIVE]=1;
    for(int i=0;i<8;i++)r.adapt(34,true);
    draw("adaptive");
    assert(r.surfaceReady&&r.sceneWidth==896&&r.sceneHeight==560);
    for(int i=0;i<80;i++)r.adapt(60,1);
    assert(!r.reduction);
    g.user.quality=0;draw("fast");
    assert(r.surfaceReady&&r.sceneWidth==1024&&r.sceneHeight==640);
    g.teleport(parking[2].center+flat(-64,-60),-.89f,1);
    draw("aobanefast");
    // Sample the asphalt in front of the car, away from moving tires,
    // painted lines and the HUD. Locking the steering must not move this pool.
    g.traffic.clear();g.localCars.clear();
    g.car.build=stock(EXOTIC);g.user.car=EXOTIC;g.user.quality=DECK;
    g.rain=g.mist=0;g.timeOfDay=23;g.cam=0;
    auto brightness=[&](float lateral){
        V sample=ground(g.car.p+fwd(g.car.h)*19+right(g.car.h)*lateral,.02f);
        V ndc=r.vp.project(sample);
        assert(ndc.z>0&&fabsf(ndc.x)<.94f&&fabsf(ndc.y)<.94f);
        u8 pixels[8*8*4];
        glReadPixels(int((1+ndc.x)*r.width*.5f)-4,int((1+ndc.y)*r.heightPx*.5f)-4,8,8,0x1908,0x1401,pixels);
        float total=0;
        for(int i=0;i<64;i++)total+=pixels[i*4+1];
        return total/64;
    };
    g.teleport(flat(-3,-987),0);draw("uphill");
    float left=brightness(-2),rightSide=brightness(2);
    assert(left>65&&rightSide>65&&r.lampShadows);
    g.car.steer=1;draw("lock");
    assert(fabsf(brightness(-2)-left)<2&&fabsf(brightness(2)-rightSide)<2);
    g.user.quality=ULTRA;
    g.teleport(flat(3,-1000),pi);draw("downhill");
    assert(r.lampShadows&&brightness(0)>65);
    g.cam=2;draw("downhillbonnet");
    assert(brightness(0)>65);
    g.cam=0;g.teleport(parking[0].center+flat(64,-18),0,1,1);draw("rampnight");
    g.teleport(parking[1].center+flat(64,-17),0,1,1);draw("basementnight");
    puts("PASS: uphill and downhill illumination, fixed beam at full steering lock and ramp views.");
    g.car.build=stock(COUPE);g.user.car=COUPE;g.timeOfDay=16.6f;
    g.user.quality=CUSTOM;g.user.custom=presets[DECK];
    // Confirm that the live reflection actually changes pavement pixels
    // on a grade with no city buildings. Keep weather and camera fixed.
    for(int i=0;i<2;i++){
        g.weather=i?150:118;g.updateWeather();
        g.teleport(i?flat(3,-1000):flat(-3,-987),i?pi:0);
        vector<u8> live(640*200*4),plain(live.size());
        g.user.custom[REFLECTIONS]=3;draw(i?"stormpass":"rainpass");
        assert(r.liveReflections);
        glReadPixels(320,372,640,200,0x1908,0x1401,live.data());
        g.user.custom[REFLECTIONS]=2;draw(i?"stormhigh":"rainhigh");
        assert(!r.liveReflections);
        glReadPixels(320,372,640,200,0x1908,0x1401,plain.data());
        int changed=0;
        for(size_t k=0;k<live.size();k+=4)changed+=abs(int(live[k])-int(plain[k]))>6;
        assert(changed>800);
    }
    puts("PASS: live reflections visible in uphill rain and downhill storms.");
    g.weather=0;g.updateWeather();g.timeOfDay=13;
    g.user.quality=DECK;g.teleport(flat(-3,1044),0);
    g.car.build[NITRO]=2;g.car.v=flat(0,-37);
    for(int i=0;i<110;i++)g.tick(1.f/120,{1,0,0,false,false,true});
    assert(g.car.boosting&&g.car.tank<1);draw("nitrous");
    printf("PASS: %d rendered scenes and menus\n",frames);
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
            for(auto& b:g.bots){b.grid(path,std::min(path.total,d+42+b.lane*9),26);}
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
    if(flag("--test")){bindingChecks();islandLoopChecks();trafficChecks();upgradeChecks();duelChecks();gradeChecks();lampChecks();bodyworkChecks();islandChecks();navigationChecks(Map{});rivalryChecks();checks();return 0;}
    bool snapshots=flag("--screenshots"),test=flag("--smoke")||snapshots,bench=flag("--benchmark");
    SDL_SetMainReady();
    if(SDL_Init(0x20|0x2000)){fprintf(stderr,"%s\n",SDL_GetError());return 1;}
    SDL_GL_SetAttribute(17,3);SDL_GL_SetAttribute(18,3);SDL_GL_SetAttribute(21,1);
    SDL_GL_SetAttribute(6,24);SDL_GL_SetAttribute(5,1);
    bool fullscreen=!flag("--windowed")&&!test;
    auto window=SDL_CreateWindow("Kaze Drive",0x2fff0000,0x2fff0000,1280,800,
        SDL_OPENGL|SDL_RESIZABLE|(fullscreen?SDL_FULLSCREEN_DESKTOP:0));
    if(window){
        char* base=SDL_GetBasePath();
        string path=string(base?base:"")+"assets/icon.bmp";
        SDL_free(base);
        if(auto file=SDL_RWFromFile(path.c_str(),"rb")){
            if(auto surface=SDL_LoadBMP_RW(file,1)){
                SDL_SetWindowIcon(window,surface);
                SDL_FreeSurface(surface);
            }else if(test){fprintf(stderr,"Unreadable game icon: %s\n",SDL_GetError());return 1;}
        }else if(test){fprintf(stderr,"Missing game icon: %s\n",path.c_str());return 1;}
    }
    auto context=window?SDL_GL_CreateContext(window):nullptr;
    if(!context||!loadGL()){
        string msg=string("OpenGL 3.3 is required. Check your graphics driver.\n")+SDL_GetError();
        fprintf(stderr,"%s\n",msg.c_str());
        SDL_ShowSimpleMessageBox(0x10,"Kaze Drive",msg.c_str(),window);
        SDL_Quit();return 1;
    }
    SDL_GL_SetSwapInterval(bench||test?0:1);SDL_ShowCursor(0);
    printf("Renderer: %s, OpenGL %s\n",glGetString(0x1f01),glGetString(0x1f02));
    {
        Game g;
        if(!test&&!bench&&!flag("--autoclose")){
            char* pref=SDL_GetPrefPath("KazeDrive","KazeDrive");
            if(pref){g.savePath=string(pref)+"driver.bin";SDL_free(pref);g.loadProfile();}
            g.car.build=g.user.builds[g.user.car];
        }
        g.display.startup(window,g.user,!fullscreen);
        if(flag("--fast"))g.user.quality=0;
        if(flag("--extreme"))g.user.quality=EXTREME;
        Renderer renderer(g.map);Hud ui;
        SDL_GL_GetDrawableSize(window,&renderer.width,&renderer.heightPx);
        if(test)smoke(g,renderer,ui,snapshots);
        else if(bench)benchmark(g,renderer,ui,window,flag("--quick")?18:360);
        else{
            g.encounter.rng.s=unsigned(SDL_GetPerformanceCounter())|1u;
            if(!flag("--autoclose"))g.mode=TITLE;
            Audio sound;sound.start();
            Controls controls{};controls.window=window;controls.connect();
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
                    if(g.mode==DRIVE)renderer.adapt(fps,g.user.graphics()[ADAPTIVE]);
                }
                Input in=controls.read(g,dt);
                if(g.mode==DRIVE){
                    g.orbit=damp(g.orbit,controls.look*2.88f,9,dt);
                    g.lookUp=damp(g.lookUp,controls.pitch*(controls.pitch>0?.96f:.25f),8,dt);
                }
                if(g.mode==GARAGE){g.showroom+=dt*(controls.look*2.45f+.164f);g.toastLife-=dt;}
                accum+=dt;
                while(accum>=fixed){g.tick(fixed,in);accum-=fixed;controls.tapHand=controls.tapBoost=false;}
                sound.update(g,in);
                SDL_GL_GetDrawableSize(window,&renderer.width,&renderer.heightPx);
                if(renderer.width<=0||renderer.heightPx<=0){SDL_Delay(50);continue;}
                renderer.render(g);ui.draw(g,renderer,fps);SDL_GL_SwapWindow(window);
                if(flag("--autoclose")&&g.worldTime>1.3f)g.quit=true;
            }
            if(g.mode!=TITLE)g.save();
        }
    }
    SDL_GL_DeleteContext(context);SDL_DestroyWindow(window);SDL_Quit();return 0;
}
