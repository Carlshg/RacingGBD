#pragma once
#include "../src/control.hpp"
#include <cassert>

void bindingChecks(){
    Game g;Controls c;u8 keys[512]{};
    auto press=[&](int i){c.button(g,i,true);c.button(g,i,true);c.button(g,i,false);};
    auto& prefs=g.user.controls;
    auto& page=g.options;
    g.car.build[NITRO]=1;
    c.keyboard(g,F2);c.keyboard(g,Q);
    assert(g.mode==SETTINGS&&page.page==3);
    c.keyboard(g,ENTER);
    assert(prefs.toggleFocus&&!prefs.toggleNitro);
    page.select(Options::firstBind+Bind::Gas);c.keyboard(g,ENTER);
    assert(page.capture);c.keyboard(g,ESC);assert(!page.capture);
    c.keyboard(g,ENTER);c.keyboard(g,S);
    assert(prefs.code[0][Bind::Gas]==S&&prefs.code[0][Bind::Brake]==W);
    assert(page.swapped==Bind::Brake);
    c.keyboard(g,AR);press(0);assert(page.capture);
    press(Bind::LT);
    assert(prefs.code[1][Bind::Gas]==Bind::LT&&prefs.code[1][Bind::Brake]==Bind::RT);
    page.select(Options::firstBind+Bind::Boost);
    press(0);press(2);
    assert(prefs.code[1][Bind::Boost]==2&&prefs.code[1][Bind::Hand]==0);
    page.select(Options::lastBind);assert(page.top>0);
    SDL_Event e{};e.type=0x401;e.mouse.button=1;
    e.mouse.x=471;e.mouse.y=int(Menu::setting(Options::visible-1).cy());
    c.mouse(g,e);assert(page.capture&&!page.device);c.keyboard(g,9);
    assert(prefs.code[0][Bind::Settings]==9);
    press(1);assert(g.mode==DRIVE);
    c.blockedKeys[S]=false;keys[S]=1;
    assert(c.driving(g,keys).throttle==1);keys[S]=0;
    press(10);press(2);auto in=c.driving(g,keys);
    assert(in.focus&&in.nitro&&!in.hand);
    c.tapBoost=false;in=c.driving(g,keys);assert(in.focus&&!in.nitro);
    press(10);assert(!c.driving(g,keys).focus);
    c.keyboard(g,9);assert(g.mode==SETTINGS);
    c.keyboard(g,Q);c.keyboard(g,AD);c.keyboard(g,ENTER);press(1);
    press(2);assert(c.driving(g,keys).nitro&&!c.driving(g,keys).focus);
    press(2);assert(!c.driving(g,keys).nitro);
    press(2);press(10);
    g.car.tank=g.charge=.0001f;
    g.tick(.01f,c.driving(g,keys));
    assert(!g.boostLatch&&!g.focusLatch);
    g.tick(.01f,c.driving(g,keys));assert(!g.locked);
    g.charge=g.car.tank=1;press(2);press(10);press(6);g.tick(.01f,{});
    assert(!g.boostLatch&&!g.focusLatch);
    press(1);press(2);press(10);g.reset();assert(!g.boostLatch&&!g.focusLatch);
    string path="build/bindings.bin";assert(g.user.save(path));
    Profile saved;assert(saved.load(path)&&saved.controls.toggleNitro&&saved.controls.toggleFocus);
    assert(saved.controls.code[1][Bind::Boost]==2&&saved.controls.code[0][Bind::Gas]==S);
    remove(path.c_str());remove((path+".bak").c_str());
    saved.controls.code[1][Bind::Boost]=Bind::PadCount;assert(!saved.valid());
    c.keyboard(g,9);c.keyboard(g,Q);press(11);press(0);
    assert(!prefs.toggleNitro&&!prefs.toggleFocus&&prefs.code[0][Bind::Gas]==W&&prefs.code[1][Bind::Boost]==0);
    press(1);press(14);assert(g.mode==DRIVE);
    press(6);press(3);assert(g.mode==SETTINGS&&g.optionsBack==PAUSE);
    c.keyboard(g,Q);page.device=0;page.select(Options::firstBind+Bind::Gas);
    c.keyboard(g,42);assert(prefs.code[0][Bind::Gas]==Bind::Unbound);
    c.keyboard(g,AR);press(2);assert(prefs.code[1][Bind::Gas]==Bind::Unbound);
    keys[W]=keys[AU]=1;
    assert(!c.driving(g,keys).throttle&&prefs.valid()&&g.hint(Bind::Gas).empty());
    keys[W]=keys[AU]=0;
    assert(Bind::fromButton(15)<0&&Bind::fromButton(20)<0);
    for(int raw=16;raw<=19;raw++){
        int id=Bind::Gas+raw-16,code=Bind::fromButton(raw);
        page.select(Options::firstBind+id);
        press(0);assert(page.capture);
        press(code);assert(!page.capture&&prefs.code[1][id]==code&&code>Bind::LookD);
    }
    page.select(Options::firstBind+Bind::Hand);
    e.mouse.x=int(Menu::clearBinding.mid());e.mouse.y=int(Menu::clearBinding.cy());
    c.mouse(g,e);assert(prefs.code[1][Bind::Hand]==Bind::Unbound&&prefs.valid());
    press(1);press(1);
    c.button(g,Bind::fromButton(16),true);assert(c.driving(g,keys).throttle==1);
    c.button(g,Bind::fromButton(16),false);assert(!c.driving(g,keys).throttle);
    assert(g.user.save(path)&&saved.load(path)&&saved.controls.code[1][Bind::Gas]==Bind::R4);
    assert(saved.controls.code[0][Bind::Gas]==Bind::Unbound&&saved.controls.name(Bind::Hand,true)=="UNBOUND");
    prefs.bind(Bind::Settings,1,14);
    assert(g.user.save(path)&&saved.load(path)&&saved.controls.code[1][Bind::Settings]==14);
    // Migrate only the pre-10 shortcut, including for returning players.
    Profile old;old.controls.code[1][Bind::Settings]=14;
    old.controls.bind(Bind::Hand,1,0);
    FILE* f=openGameFile(path,true);assert(f&&fwrite("KZ08",4,1,f)&&fwrite(&old,sizeof(old),1,f));
    fclose(f);assert(saved.load(path)&&saved.controls.code[1][Bind::Settings]==Bind::Unbound);
    assert(saved.controls.code[1][Bind::Hand]==0);
    remove(path.c_str());remove((path+".bak").c_str());
    puts("PASS: unbinding, rear paddles, D-right migration, settings via Pause and saved custom bindings.");
    puts("PASS: Controls tab, key and trigger swaps, mouse capture, cancel, independent toggles, exhaustion, save and reset.");
}

void islandLoopChecks(){
    Game g;
    auto& lap=g.map.races.back();
    assert(lap.type==CIRCUIT&&lap.path.total>14000&&len2(lap.path.points.front()-lap.path.points.back())<.01f);
    bool north=false,south=false,east=false,west=false;
    for(V p:lap.path.points){
        north|=p.z<-1700;south|=p.z>1800;east|=p.x>=1600;west|=p.x<-1800;
    }
    assert(north&&south&&east&&west);
    printf("PASS: Island Loop %.2f km across four island edges, %zu gates.\n",lap.path.total*.001f,lap.gates.size());
    for(int style=0;style<counts[ART];style++){
        Build b=g.user.builds[COUPE];b[ART]=style;
        assert(g.user.purchase(b));
        g.car.build=b;g.teleport(flat(-4,1010),0);g.car.v=flat(0,-29);
        for(int i=0;i<110;i++)g.tick(1.f/120,{.85f,0,.62f,i==0,true});
        assert(g.focus&&g.car.drifting());
        g.tick(1.f/120,{.85f,0,.62f});assert(g.car.drifting());
    }
    assert(g.user.purchase(stock(COUPE)));
    puts("PASS: starting and sustaining a slide in Focus, changing drift graphics and restoring stock.");
}

void trafficChecks(){
    Game g;
    int bends=0;
    for(auto& path:g.map.loops){
        auto dir=[&](float d){return path.dir(modulo(d,path.total));};
        for(size_t i=1;i<path.points.size();i++){
            float corner=path.dist[i];
            if(dot(dir(corner-2),dir(corner+2))>.83f)continue;
            Bot bus;bus.car.build=stock(BUS);bus.lane=-3.3f;bus.cruise=21;
            bus.grid(path,modulo(corner-56,path.total),21);
            bool passed=false;
            for(int j=0;j<900;j++){
                bus.drive(g.map,path,1.f/60,.8f,-1);
                assert(g.map.surface(bus.car.p).edge+bus.car.model().width*.5f<.71f);
                float distance=modulo(bus.along-corner,path.total);
                if(distance>29&&distance<90){passed=true;break;}
            }
            assert(passed);bends++;
        }
    }
    // A bus turning west sees an oncoming queue just outside its lane.
    Bot b;b.car.build=stock(BUS);b.lane=-3.3f;b.cruise=17;
    auto& path=g.map.loops[6];
    b.grid(path,1409,0);b.car.p=flat(-9,1.4f);b.car.h=-78*pi/180;
    Car other;other.place(flat(-19.8f,-3.3f),pi/2);
    b.watch(other,false,&path);assert(b.cap>10);
    g.teleport(flat(51,92),0);
    vector<float> stopped(g.traffic.size());float worst=0;
    for(int frame=0;frame<60*90;frame++){
        g.worldTime+=1.f/60;g.updateTraffic(1.f/60);
        for(int i:g.localCars){
            if(g.traffic[i].car.speed()<1.25f)stopped[i]+=1.f/60;
            else stopped[i]=0;
            worst=std::max(worst,stopped[i]);
        }
    }
    printf("Traffic: %d wet bus turns, longest wait at Hikari %.1f s.\n",bends,worst);
    assert(bends>100&&worst<50);
}
