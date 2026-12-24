#pragma once
#include <cassert>
#include "../src/control.hpp"
#include "../src/audio.hpp"
#include "../src/render.hpp"

void upgradeChecks(){
    Game g;Controls pad;
    auto press=[&](int button){pad.button(g,button,true);pad.button(g,button,false);};
    g.mode=DRIVE;g.teleport(workshops[0].apron(),0);
    press(2);assert(pad.tapHand&&!pad.tapBoost&&g.mode==DRIVE);
    pad.tapHand=false;
    press(11);assert(g.mode==GARAGE);
    g.row=NITRO;
    press(14);press(14);press(14);assert(g.user.quote(g.preview)==10800);
    press(0);assert(g.mode==GARAGE&&g.user.wallet==6500&&!g.car.build[NITRO]);
    press(13);assert(g.user.quote(g.preview)==5400);
    pad.button(g,0,true);
    assert(g.mode==DRIVE&&g.user.wallet==1100&&g.car.build[NITRO]==2&&!pad.tapBoost);
    pad.button(g,0,false);press(0);assert(pad.tapBoost&&!pad.tapHand);
    assert(!g.user.builds[BUS][NITRO]&&!g.user.purchase(stock(COUPE)));
    pad.tapBoost=false;
    g.teleport(g.map.races[0].path.points.front(),0);press(11);assert(g.mode==EVENT);
    press(0);assert(g.activity==RACING&&g.countdown>0&&g.car.tank==1);
    g.tick(.01f,{1,0,0,false,false,true});assert(!g.car.boosting);
    g.finishActivity();
    float previous=0;
    for(int stage=0;stage<4;stage++){
        Car c;c.build=stock(COUPE);c.build[NITRO]=stage;c.place(flat(-3,1100),0);
        c.v=flat(0,-20);
        for(int i=0;i<120;i++)c.drive(g.map,{1,0,0,false,false,true},1.f/120,1.f/120,0,false);
        assert(c.speed()>previous+1&&c.boosting==bool(stage));
        previous=c.speed();if(!stage){assert(c.tank==1);continue;}
        float fuel=c.tank;
        c.drive(g.map,{1,0,0,true,false,true},.01f,.01f,0,false);
        assert(!c.boosting&&c.tank==fuel);
        c.drive(g.map,{0,1,0,false,false,true},.01f,.01f,0,false);
        assert(!c.boosting&&c.tank==fuel);
        for(int i=0;i<600;i++)c.drive(g.map,{1,0,0,false,false,true},1.f/120,1.f/120,0,false);
        assert(c.tank==0&&!c.boosting);
        for(int i=0;i<240;i++)c.drive(g.map,{1},1.f/120,1.f/120,0,false);
        assert(c.tank>.035f&&c.tank<.17f);
        c.tank=.5f;c.v=flat(0,5);
        c.drive(g.map,{0,0,0,false,false,true},.01f,.01f,0,false);
        assert(c.tank==.5f&&!c.boosting);
    }
    g.car.tank=.42f;g.reset();assert(g.car.tank==.42f);
    g.car.v=flat(0,-33);g.car.slip=15;g.car.p=flat(-3,1030);
    Audio fx;fx.update(g,{});
    float dry=fx.texture.load();assert(fx.slide>0&&dry==0);
    g.rain=1;fx.update(g,{});assert(fx.texture>dry);
    g.rain=0;g.car.p=flat(792,0);fx.update(g,{});assert(fx.texture>.9f);
    float samples[4096];
    for(int i=0;i<30;i++){
        fx.fill(samples,2048);
        for(float s:samples)assert(std::isfinite(s)&&fabsf(s)<=1);
    }
    g.settings();g.options={2,4};g.user.tireVolume=1;
    command(g,LEFT);command(g,CANCEL);fx.update(g,{});
    assert(fx.slide==0&&fx.power>0);
    string file="build/check-upgrade.bin";assert(g.user.save(file));
    Profile loaded;assert(loaded.load(file)&&loaded.tireVolume==0&&loaded.builds[COUPE][NITRO]==2);
    remove(file.c_str());remove((file+".bak").c_str());
    puts("PASS: A boost, X drift, D-pad Up interaction, three nitrous stages, refill, save and independent drift volume.");
}

void duelChecks(){
    Game g;g.mode=DRIVE;g.traffic.clear();
    const float dt=1.f/120;
    Path path;path.add(flat(0,1400));path.add(flat(0,0));
    Bot runner;runner.car.build=stock(SPORT);runner.lane=-3.3f;
    runner.car.build[ENGINE]=runner.car.build[NITRO]=2;
    runner.grid(path,150,32);
    g.car.p=flat(0,1370);
    vector<int> local;
    for(int i=0;i<2;i++){
        Bot b;b.car.build=stock(i?COUPE:BUS);
        b.lane=i?3.3f:-3.3f;
        b.grid(path,i?306:232,i?0:8);
        if(i){b.car.h=pi;b.car.v=flat(0,18);}
        g.traffic.push_back(b);local.push_back(i);
    }
    DuelDriver driver;
    bool cleared=false,boosted=false;
    for(int i=0;i<750&&runner.along<420;i++){
        driver.plan(runner,path,g.car,runner.along+15,g.traffic,local,2,dt);
        runner.drive(g.map,path,dt,0,2,&driver.intent);
        boosted|=runner.car.boosting;
        for(auto& other:g.traffic){
            other.car.p+=other.car.v*dt;
            assert(bump(runner.car,other.car)==0);
        }
        if(runner.car.p.z<g.traffic[0].car.p.z-10)cleared=true;
    }
    assert(cleared&&boosted&&runner.along>397);
    // A solid queue across the road must prompt braking. A blocked front
    // bumper then needs a reverse manoeuvre, not permanent zero throttle.
    runner.grid(path,120,21);driver={};g.traffic.clear();local.clear();
    for(int i=0;i<5;i++){
        Bot b;b.car.build=stock(BUS);b.lane=(i-2)*2.65f;
        b.grid(path,174,0);g.traffic.push_back(b);local.push_back(i);
    }
    bool braked=false,reversed=false;
    for(int i=0;i<780;i++){
        driver.plan(runner,path,g.car,runner.along,g.traffic,local,1,dt);
        runner.drive(g.map,path,dt,0,1,&driver.intent);
        for(auto& b:g.traffic)assert(bump(runner.car,b.car)==0);
        braked|=runner.car.brakingNow;
        reversed|=runner.reverse>0;
    }
    assert(braked&&reversed&&runner.along<174);
    local.clear();
    for(int i=0;i<565;i++){
        driver.plan(runner,path,g.car,runner.along,g.traffic,local,1,dt);
        runner.drive(g.map,path,dt,0,1,&driver.intent);
    }
    assert(runner.along>194&&dot(runner.car.v,fwd(runner.car.h))>12);
    // Upgrades belong only to the encounter. Return the original car to traffic.
    runner.road=6;runner.car.build=stock(HATCH);runner.car.build[PRIMARY]=8;
    g.traffic={runner};g.teleport(flat(-3,810),0);
    for(int level=0;level<3;level++){
        g.traffic[0].grid(g.map.loops[6],609,17);
        g.encounter.invite=0;g.user.difficulty=level;g.acceptChallenge();
        auto& rival=g.traffic[0];
        assert(g.dueling()&&g.raceLevel()==2&&rival.car.build[NITRO]==2);
        assert(rival.tune.speed>topSpeed(g.car.build)*.98f/3.6f);
        g.finishActivity();
        assert(!g.dueling()&&g.user.difficulty==level&&!rival.tune.speed&&!rival.pursuit);
        assert(!rival.car.build[NITRO]&&rival.car.build[PRIMARY]==8);
    }
    puts("PASS: duel pass between a bus and oncoming car, blocked lane braking, reversing and return to traffic.");
}

void gradeChecks(){
    for(V p:{flat(-3,-987),flat(3,-1000),flat(-1600,-1060),flat(0,1038),flat(0,0)}){
        V surface=ground(p),normal=roadNormal(p);
        Mat mirror=Renderer::mirrorPlane(surface,normal);
        auto apply=[&](V x){
            auto& m=mirror.a;
            return V{m[0]*x.x+m[4]*x.y+m[8]*x.z+m[12],
                     m[1]*x.x+m[5]*x.y+m[9]*x.z+m[13],
                     m[2]*x.x+m[6]*x.y+m[10]*x.z+m[14]};
        };
        V q=surface+cross(flat(20,12),normal);
        assert(len(apply(q)-q)<.002f);
        assert(len(apply(q+normal*5)-(q-normal*5))<.002f);
    }
    puts("PASS: wet-road mirror follows flat streets, climbs, descents and banked mountain roads.");
}
