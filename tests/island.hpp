#pragma once
#include "../src/control.hpp"
#include "../src/roads.hpp"
#include "../src/rain.hpp"
#include "../src/marine.hpp"
#include <cassert>

void islandChecks(const Map* scenery=nullptr){
    Game g;
    if(scenery)g.map=*scenery;
    g.traffic.clear();g.localCars.clear();
    StreetNetwork graph(g.map);
    int arms=0;
    for(auto& n:graph.nodes){
        assert(n.arms.size()>=2);
        arms+=int(n.arms.size());
        for(auto& a:n.arms)for(auto& b:n.arms)if(&a!=&b){
            V first=StreetNetwork::curve(a,b,0,0),last=StreetNetwork::curve(a,b,0,1);
            assert(len(first-a.edge(a.half))<.001f&&len(last-b.edge(-b.half))<.001f);
        }
    }
    assert(arms==int(graph.links.size()*2));
    for(auto& link:graph.links){
        auto& a=graph.nodes[link.start].arms[link.first];
        auto& b=graph.nodes[link.end].arms[link.last];
        assert(a.cut+b.cut<link.path.total&&len(a.p-link.path.atDistance(a.cut))<.001f);
        assert(len(b.p-link.path.atDistance(link.path.total-b.cut))<.001f);
    }
    for(auto& c:channels){
        assert(len(c.pose(0).o-c.pose(c.distance()/c.speed).o)<.02f);
        for(int i=0;i<720;i++){
            Basis boat=c.pose(c.distance()/c.speed*i/720);
            V q=flat(boat.o.x,boat.o.z);
            assert(openWater(g.map,q)&&g.map.surface(q).edge>16.f);
            assert(fabsf(len(boat.z)-1)<.01f);
        }
    }
    printf("PASS: %d junctions, %d street links and %d full boat routes.\n",
           int(graph.nodes.size()),int(graph.links.size()),int(std::size(channels)));

    assert(g.user.quality==DECK&&!g.user.graphics()[ADAPTIVE]);
    for(int i=0;i<GRAPHIC_COUNT;i++)assert(presets[DECK][i]==presets[EXTREME][i]);
    command(g,MENU_KEY);g.menu=5;
    for(int j=1;j<=5;j++){command(g,RIGHT);assert(g.weatherType()==j%5);}
    command(g,LEFT);assert(g.fog>.95f&&g.rain==0&&g.wetness()>0);
    command(g,LEFT);assert(g.storm==1&&g.rain==1);
    command(g,CANCEL);assert(g.mode==DRIVE);
    RainField field;
    auto& d=field.drops[3];
    V eye=g.car.base();
    V a=field.position(d,g,eye);
    g.car.v=flat(0,-32);
    V b=field.trail(d,g);
    assert(b.y<0&&b.z>0);
    g.car.v=flat(0,32);assert(field.trail(d,g).z<0);
    g.car.v={};g.lookH=1.73f;g.orbit=pi;
    assert(len(field.position(d,g,eye)-a)<.001f);
    g.tick(1.f/120,{});
    V delta=field.position(d,g,eye)-a;
    assert(delta.x>0&&delta.z>0&&delta.y<0);
    g.weather=152.1f;g.updateWeather();assert(g.lightning>.97f&&!g.thunder);
    g.weather+=1.3f;g.updateWeather();assert(!g.lightning&&g.thunder>.95f);
    g.weather=0;g.updateWeather();
    puts("PASS: Deck matches Extreme with adaptive off, five weather choices, storm timing and camera-independent rain.");

    // Check release and recovery on every bank with the full-sized bus,
    // including the outside corners of the island and both river mouths.
    auto& bus=cars[BUS];
    for(auto& bank:banks)for(int j=0;j<=60;j++){
        V p=mix(bank.a,bank.b,j/60.f)-bank.inward*.3f;
        auto exit=shoreExit(g.map,p,bus.length,bus.width,[](V){return true;});
        assert(!water(exit.p)&&clearExit(g.map,exit.p,exit.dir,bus.length,bus.width));
        assert(len(p-exit.p)<70);
    }
    auto driveOff=[&](V edge,V direction,bool checkSave=false){
        g.teleport(edge-direction*.6f,yaw(direction));
        g.car.v=direction*19;
        for(int i=0;i<15&&!g.dip.active;i++)g.tick(1.f/120,{});
        assert(g.dip.active&&water(g.car.p)&&g.car.overWater);
        if(checkSave){
            g.savePath="build/check-water.bin";
            assert(g.save());
            Profile file;assert(file.load(g.savePath));
            V saved=flat(file.resume.x,file.resume.z);
            assert(!openWater(g.map,saved)&&water(saved)==g.dip.bridge);
            remove(g.savePath.c_str());remove((g.savePath+".bak").c_str());g.savePath.clear();
        }
        bool splashed=false;
        for(int i=0;i<1000&&g.dip.active;i++){
            g.tick(1.f/120,{});
            if(g.dip.age>=0){splashed=true;assert(g.car.base().y<seaLevel+.01f);}
        }
        assert(splashed&&!g.dip.active&&!g.car.overWater&&!openWater(g.map,g.car.p)&&!g.car.speed());
        if(water(edge)){
            assert(water(g.car.p)&&len(g.car.p-edge)<18);
            assert(g.map.surface(g.car.p).edge<-2&&fabsf(fwd(g.car.h).z)>.99f);
        }else assert(clearExit(g.map,g.car.p,fwd(g.car.h),g.car.model().length,g.car.model().width));
        assert(len(g.car.p-edge)<52||water(edge));
    };
    driveOff(flat(21,1051),flat(1,0),!scenery);
    assert(fabsf(g.car.p.x-11)<.01f&&fwd(g.car.h).x<-.99f);
    driveOff(flat(815,994),flat(-1,0));
    driveOff(flat(120,290),flat(0,1));
    driveOff(flat(348,1230),flat(0,-1));
    driveOff(flat(1980,1302),flat(1,0));
    driveOff(flat(-84,-1980),flat(0,-1));
    // The bridge deck is safe, including when saving during a fall.
    g.teleport(flat(-3,505),0);g.car.v=flat(0,-38);
    for(int i=0;i<780;i++){
        g.tick(1.f/120,{.85f});assert(!g.dip.active);
    }
    assert(g.car.p.z<290);
    for(float x:{-1810.f,-1400.f,-600.f,0.f,1200.f,1600.f}){
        auto road=g.map.surface(flat(x,380));
        for(float sign:{-1.f,1.f}){
            V side=cross(road.dir,up)*sign;
            driveOff(road.center+side*(road.distance-road.edge),side,!scenery&&x==0);
        }
    }
    g.user.car=BUS;g.car.build=stock(BUS);g.startJob();
    int wallet=g.user.wallet;
    driveOff(flat(10.5f,380),flat(1,0));
    driveOff(flat(120,290),flat(0,1));
    assert(g.activity==WORKING&&g.job.index==0&&g.user.wallet==wallet&&g.car.build[MODEL]==BUS);
    g.finishActivity();g.car.build=stock(COUPE);g.user.car=COUPE;
    g.startRace();g.countdown=0;
    driveOff(flat(-10.5f,380),flat(-1,0));
    driveOff(flat(-307,290),flat(0,1));
    assert(g.activity==RACING&&!g.checkpoint&&g.timer>1&&g.user.wallet==wallet);
    puts("PASS: shore clearance, open water, falls, dry-land recovery, bridges, jobs and active races.");
}

// Check the actual island obstacles at the base of every rendered cherry.
// The 3.65 m street trees in Kasumi used to be treated as soft undergrowth.
void cherryChecks(const Map& map,const vector<V>& blossoms){
    int small=0,large=0;
    for(V tip:blossoms){
        V p=flat(tip.x,tip.z);
        const Obstacle* trunk=nullptr;
        for(auto& obj:map.solid[key(p)])if(obj.leaves==0xff94be&&len2(obj.center-p)<.00001f){
            assert(obj.kind==TRUNK);
            trunk=&obj;break;
        }
        assert(trunk&&trunk->w>.2f);
        if(tip.y-height(p)<3.56f)small++;else large++;
        Car c;c.build=stock(COUPE);
        c.place(p+flat(0,c.model().length*.48f+trunk->w-.14f),0);
        c.v=flat(0,-39);c.foliage(*trunk,c.model().width*.49f,1.f/120);
        assert(c.v.z>=0&&c.impact>0&&c.leaves==0xff94be);
    }
    assert(small>0&&large>0);
    for(auto p:{flat(-12.2f,1035),flat(13,978),flat(-1586,858)}){
        bool cherry=false;
        for(auto& obj:map.solid[key(p)])
            if(obj.leaves==0xff94be&&len2(obj.center-p)<.001f&&obj.kind==TRUNK)cherry=true;
        assert(cherry);
        V dir=p.x>0?flat(1,0):flat(-1,0);
        for(int id:{COUPE,HYPER,BUS}){
            Car c;c.build=stock(id);c.place(p-dir*8,yaw(dir));c.v=dir*65;
            for(int i=0;i<60;i++)c.drive(map,{1},1.f/120,1.f/120,0,false);
            assert(dot(p-c.p,dir)>c.model().length*.43f);
        }
    }
    printf("PASS: %d short and %d tall cherry trunks, high-speed impacts in Kasumi and Sakura Quay.\n",small,large);
}
