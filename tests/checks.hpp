#pragma once
#include "../src/control.hpp"
#include <cassert>

// A test driver uses the public throttle, brake and steering inputs. Unlike
// the isolated reward tests, these runs must travel the full routes.
void driveRoutes(const Map* scenery=nullptr){
    Game g;
    if(scenery)g.map=*scenery;
    for(int id=0;id<raceCount;id++){
        g.event=id;
        g.user.difficulty=1;
        g.startRace();
        auto& path=g.race().path;
        float d=0;
        while(g.mode==DRIVE&&g.timer<600){
            float speed=g.car.speed();
            while(d<path.total-1&&len(g.car.p-path.atDistance(d+1))<len(g.car.p-path.atDistance(d)))d++;
            float t=wrap(yaw(path.atDistance(d+6+.32f*speed)-g.car.p)-g.car.h);
            float goal=46;
            for(int i=1;i<=90;i+=4){
                float p=d+i;
                float diff=dot(path.dir(p-11),path.dir(p+11));
                if(p+11>=path.total)break;
                if(diff<.65f)goal=std::min(goal,sqrtf(100.f+21.f*std::max(0,i-5)));
                else if(diff<.96f)goal=std::min(goal,sqrtf(400.f+24.f*i));
            }
            if(fabsf(t)>1)goal=7;
            Input in={clamp((goal-speed)*1.3f),clamp((speed-goal)*1.1f),clamp(t*2.7f,-1,1)};
            g.tick(1.f/120,in);
        }
        assert(g.mode==RESULT&&g.checkpoint==int(g.race().gates.size()));
    }

    for(int id=TAXI;id<=TRUCK;id++){
        Game g; if(scenery)g.map=*scenery; g.user.car=id;g.car.build=stock(id);g.startJob();
        while(g.mode==DRIVE&&g.timer<260){
            auto& c=g.car;auto goal=g.guide();
            float t=wrap(yaw(goal-c.p)-c.h);
            float distance=len(goal-c.p),gap=len(g.destination()-c.p);
            float maxSpeed=20;
            if(g.job.via)maxSpeed=std::min(maxSpeed,sqrtf(std::max(10.f,(distance-19)*14)));
            if(fabsf(t)>.3f)maxSpeed=5;
            if(gap<36)maxSpeed=std::min(maxSpeed,sqrtf(std::max(0.f,(gap-5)*14)));
            if(gap<8)maxSpeed=0;
            float drive=clamp((maxSpeed-c.speed())*2,-1,1);
            Input in={clamp(drive),clamp(-drive),clamp(t*2.7f,-1,1)};
            if(maxSpeed==0&&c.speed()<1)in={};
            g.tick(1.f/120,in);
        }
        assert(g.mode==RESULT&&g.job.done()&&g.earned>0);
    }
}

void checks(){
    driveRoutes();
    Game g;
    assert(g.map.races.size()==raceCount);
    for(int a=0;a<workshopCount;a++){
        g.teleport(workshops[a].apron(),0);
        command(g,GARAGE_KEY);
        assert(g.mode==GARAGE&&g.bay==a);
        command(g,CANCEL);
        for(int b=0;b<workshopCount;b++){
            Path path=g.map.directions(g.car.p,b);
            assert(len(path.points.front()-workshops[a].street)<.1f);
            assert(len(path.points.back()-workshops[b].apron())<.1f);
            for(float d=0;d<path.total-14;d+=4)assert(g.map.surface(path.atDistance(d)).edge<.1f);
        }
        command(g,MAP_KEY);command(g,GARAGE_KEY);command(g,DOWN);
        int target=(a+1)%workshopCount;
        assert(g.shopMap&&g.selectedShop==target);
        command(g,ACCEPT);assert(g.mode==DRIVE&&g.tracked==target);
        g.teleport(workshops[target].apron(),0);g.followDirections(.1f);assert(g.tracked==-1);
        command(g,MAP_KEY);command(g,GARAGE_KEY);command(g,UP);command(g,JOB_KEY);
        assert(g.mode==GARAGE&&g.bay==a&&len(g.car.p-workshops[a].apron())<1);
        command(g,CANCEL);
    }
    g.teleport(flat(-3,1048),0);
    for(auto& race:g.map.races){
        assert(fabsf(race.gates.back()-race.path.total)<.01f);
        for(float d=0;d<race.path.total;d+=3)
            assert(g.map.surface(race.path.atDistance(d)).edge<0);
    }
    for(int id=0;id<carCount;id++){
        Car c;c.build=stock(id);c.place(flat(-3,1048),0);
        for(int i=0;i<480;i++)c.drive(g.map,{1},1.f/120,1.f/120,0,false);
        assert(c.speed()>12&&c.p.z<1025);
        for(int i=0;i<840;i++)c.drive(g.map,{0,1},1.f/120,1.f/120,0,false);
        assert(dot(c.v,fwd(c.h))<0);
    }
    Car normal=g.car,focus=g.car;
    normal.v=focus.v=flat(0,-29);
    for(int i=0;i<48;i++){
        normal.drive(g.map,{0,0,.7f},1.f/120,1.f/120,0,false);
        focus.drive(g.map,{0,0,.7f},1.f/120,1.f/120,0,true);
    }
    assert(focus.h>normal.h*1.6f);
    g.tick(.1f,{1,0,0,false,true});
    assert(g.focus&&g.worldTime<.04f&&g.charge<1);
    for(int i=0;i<1500;i++)g.tick(.01f,{});
    assert(!g.focus&&g.charge==1);
    for(int d=0;d<3;d++){
        assert(prize(1,d)>prize(2,d)&&prize(2,d)>prize(3,d)&&prize(3,d)>0);
        for(int pos=1;pos<=6;pos++){
            g.user.difficulty=d;
            g.startRace();g.countdown=0;
            auto& path=g.race().path;
            g.checkpoint=g.race().gates.size()-1;
            g.teleport(path.points.back(),0);
            for(int i=0;i<pos-1;i++)g.bots[i].along=path.total;
            int before=g.user.wallet;
            g.tick(.01f,{});g.tick(.01f,{});
            assert(g.mode==RESULT&&g.place==pos&&g.user.wallet-before==prize(pos,d));
            if(pos>=4)assert(g.earned==0);
            command(g,CANCEL);assert(g.activity==ROAM);
        }
    }
    for(int i=0;i<raceCount;i++){
        g.event=i;float last=999;
        for(int d=0;d<3;d++){
            g.user.difficulty=d;g.startRace();
            auto& path=g.race().path;
            float t=0;
            while(g.bots.back().along<path.total&&t<600){
                g.updateRace(.05f);t+=.05f;
            }
            assert(t<last&&t<600);last=t;
            for(auto& b:g.bots)assert(b.along==path.total);
        }
    }
    g.finishActivity();
    for(int id=TAXI;id<=TRUCK;id++){
        g.user.car=id;g.car.build=stock(id);
        command(g,JOB_KEY);assert(g.activity==WORKING);
        int start=g.user.wallet;
        for(auto& stop:g.job.stops){
            g.teleport(stop.p,0);
            assert(g.job.tick(stop.p,3,2)==0);
            g.updateJob(.5f);assert(g.job.hold>0);
            if(id==TRUCK)assert(g.user.wallet==start);
            g.updateJob(.8f);
        }
        assert(g.mode==RESULT&&g.job.load==0);
        assert(g.earned==g.user.wallet-start);
        if(id==BUS)assert(g.earned==29*300);
        if(id==TRUCK)assert(g.earned==6*850);
        if(id==TAXI){int fast=g.job.fare();g.job.clock+=50;assert(g.job.fare()<fast);}
        command(g,CANCEL);
    }
    g.finishActivity();
    g.timeOfDay=23.99f;g.weather=100;
    for(int i=0;i<200;i++)g.tick(.01f,{});
    assert(g.timeOfDay<1&&g.rain>0);
    g.weather=239.99f;g.tick(.02f,{});
    assert(g.weather<1&&g.rain==0);
    g.user=Profile();
    g.teleport(workshops[0].apron(),0);
    command(g,GARAGE_KEY);
    command(g,RIGHT);command(g,ACCEPT);
    assert(g.mode==GARAGE&&g.user.wallet==6500&&!g.user.owned[JEEP]);
    command(g,LEFT);command(g,DOWN);command(g,RIGHT);
    assert(g.user.builds[0][PRIMARY]==0);
    g.row=ENGINE;command(g,RIGHT);command(g,ACCEPT);
    assert(g.user.wallet==3850&&g.car.build[ENGINE]==1&&g.car.build[PRIMARY]==1);
    assert(topSpeed(g.car.build)>topSpeed(stock(0)));
    g.user.earn(15000);
    command(g,GARAGE_KEY);command(g,RIGHT);command(g,ACCEPT);
    assert(g.user.car==JEEP&&g.user.owned[JEEP]&&g.user.wallet==4350);
    const char* save="build/test-profile.bin";
    g.user.save(save);
    Profile loaded;
    assert(loaded.load(save)&&loaded.wallet==4350&&loaded.owned[JEEP]&&loaded.builds[0][ENGINE]);
    remove(save);
    puts("PASS: 8 full drives and 3 job routes, 7 garages and 49 road routes, world cycles, course continuity, 15 vehicles, focus, 5 bots x 8 races x 3 levels, all 18 payouts, jobs, purchases, save round trip.");
}
