#pragma once
#include "../src/wayfinding.hpp"
#include <cassert>

void navigationChecks(const Map& map){
    int gates=0,sloped=0;
    for(auto& race:map.races)for(float d:race.gates){
        V p=race.path.atDistance(d),f=race.path.dir(d,12);
        RoadGate gate(p,f);
        for(float s:{-1.f,1.f}){
            V foot=gate.frame({s*gate.half,0,0});
            assert(len(foot-ground(p+cross(f,up)*7*s,.02f))<.002f);
        }
        assert(dot(gate.frame.y,roadNormal(p))>.994f);
        gates++;sloped+=fabsf(gate.frame.x.y)>.09f;
    }
    assert(sloped>0);
    Path path;
    path.append({flat(0,-919),flat(0,-1000),flat(200,-1000)});
    RoadArrow north(path,18),bend(path,81),east(path,117);
    assert(north.forward.z<-.99f&&north.p.x<0&&east.forward.x>.99f);
    assert(bend.turn>.99f&&bend.forward.x>.65f&&bend.forward.z<-.65f);
    Mesh arrows;
    routeArrows(arrows,path,0,0,false);
    assert(!arrows.v.empty());
    for(auto& v:arrows.v)assert(fabsf(v.p.y-height(v.p)-.125f)<.001f);
    Mesh end;
    routeArrows(end,path,path.total-4,0,true);assert(end.v.empty());
    printf("PASS: %d gates with both feet grounded, %d banked crossings and terrain-following route arrows.\n",gates,sloped);
}

void rivalryChecks(const Map* scenery=nullptr){
    Game g;
    if(scenery)g.map=*scenery;
    g.event=raceCount-1;
    for(int model:{COUPE,JEEP,MUSCLE,HYPER}){
        g.user.car=model;
        float lastTop[3]{};
        for(int parts=0;parts<=3;parts++){
            g.car.build=stock(model);
            for(int i:{ENGINE,TIRES,BRAKES,NITRO})g.car.build[i]=parts;
            float prior=0;
            for(int difficulty=0;difficulty<3;difficulty++){
                g.user.difficulty=difficulty;
                auto grid=g.raceGrid();
                float sum=0;
                for(auto& bot:grid){
                    sum+=bot.maxSpeed();
                    assert(bot.car.build[NITRO]==(difficulty?parts:0));
                    if(difficulty==2){
                        assert(bot.maxSpeed()*3.6f>topSpeed(g.car.build)*.94f);
                        auto base=bot.racePower();
                        bot.chase(1500,5);
                        assert(bot.maxSpeed()>base.speed*1.1f&&bot.maxSpeed()<base.speed*1.11f);
                        bot.chase(-200,5);
                        assert(fabsf(bot.maxSpeed()-base.speed)<.001f);
                    }
                }
                assert(sum>prior&&sum>lastTop[difficulty]);
                prior=lastTop[difficulty]=sum;
            }
        }
    }
    // A repeatable 3:42 reference run including a seven-second launch.
    // Feed the reference distance only. The five drivers race each other
    // with regular road physics and contact, with no solid ghost car.
    g.user.car=COUPE;g.car.build=stock(COUPE);
    for(int part:{ENGINE,TIRES,BRAKES,NITRO})g.car.build[part]=2;
    g.startRace();g.car.p=flat(-1911,1355);
    float length=g.race().path.total;
    float rate=(length-13)/(222-3.5f);
    constexpr float step=1.f/60;
    for(int tick=1;tick<=222*60;tick++){
        float t=g.timer=tick*step;
        g.advanceRivals(step,t<7?t*t*rate/14:(t-3.5f)*rate);
    }
    float worst=0,best=length;
    for(auto& b:g.bots){
        float gap=length-b.along;
        best=std::min(best,gap);worst=std::max(worst,gap);
    }
    printf("Island Loop Hard at 222 s, stage 2 Kaze RS, first / last rival remaining: %.0f / %.0f m\n",best,worst);
    assert(best<300&&worst<780);
}

void waterfrontChecks(const Map& map){
    int hikari=0,bamboo=0,hedges=0,trunks=0;
    Map local;
    for(int i=0;i<gridSize*gridSize;i++)for(auto& o:map.solid[i]){
        if(key(o.center)!=i||!o.leaves)continue;
        if(o.kind==TRUNK){
            if(o.leaves==0x9aca4b&&cities[0].contains(o.center))hikari++;
            if(o.leaves==0x78b951)bamboo++;
            Car c;c.build=stock(COUPE);
            c.place(o.center+flat(0,c.model().length*.48f+o.w-.12f),0);
            c.v=flat(0,-26);c.foliage(o,c.model().width*.49f,1.f/120);
            assert(c.v.z>=0&&c.impact>0&&c.leaves==o.leaves);
            trunks++;
        }else if(o.kind==STRUCTURE){
            assert(std::max(o.w,o.d)>2&&std::min(o.w,o.d)<1);
            // Probe both orientations from the road side of each hedge.
            for(auto& objects:local.solid)objects.clear();
            local.block(o.center,o.w*2,o.d*2,0,o.leaves);
            V axis=o.w>o.d?flat(0,1):flat(1,0);
            Car c;c.build=stock(COUPE);
            c.place(o.center-axis*(c.model().length*.44f+std::min(o.w,o.d)-.12f),yaw(axis));
            c.v=axis*20;c.collide(local,1.f/120,false);
            assert(c.leaves==o.leaves&&dot(c.v,axis)<=0);
            hedges++;
        }
    }
    assert(trunks&&hikari&&bamboo&&hedges);
    printf("PASS: solid impacts on %d trunks including %d green Hikari trees and %d bamboo stems, %d hedges.\n",trunks,hikari,bamboo,hedges);
    // Exercise both directions with the longest body and the low coupe.
    for(int id:{COUPE,BUS})for(int sign:{1,-1})for(bool pier:{true,false}){
        float a=pier?3:826,b=pier?252:1003;
        V start=flat(sign>0?a:b,pier?514:695);
        Car c;c.build=stock(id);c.place(start,pi*.5f*sign);c.v=flat(13*sign,0);
        for(int i=0;i<5000&&fabsf(c.p.x-start.x)<b-a;i++){
            assert(!openWater(map,c.p)&&!map.footing(c.p).loose);
            c.drive(map,{c.speed()<13?1.f:0.f},1.f/120,1.f/120,0,false);
            assert(!c.impact);
        }
        assert(fabsf(c.p.x-start.x)>=b-a);
    }
    assert(openWater(map,flat(78,395))&&openWater(map,flat(190,551)));
    auto& ride=coaster();
    assert(len(ride.track[0].o-ride.track[ride.count].o)<.001f);
    for(int i=0;i<ride.count;i++){
        auto& f=ride.track[i];assert(pierDeck(f.o)&&f.o.y>8&&f.y.y>.42f);
        assert(ride.distance[i+1]>ride.distance[i]&&ride.seconds[i+1]>ride.seconds[i]);
    }
    puts("PASS: Asahi Pier and Aobane Port, both directions in coupe and bus, coaster clearance and loop.");
}
