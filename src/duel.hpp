#pragma once
// The challenger shares normal vehicle physics. A short horizon planner
// chooses a gap in traffic, then the regular driver works the pedals.
struct DuelDriver {
    DuelIntent intent;
    float think=0,commit=0,burst=0,delay=0;
    void plan(const Bot& bot,const Path& path,const Car& player,float playerAlong,
              const vector<Bot>& traffic,const vector<int>& nearby,int level,float dt){
        const Car& car=bot.car;
        commit-=dt;burst-=dt;delay-=dt;
        if((think-=dt)>0)return;
        think=.055f;
        float d=bot.along,speed=car.speed(),gap=playerAlong-d;
        V road=path.atDistance(d),forward=path.dir(d,3),rightward=cross(forward,up);
        float offset=dot(car.p-road,rightward);
        float ahead=std::max(0.f,dot(car.v,forward));
        // Compare reachable speeds, rather than snapping to the player's
        // velocity. Slow cars keep their own engine and top-speed limits.
        float maximum=topSpeed(car.build)/3.6f;
        float chase=clamp(gap/85.f,-1,1);
        float pace=level==0?.71f:level==1?.91f:.99f;
        float target=maximum*(pace+chase*(level==2?.025f:.075f));
        target+=std::min(5.f,std::max(0.f,player.speed()-speed)*.18f);
        float bend=0;
        for(float t:{15.f,30.f,54.f,80.f}){
            float delta=1-dot(forward,path.dir(std::min(d+t,path.total),5));
            bend=std::max(bend,delta*(1-t/102));
        }
        // The extra outside lanes leave room to go around queues that span
        // the centreline. Stop trying to pass wide on a tight corner.
        float span=mix(4.85f,speed<6?4.7f:3.2f,smooth(.05f,.52f,bend));
        struct LineChoice {float x,penalty,limit=120;};
        LineChoice lanes[5];
        for(int i=0;i<5;i++){
            float x=span*(i-2)*.5f;
            float change=fabsf(x-intent.lane);
            lanes[i]={x,.65f*fabsf(x-bot.lane)+.27f*change+
                (commit>0&&change>1.3f?6.f:0.f)};
        }
        // Project both footprints onto the road and predict overlap in each
        // lane. Account for crossing traffic and the far end of a bus.
        bool rearClear=true;
        auto scan=[&](const Car& c){
            V rel=c.p-car.p;
            if(len2(rel)>sq(148)||fabsf(car.lift-c.lift)>2.6f)return;
            float behind=-dot(rel,fwd(car.h));
            if(behind>0&&behind<(car.model().length+c.model().length)*.5f+3.5f&&
               fabsf(dot(rel,right(car.h)))<(car.model().width+c.model().width)*.5f+.25f)
                rearClear=false;
            float distance=dot(rel,forward);
            if(distance< -14)return;
            float transverse=dot(c.p-road,rightward);
            float alignment=fabsf(dot(fwd(c.h),forward));
            float across=fabsf(dot(fwd(c.h),rightward));
            float half=(car.model().length+alignment*c.model().length+across*c.model().width)*.5f;
            float clearance=(car.model().width+alignment*c.model().width+across*c.model().length)*.5f+.5f;
            float lead=dot(c.v,forward),side=dot(c.v,rightward);
            float space=distance-half;
            float closing=std::max(7.f,ahead-lead);
            float contact=clamp(space/closing,0,2.4f);
            if(space>std::max(25.f,closing*2.35f)||distance< -half-2)return;
            if(lead>ahead+4&&space>7)return;
            float projected=transverse+side*contact;
            if(fabsf(projected)>12&&fabsf(transverse)>10)return;
            for(auto& line:lanes){
                float error=fabsf(line.x-projected);
                bool alongside=space<2.6f&&distance> -half-2;
                if(alongside&&fabsf(offset-transverse)>=clearance-.45f){
                    // Stay on the same side until the rear bumper is past.
                    if((offset-transverse)*(line.x-transverse)<=0||error<clearance)
                        line.penalty+=130;
                    continue;
                }
                if(distance<=0)continue;
                if(error<clearance+.72f){
                    line.penalty+=(error<clearance?65.f:6.f)*(1-.26f*contact);
                    if(error<clearance){
                        float free=std::max(0.f,space-3.1f);
                        float follow=std::max(0.f,lead);
                        float safe=sqrtf(sq(follow)+19*free);
                        line.limit=std::min(line.limit,std::min(safe,follow+free*1.35f));
                    }
                }
                // A late change cannot instantly clear a vehicle. Brake while
                // the front wheels take us into the open lane.
                if(fabsf(projected-offset)<clearance&&space<closing*.92f){
                    float safe=std::max(0.f,lead)+std::max(0.f,space-1.6f)*1.12f;
                    line.limit=std::min(line.limit,std::max(error>=clearance?5.f:0.f,safe));
                }
            }
        };
        scan(player);
        for(int i:nearby)if(&traffic[i]!=&bot)scan(traffic[i].car);
        LineChoice best=lanes[0];
        for(auto line:lanes)if(line.penalty<best.penalty)best=line;
        if(fabsf(best.x-intent.lane)>1.3f)commit=1.05f;
        if(level&&delay<=0&&car.tank>.28f&&speed>11&&bend<.045f&&
           best.limit>speed+5&&(gap> -9||path.total-d<210)){
            burst=level==2?1.64f:1.04f;
            delay=level==2?5.8f:8.6f;
        }
        bool push=burst>0&&bend<.09f&&car.tank>0;
        intent={best.x,target+(push?boostPower(level)*1.28f:0),best.limit,push,rearClear};
    }
};
