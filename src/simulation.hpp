#pragma once
#include "fleet.hpp"
#include "coast.hpp"
#include "display.hpp"
#include <optional>
struct Input {float throttle=0,brake=0,steer=0;bool hand=false,focus=false,nitro=false;};
// Calibrate once on entry. Rivals still have to accelerate, brake, steer
// and find room to pass. Their positions and velocities are never scaled.
constexpr int duelDifficulty=2;
struct RaceTune {
    float speed=0,power=0,grip=0,brakes=0;
    static RaceTune match(Build player,Build rival,int level,int slot){
        // Keep small differences between the five bodies, even at the
        // extremes of the fleet (work trucks and fully tuned hypercars).
        auto relative=[](float target,float own){
            return target*clamp(.87f+.13f*own/target,.976f,1.024f);
        };
        float pace=1-slot*(level==2?.008f:.013f);
        float speedFactor=level==0?.86f:level==1?.968f:1.012f;
        float launch=level==0?.88f:level==1?.985f:1.035f;
        return {relative(topSpeed(player),topSpeed(rival))*speedFactor*pace/3.6f,
                relative(acceleration(player),acceleration(rival))*launch*pace,
                relative(handling(player),handling(rival))*(.96f+.042f*level),
                relative(braking(player),braking(rival))*(.94f+.055f*level)};
    }
};
struct Car {
    V p{},v{};
    float h=0,steer=0,yawRate=0,slip=0,spin=0,roll=0,pitch=0,rpm=.1f,impact=0;
    int gear=1;
    float tank=1,refillDelay=0,jet=0;
    bool boosting=false;
    void nitrous(Input in,float speedF,float dt){
        int stage=build[NITRO];
        boosting=stage&&in.nitro&&tank>0&&in.brake<.08f&&!in.hand&&speedF>=-.1f&&!flight&&!overWater;
        if(boosting){
            tank=std::max(0.f,tank-dt/boostSeconds(stage));
            refillDelay=1.35f;
        }else if(stage){
            refillDelay-=dt;
            if(refillDelay<=0&&speedF>3&&!in.nitro&&!flight)
                tank=clamp(tank+dt*(drifting()?.22f:.073f));
        }
        jet=damp(jet,boosting?1.f:0.f,boosting?18.f:10.f,dt);
    }
    Build build;
    bool brakingNow=false,overWater=false;
    float speed()const{return len(v);}
    const Model& model()const{return cars[build[MODEL]];}
    float lift=0,vertical=0,grade=0,flight=0;
    int ramp=-1;
    int deck=1,link=0;
    bool covered()const{
        const auto* lot=garageFloor(p);
        return lot&&(underground()||(p.z-lot->center.z<=Parking::front&&(deck<3||link)));
    }
    bool solidHere(const Obstacle& obj)const{
        if(obj.deck<0)return !garageFloor(p);
        return !obj.deck||obj.deck==deck;
    }
    float floorHeight(V point)const{
        if(auto lot=garageFloor(p)){
            // Only the two driveways follow street grades. The chase camera
            // can be behind the front wall while the car is in a side aisle.
            if(!link&&deck==1&&!lot->driveway(point.x-lot->center.x)&&p.z<=lot->center.z+Parking::front)
                return lot->level;
            // The camera and light patches can still be on the incline when
            // the front of the car has crossed the landing.
            int floor=deck,rampLink=link;
            lot->traverse(p,point,floor,rampLink);
            return lot->rise(point,floor,rampLink);
        }
        if(auto lot=garageFloor(point)){
            if(p.z>=lot->center.z+Parking::gate&&lot->driveway(p.x-lot->center.x))
                return lot->rise(point);
        }
        return lift;
    }
    V base(float offset=0)const{return ground(p,lift+offset);}
    bool underground()const{return lift<-.2f;}
    void place(V pos,float angle,int floor=1,int connector=0){
        Build b=build;*this={};build=b;p=pos;h=angle;
        if(auto lot=garageFloor(p)){
            deck=floor;link=connector;
            lift=lot->rise(p,deck,link);grade=lot->grade(p,deck,link)*cosf(h);
        }
    }
    void elevation(V old,float dt){
        if(flight>0){
            flight+=dt;
            lift+=height(old)-height(p)+vertical*dt-8.8f*dt*dt;
            vertical-=17.6f*dt;
            grade=damp(grade,clamp(vertical/std::max(9.f,speed()),-.28f,.25f),5,dt);
            if(lift<=0){impact=std::min(.53f,fabsf(vertical)*.03f+.2f);lift=flight=vertical=grade=0;}
            return;
        }
        if(auto lot=garageFloor(p)){
            lot->traverse(old,p,deck,link);
            lift=lot->rise(p,deck,link);grade=lot->grade(p,deck,link)*cosf(h);return;
        }
        deck=1;link=0;
        if(ramp<0){
            for(int i=0;i<stuntCount;i++){
                auto& s=stunts[i];
                if(!s.jump)continue;
                float d=s.length(p),side=s.side(p);
                if(d<=s.toe||d>s.lip+2||fabsf(side)>7.5f)continue;
                if(s.length(old)<=s.toe&&fabsf(side)<6.2f){ramp=i;break;}
                // The high end and flanks are solid from the outside.
                float back=s.lip+model().length*.44f-d;
                float edge=6.3f+model().width*.48f-fabsf(side);
                if(d>s.toe+1&&back>0&&edge>0){
                    if(back<edge)hit(s.axis(),back);
                    else hit(right(s.heading)*copysignf(1,side),edge);
                }
            }
        }
        if(ramp>=0){
            auto& s=stunts[ramp];
            float d=s.length(p),speedAlong=dot(v,s.axis());
            lift=clamp((d-s.toe)/(s.lip-s.toe))*s.rise;
            grade=dot(fwd(h),s.axis())*.25f;
            if(d>=s.lip||fabsf(s.side(p))>6.2f){
                flight=dt;vertical=clamp(speedAlong*.25f,0,16);ramp=-1;
            }else if(d<s.toe){ramp=-1;lift=grade=0;}
        }else lift=grade=0;
    }
    // Heading increases clockwise from north. A point on a rotating body
    // moves along cross(offset, up) in this coordinate system.
    float invInertia()const{
        return 12.f/(model().mass*(sq(model().length)+sq(model().width)));
    }
    V velocityAt(V arm)const{return v+cross(arm,up)*spinKick;}
    void impulse(V arm,V force){
        V dv=force/model().mass;
        v+=dv;
        spinKick=clamp(spinKick+dot(cross(arm,up),force)*invInertia(),-3.5f,3.5f);
        float strength=len(dv);
        impact=std::max(impact,smooth(.65f,13.f,strength));
        roll=clamp(roll-dot(dv,right(h))*.007f,-.135f,.135f);
        pitch=clamp(pitch-dot(dv,fwd(h))*.005f,-.09f,.09f);
    }
    V touch;
    u32 leaves=0;
    float rustle=0,scrape=0;
    void hit(V normal,float depth){
        p+=normal*depth;
        float closing=-dot(v,normal);
        if(closing<=0)return;
        // A wall removes inward velocity, but a scrape keeps the motion
        // down the wall. Low speed pressure does not keep bouncing the car.
        V tangent=v+normal*closing;
        v=tangent*(1-.055f*clamp(closing/12))+normal*(.085f*closing*smooth(1,9,closing));
        impact=std::max(impact,smooth(.7f,17.f,closing));
    }
    void foliage(const Obstacle& obj,float radius,float dt){
        if(lift<-.3f||lift>obj.trunkHeight)return;
        V axis=fwd(h);
        float half=model().length*.48f-radius;
        V axle=axis*clamp(dot(obj.center-p,axis),-half,half);
        V delta=p+axle-obj.center;
        float reach=radius+obj.w;
        if(len2(delta)>=sq(reach))return;
        float d=len(delta);
        V normal=d>.001f?delta/d:-axis;
        float depth=reach-d;
        float speedIn=speed();
        if(speedIn>1.3f){
            rustle=std::max(rustle,smooth(1,18,speedIn));
            leaves=obj.leaves;
            touch=ground(obj.center+normal*obj.w,obj.kind==BRUSH?.84f:1.75f);
        }
        if(obj.kind==BRUSH){
            // Compliant branches exert drag over time, once per plant per
            // physics step. The same bush barely slows down a heavy bus.
            float load=clamp(depth/reach)*clamp(speedIn*.045f,.25f,1.35f);
            v*=expf(-dt*load*1.35f/model().mass);
            return;
        }
        p+=normal*depth;
        V arm=axle-normal*radius;
        float closing=-dot(velocityAt(arm),normal);
        if(closing<=0)return;
        float lever=dot(cross(arm,up),normal);
        float effective=1/model().mass+sq(lever)*invInertia();
        impulse(arm,normal*(closing*1.035f/effective));
    }
    void collide(const Map& map,float dt=1.f/120,bool keepOnLand=true){
        float radius=model().width*.49f;
        for(auto& obj:map.solid[key(p)])if(obj.kind!=STRUCTURE)foliage(obj,radius,dt);
        for(int i=-1;i<=1;i++){
            V center=p+fwd(h)*(i*(model().length*.44f-radius));
            for(auto& obj:map.solid[key(center)]){
                if(obj.kind!=STRUCTURE||!solidHere(obj))continue;
                V off=center-obj.center;
                V d=off-flat(clamp(off.x,-obj.w,obj.w),clamp(off.z,-obj.d,obj.d));
                float rr=len2(d);
                if(rr>=sq(radius))continue;
                if(obj.leaves&&speed()>1.3f){
                    leaves=obj.leaves;rustle=std::max(rustle,smooth(1,18,speed()));
                    touch=ground(center-d,1.04f);
                }
                if(rr>.00001f)hit(norm(d),radius-sqrtf(rr));
                else{
                    bool x=obj.w-fabsf(off.x)<obj.d-fabsf(off.z);
                    hit(x?flat(copysignf(1,off.x),0):flat(0,copysignf(1,off.z)),radius);
                }
            }
        }
        if(!keepOnLand||!water(p))return;
        auto s=map.surface(p);
        if(s.edge>-.88f){
            if(s.edge<2&&water(s.center))hit(norm(s.center-p),.9f+s.edge);
            else{
                // Constrain the car to the nearest quay or riverbank.
                float dx=std::min(fabsf(p.x-21),fabsf(p.x-815));
                if(p.z>=490&&p.z<1230&&p.x>21&&p.x<815&&dx<fabsf(p.z-1230))
                    hit(flat(p.x<400?-1:1,0),dx+.25f);
                else if(p.z>490)hit(flat(0,1),1230-p.z+.25f);
                else hit(flat(0,p.z<390?-1:1),std::min(p.z-290,490-p.z)+.25f);
            }
        }
    }
    // Body yaw and the direction in which the tires carry the car are distinct.
    // On power a sliding rear axle develops a controllable slip angle. Returning
    // the stick to center or countersteering progressively plants the tires.
    float rearAngle=0,driftSide=0,breakaway=0,driftTime=0,spinKick=0;
    bool lastHand=false,brakeHeld=false;
    bool drifting()const{return fabsf(rearAngle)>.146f&&speed()>7;}
    void drive(const Map& map,Input in,float dt,float realDt,float rain,bool focus,bool driver=true,const RaceTune* tune=nullptr){
        leaves=0;
        rustle=std::max(0.f,rustle-3.6f*dt);scrape=std::max(0.f,scrape-5*dt);
        const auto& spec=model();
        nitrous(in,dot(v,fwd(h-rearAngle)),dt);
        if(boosting)in.throttle=1;
        if(flight>0){
            V previous=p;p+=v*dt;spin+=speed()*dt/.36f;
            h=wrap(h+in.steer*dt*.29f);roll=damp(roll,in.steer*.08f,5,dt);
            elevation(previous,dt);
            if(!flight)collide(map,dt,!driver);
            else for(auto& obj:map.solid[key(p)])if(obj.kind==TRUNK)foliage(obj,model().width*.49f,dt);
            return;
        }
        float speedF=dot(v,fwd(h-rearAngle)),absF=fabsf(speedF);
        auto ground=map.footing(p);
        float terrain=ground.loose*mix(1.f,.49f,ground.gravel);
        float traction=mix(1.f,.38f+.62f*spec.offroad,terrain)*(1-.13f*rain);
        float grip=traction*(tune?tune->grip:handling(build));
        float input=clamp(in.steer,-1,1);
        float response=(input*steer<=0||fabsf(input)<fabsf(steer))?30:17;
        steer=damp(steer,input,focus?42:response,realDt);

        // A tap is buffered so handbrake and steering can arrive in either order.
        if(driver&&((in.hand&&!lastHand)||(in.brake>.52f&&!brakeHeld&&in.throttle>.18f)))
            breakaway=.29f;
        brakeHeld=in.brake>.52f;lastHand=in.hand;
        breakaway-=dt;
        if(driver&&speedF>8.5f&&fabsf(input)>.21f&&(breakaway>0||in.hand)){
            if(!driftSide||input*driftSide<-.48f){
                driftSide=copysignf(1,input);driftTime=0;
            }
            breakaway=0;
        }
        driftTime+=dt;
        if(speedF<6||impact>.68f||
            (driftTime>.32f&&!in.hand&&(in.throttle<.13f||steer*driftSide<.06f)))
            driftSide=0;
        float oldAngle=rearAngle;
        float targetSlip=driftSide*(.26f+.34f*fabsf(steer)+.12f*in.throttle+.09f*in.hand);
        rearAngle=damp(rearAngle,targetSlip,driftSide?7.8f:(focus?20.f:9.6f),dt);
        if(fabsf(rearAngle)<.001f)rearAngle=0;
        float drift=clamp(fabsf(rearAngle)*1.8f);
        float wheelbase=spec.length*(build[MODEL]==BUS?.57f:.62f);
        // Long-wheelbase traffic needs full low-speed steering lock to
        // follow an urban turn without swinging into the opposing lane.
        float lock=!driver&&wheelbase>4.5f?mix(.84f,.585f,smooth(7,14,absF)):.585f;
        float turn=std::min(absF*tanf(lock)/wheelbase,2.50f/(1+.022f*absF));
        float boost=focus?mix(2.66f,1.52f,drift):1;
        float target=steer*copysignf(turn,speedF)*grip*boost*(1+.31f*drift);
        yawRate=damp(yawRate,target,focus?40:19,focus?realDt:dt);
        float turnStep=yawRate*dt;
        h=wrap(h+turnStep+rearAngle-oldAngle+spinKick*dt);
        spinKick*=expf(-(5.2f-impact*1.85f)*dt);

        // Rotate the tire contact velocity with the turn. Damp residual sideways
        // motion separately so impacts still push a car off its original line.
        float follow=clamp(.88f*traction+.1f*(focus?1:0)-.30f*drift);
        float a=turnStep*follow;
        v=flat(v.x*cosf(a)-v.z*sinf(a),v.x*sinf(a)+v.z*cosf(a));
        V forward=fwd(h-rearAngle),side=right(h-rearAngle);
        float lateral=dot(v,side);
        speedF=dot(v,forward);
        float drive=in.throttle-in.brake;
        brakingNow=drive*speedF<-.1f||in.hand;
        float top=tune?tune->speed:topSpeed(build)/3.6f;
        float power=(tune?tune->power:acceleration(build))*traction;
        float slope=(height(p+forward)-height(p-forward))*.5f+grade;
        float accel=0;
        if(drive*speedF<-.04f)accel=drive*(tune?tune->brakes:braking(build))*traction;
        else if(drive!=0)accel=drive*power*clamp(1-.8f*sq(speedF/(drive<0?14:top)),.08f,1);
        float overrun=boostPower(build[NITRO]);
        if(boosting)accel+=overrun*traction;
        if(absF>1||drive!=0)accel-=slope*8.5f;
        speedF+=accel*dt;
        float drag=.28f+.14f*power*sq(absF/top);
        // Soft ground adds load relative to the vehicle's gearing. Loose
        // tracks roll easier, and all-terrain vehicles lose less momentum.
        float rolling=.13f+.93f*(1.f-spec.offroad);
        drag+=ground.loose*mix(1.f,.31f,ground.gravel)*rolling*power*sq(absF/top);
        if(!drive)drag+=1.35f;
        drag+=sq(steer)*smooth(8,45,absF)*(6+drift*4)+drift*2.7f;
        if(in.hand)drag+=driftSide?5.4f:14.f;
        // Let a spent boost coast back to the normal limiter smoothly.
        float limit=top+(boosting?overrun*1.35f:0);
        if(speedF>limit)drag+=5.5f;
        speedF=clamp(speedF,-14,std::max(limit,absF));
        speedF-=clamp(speedF,-drag*dt,drag*dt);
        float sideForce=(focus?115.f:48.f)*grip*(1-.64f*impact);
        float change=lateral*(1-expf(-dt*(focus?40.f:24.f)));
        lateral-=clamp(change,-sideForce*dt,sideForce*dt);
        v=forward*speedF+side*lateral;
        V old=p;
        p+=v*dt;
        if(!driver){p.x=clamp(p.x,-1978,1978);p.z=clamp(p.z,-1978,1978);}
        if(!driver&&water(p)&&!water(old)&&map.surface(p).edge>-.88f){
            V n=flat(0,old.z<p.z?-1:1);
            if(!water(flat(old.x,p.z)))n=flat(old.x<p.x?-1:1,0);
            p=old;hit(n,.05f);
        }
        collide(map,dt,!driver);
        if(driver)elevation(old,dt);
        slip=fabsf(dot(v,right(h)));
        spin+=dt*speedF/.36f;
        roll=damp(roll,clamp(yawRate*speedF*.0025f,-.08f,.08f),8,dt);
        pitch=damp(pitch,clamp(-accel*.0028f,-.05f,.05f),8,dt);
        float rev=std::abs(speedF)/top*6;
        gear=speedF<-.3f?-1:std::min(6,int(rev)+1);
        rpm=damp(rpm,clamp(.19f+.32f*smooth(0,.95f,rev)+.42f*(rev-floorf(rev))+.07f*in.throttle+drift*.18f),14,dt);
        impact=std::max(0.f,impact-3*dt);
    }
};

// A rounded bumper on each oriented chassis lets corners slide past each
// other. Find the shallowest separating axis, then the actual contacting
// portion of the two faces, rather than applying a shove at their centres.
float bump(Car& a,Car& b){
    if(a.overWater||b.overWater)return 0;
    if(a.lift>b.lift+b.model().roof||b.lift>a.lift+a.model().roof)return 0;
    V delta=b.p-a.p;
    constexpr float round=.27f;
    float la=a.model().length*.49f-round,wa=a.model().width*.48f-round;
    float lb=b.model().length*.49f-round,wb=b.model().width*.48f-round;
    if(len2(delta)>sq(la+lb+2.1f))return 0;
    V fa=fwd(a.h),fb=fwd(b.h),ra=right(a.h),rb=right(b.h);
    float depth=100;
    V n{};
    auto axisTest=[&](V axis){
        float extent=la*fabsf(dot(axis,fa))+wa*fabsf(dot(axis,ra))+
                     lb*fabsf(dot(axis,fb))+wb*fabsf(dot(axis,rb))+2*round;
        float penetration=extent-fabsf(dot(delta,axis));
        if(penetration<=0)return false;
        if(penetration<depth){depth=penetration;n=dot(delta,axis)>=0?axis:-axis;}
        return true;
    };
    for(auto axis:{fa,ra,fb,rb})if(!axisTest(axis))return 0;
    if(depth<2*round){
        V nearest=delta;
        for(float x:{-la,la})for(float y:{-wa,wa})
            for(float u:{-lb,lb})for(float v:{-wb,wb}){
                V gap=delta+fb*u+rb*v-fa*x-ra*y;
                if(len2(gap)<len2(nearest))nearest=gap;
            }
        if(len2(nearest)>.0001f&&!axisTest(norm(nearest)))return 0;
    }
    V t=cross(n,up);
    // Project the contacting feature of each box onto the tangent. For
    // parallel faces this gives the middle of the overlap, for a corner
    // it gives the incident corner clipped to the other face.
    struct Feature {float low,high,plane;};
    auto feature=[&](V origin,V f,V r,float l,float w,float side){
        float center=dot(origin,t),span=0,plane=dot(origin,n)+round*side;
        for(V e:{f*l,r*w}){
            float along=dot(e,n);
            plane+=side*fabsf(along);
            if(fabsf(along)<.075f)span+=fabsf(dot(e,t));
            else center+=side*copysignf(1,along)*dot(e,t);
        }
        return Feature{center-span,center+span,plane};
    };
    Feature one=feature({},fa,ra,la,wa,1),two=feature(delta,fb,rb,lb,wb,-1);
    float mid=.5f*(std::max(one.low,two.low)+std::min(one.high,two.high));
    V armA=t*mid+n*((one.plane+two.plane)*.5f),armB=armA-delta;
    float ia=1/a.model().mass,ib=1/b.model().mass;
    V correction=n*(std::max(0.f,depth-.006f)*.77f/(ia+ib));
    a.p-=correction*ia;b.p+=correction*ib;
    V relative=a.velocityAt(armA)-b.velocityAt(armB);
    float closing=dot(relative,n);
    if(closing<=.01f)return 0;
    auto effective=[&](V axis){
        return ia+ib+sq(dot(cross(armA,up),axis))*a.invInertia()
                    +sq(dot(cross(armB,up),axis))*b.invInertia();
    };
    float normal=closing*(1+.095f*smooth(1.5f,12,closing))/effective(n);
    float slide=dot(relative,t);
    float friction=clamp(slide/effective(t),-normal*.19f,normal*.19f);
    V impulse=n*normal+t*friction;
    a.impulse(armA,-impulse);b.impulse(armB,impulse);
    if(closing>2.4f||fabsf(slide)>5.f){
        float strength=clamp((closing+.52f*fabsf(slide))/18.f);
        a.scrape=std::max(a.scrape,strength);b.scrape=std::max(b.scrape,strength);
        a.touch=b.touch=a.base(.51f)+armA;
        a.leaves=b.leaves=0;
    }
    return closing;
}
constexpr int opponents=5;
int prize(int place,int difficulty){
    constexpr int places[3][3]={{6000,3600,1800},{9000,5400,2700},{13500,8100,4050}};
    return place>=1&&place<=3?places[difficulty][place-1]:0;
}
struct DuelIntent {
    float lane=-3.3f,target=0,limit=120;
    bool push=false,rearClear=true;
};
struct Bot {
    Car car;
    int road=0;
    float along=0,lane=0,cruise=0;
    RaceTune tune;
    float boostTime=0,boostWait=0,pursuit=0;
    // Hard drivers can spend a little extra power rejoining the pack.
    // Ramp out as they close, before making a pass on the base tune.
    void chase(float gap,float dt){
        pursuit=damp(pursuit,smooth(15,175,gap),2.7f,dt);
    }
    RaceTune racePower()const{
        RaceTune a=tune;
        a.speed*=1+.105f*pursuit;
        a.power*=1+.18f*pursuit;
        a.grip*=1+.055f*pursuit;
        a.brakes*=1+.09f*pursuit;
        return a;
    }
    float maxSpeed()const{return tune.speed?racePower().speed:topSpeed(car.build)/3.6f;}
    void raceSetup(Build player,int difficulty,int slot){
        for(int part:{ENGINE,TIRES,BRAKES})
            car.build[part]=std::min(3,player[part]+(difficulty==2));
        car.build[NITRO]=difficulty?player[NITRO]:0;
        tune=RaceTune::match(player,car.build,difficulty,slot);
        pursuit=boostTime=0;boostWait=.46f+slot*.31f;
    }
    float arrived=1e8f;
    float stun=0,stuck=0,reverse=0,coast=0,avoid=0,cap=100;
    bool retired=false;
    float waiting=0,blockedTime=0,jam=0;
    bool reverseClear=true,conflict=false;
    void grid(const Path& path,float d,float speed){
        along=d;
        V f=path.dir(d,5);
        car.place(path.atDistance(d)+cross(f,up)*lane,yaw(f));
        car.v=f*speed;
        stuck=reverse=stun=avoid=waiting=blockedTime=jam=0;cap=100;
    }
    void struck(float strength){
        if(strength>1)stun=std::max(stun,clamp(strength*.025f,.08f,.81f));
    }
    // Project the car onto nearby segments only. A hairpin, crossing, or
    // finish line passing close to a different leg cannot skip half a lap.
    void locate(const Path& path,bool loop){
        float best=1e8f,distance=along;
        int i=std::max(1,int(std::lower_bound(path.dist.begin(),path.dist.end(),along-36)-path.dist.begin()));
        for(;i<int(path.points.size())&&path.dist[i-1]<along+42;i++){
            V a=path.points[i-1],axis=path.points[i]-a;
            float t=clamp(dot(car.p-a,axis)/len2(axis));
            float error=len2(car.p-a-axis*t);
            if(error<best){
                best=error;distance=mix(path.dist[i-1],path.dist[i],t);
            }
        }
        along=distance;
        if(loop&&along>=path.total-20){
            V first=path.points[1]-path.points.front();
            float t=clamp(dot(car.p-path.points.front(),first)/len2(first));
            if(len2(car.p-path.points.front()-first*t)<best||along==path.total)along=t*len(first);
        }
    }
// Decide who can enter before anyone moves. Drivers occupying the
    // junction clear it first. Compatible straight-through cars can share it.
    struct Approach {
        V node{},front{},exit{};
        float distance=0,room=0;
        bool inside=false,eligible=false,turn=false;
    };
    Approach crossing;
    void approach(const Path& path,float time){
        crossing={};reverseClear=true;conflict=false;auto& c=crossing;
        V p=car.p;
        c.node=flat(roundf(p.x/200)*200,roundf(p.z/200)*200);
        V gap=c.node-p;
        if(len2(gap)>sq(68))return;
        c.front=fwd(car.h);c.distance=dot(gap,c.front);
        c.room=c.distance-16-car.model().length*.5f;
        c.inside=fabsf(gap.x)<15.f&&fabsf(gap.z)<15.f;
        if(c.distance<0||fabsf(dot(gap,right(car.h)))>9.6f)return;
        c.exit=path.dir(modulo(along+c.distance+24,path.total),3);
        c.turn=dot(c.exit,c.front)<.88f;
        if(c.room<-.65f){c.inside=true;return;}
        if(intersection(c.node)){
            Light state=signal(c.node,fabsf(c.front.z)>.7f,time);
            if(state==STOP||(state==AMBER&&c.room>=sq(car.speed())/17))return;
        }
        c.eligible=true;
    }
    void yieldTo(const Bot& other,bool losesTie){
        const auto& a=crossing;
        if(!a.eligible)return;
        const auto& b=other.crossing;
        bool wait=false;
        if(len2(a.node-b.node)<1){
            float alignment=dot(a.front,b.front);
            bool conflict=alignment<.9f&&(alignment>-.9f||a.turn||b.turn);
            if(conflict){
                // Waiting at the line beats a fresh arrival, regardless
                // of a few centimetres of difference between bumpers.
                float ours=a.room-std::min(waiting,20.f)*2;
                float theirs=b.room-std::min(other.waiting,20.f)*2;
                bool first=theirs<ours||(theirs==ours&&losesTie);
                wait=b.inside||(b.eligible&&first);
            }
        }
        // Keep the crossing open when the outgoing lane has no room.
        V gap=other.car.p-a.node;
        float exitDistance=dot(gap,a.exit);
        if(exitDistance>8&&exitDistance<21+car.model().length+other.car.model().length*.5f&&
           fabsf(dot(gap,cross(a.exit,up))-lane)<2.6f&&other.car.speed()<2.5f&&
           dot(fwd(other.car.h),a.exit)>.7f)wait=true;
        if(wait)stopAt(a.room);
    }
    void stopAt(float room){
        float free=std::max(0.f,room-.9f);
        cap=std::min(cap,std::min(free*1.6f,sqrtf(free*11)));
    }
    void obeyLights(float time){
        V p=flat(roundf(car.p.x/200)*200,roundf(car.p.z/200)*200);
        V gap=p-car.p;
        if(len2(gap)>sq(82)||!intersection(p))return;
        V f=fwd(car.h);
        if(fabsf(dot(gap,right(car.h)))>9.6f)return;
        float room=dot(f,gap)-16-car.model().length*.5f;
        if(room<-.65f)return; // already inside the crossing
        Light state=signal(p,fabsf(f.z)>.7f,time);
        if(state==GO||(state==AMBER&&room<sq(car.speed())/17))return;
        stopAt(room);
    }
    void watch(const Car& other,bool racing,const Path* route=nullptr){
        V gap=other.p-car.p;
        if(len2(gap)>sq(racing?41:64))return;
        V front=fwd(car.h);
        float lateral=dot(gap,right(car.h)),ahead=dot(gap,front);
        float alignment=fabsf(dot(front,fwd(other.h)));
        float sideways=fabsf(dot(front,right(other.h)));
        float breadth=other.model().width*alignment+other.model().length*sideways;
        if(!racing&&car.speed()<1.25f&&other.speed()<1.25f){
            // Distinguish a mutual blockage from an ordinary line of cars.
            float heading=dot(front,fwd(other.h));
            bool opposite=heading<-.38f&&ahead>0&&ahead<(car.model().length+other.model().length)*.5f+4.4f;
            bool abreast=heading>.8f&&fabsf(ahead)<2.1f;
            if((opposite||abreast)&&fabsf(lateral)<(breadth+car.model().width)*.5f+.53f)conflict=true;
        }
        if(!racing&&ahead<0&&ahead>-6-(car.model().length+other.model().length)*.5f&&
           fabsf(lateral)<(breadth+car.model().width)*.5f+.58f)reverseClear=false;
        if(ahead<=0||fabsf(lateral)>(racing?2.35f:(breadth+car.model().width)*.5f+.36f))return;
        // The nose still points across the opposite lane as a turn
        // unwinds. Test that car against the path out of the junction.
        if(route&&ahead>4&&dot(front,fwd(other.h))<-.42f){
            float d=modulo(along+ahead,route->total);
            V side=cross(route->dir(d,3),up);
            float offset=dot(other.p-route->atDistance(d),side)-lane;
            float swept=.5f*(car.model().width+other.model().width)+.56f;
            if(fabsf(offset)>swept&&fabsf(lateral)>.65f)return;
        }
        float space=ahead-(other.model().length*alignment+other.model().width*sideways+car.model().length)*.5f;
        float lead=std::max(0.f,dot(other.v,front));
        if(racing){
            if(space>1&&space<31&&lead<car.speed()+1){
                float side=fabsf(lateral)>.42f?copysignf(1,-lateral):copysignf(1,-lane);
                avoid=side*3.1f;
            }
        }else{
            float gapLeft=std::max(0.f,space-3.1f);
            float safe=sqrtf(lead*lead+11*gapLeft);
            cap=std::min(cap,std::min(safe,lead+gapLeft*1.12f));
        }
    }
    // The path feeds steering and pedal targets, never the pose of a racing
    // or nearby car. Losing grip, a collision or a missed turn costs time.
    void drive(const Map& map,const Path& path,float dt,float rain,int difficulty,const DuelIntent* duel=nullptr){
        bool race=difficulty>=0;
        if(race&&along>=path.total)return;
        locate(path,!race);
        float speed=car.speed(),look=5.1f+speed*.31f;
        float longBody=smooth(5.5f,10.f,car.model().length);
        if(!race)look=7.6f+speed*.19f+longBody*5.4f;
        if(race&&along>path.total-14&&len2(car.p-path.points.back())<=sq(13.5f)){
            along=path.total;return;
        }
        if(race)along=std::min(along,path.total-.02f);
        auto sample=[&](float d){return path.atDistance(race?d:modulo(d,path.total));};
        RaceTune active=racePower();
        float goal=race?maxSpeed():cruise;
        if(duel)goal=duel->target;
        // Look far enough to shed the car's actual speed before a bend.
        // On splines, use curvature per metre so the same turn has the
        // same speed limit regardless of how many points describe it.
        float corner=8,brake=10,grip=1,horizon=180;
        if(race){
            grip=active.grip?active.grip:handling(car.build);
            brake=(active.brakes?active.brakes:braking(car.build))*(1.36f+.164f*difficulty)*(1-.13f*rain);
            corner=(11.8f+2.35f*difficulty)*sqrtf(grip);
            horizon=std::max(95.f,50+sq(speed+10)/brake);
        }
        float ceiling=160;
        int i=std::upper_bound(path.dist.begin(),path.dist.end(),along)-path.dist.begin();
        for(;i<int(path.points.size());i++){
            float distance=path.dist[i]-along;
            if(distance>horizon)break;
            if(i+1==int(path.points.size())&&race)break;
            V a=path.points[i]-path.points[i-1];
            V b=i+1==int(path.points.size())?path.points[1]-path.points[0]:path.points[i+1]-path.points[i];
            float angle=1-dot(norm(a),norm(b));
            if(angle<(race?.00025f:.012f))continue;
            float limit=angle>.44f?corner:angle>.1f?corner+9:corner+23;
            if(race&&angle<.44f){
                float radius=(len(a)+len(b))*.5f/sqrtf(2*angle);
                float rate=grip*(1.37f+.36f*difficulty);
                limit=clamp((sqrtf(1+.088f*rate*radius)-1)/.044f,corner,angle>.1f?corner+12:150);
            }
            if(!race&&angle>.44f)limit-=longBody*1.7f;
            float approach=race?6+speed*.08f:look+3;
            ceiling=std::min(ceiling,sqrtf(sq(limit)+brake*std::max(0.f,distance-approach)));
        }
        float laneTarget=duel?duel->lane:clamp(lane+avoid,-4.75f,4.75f);
        avoid*=expf(-dt*2);
        V aim=sample(along+look);
        V tangent=duel?path.dir(std::min(path.total,along+look),4):
            norm(sample(along+look+4)-sample(along+look-4));
        V target=aim+cross(tangent,up)*laneTarget;
        float angle=wrap(yaw(target-car.p)-car.h);
        bool push=duel&&duel->push;
        if(race&&!duel&&car.build[NITRO]){
            boostTime-=dt;boostWait-=dt;
            float power=boostPower(car.build[NITRO]);
            bool clear=ceiling>speed+7&&fabsf(angle)<.11f&&fabsf(avoid)<.8f;
            if(clear&&boostWait<=0&&car.tank>.26f&&speed>11){
                boostTime=difficulty==2?1.86f:1.18f;
                boostWait=difficulty==2?5.5f:9.f;
            }
            push=clear&&boostTime>0&&car.tank>0;
            if(push)goal+=power*1.3f;
        }
        goal=std::min(std::min(goal,ceiling)*(1-rain*(race?.076f:.12f)),cap);
        if(duel)goal=std::min(goal,duel->limit);
        cap=160;
        if(fabsf(angle)>.56f)goal=std::min(goal,8.f);
        if(fabsf(angle)>1.4f)goal=std::min(goal,5.f);
        float accel=race?(difficulty==0?.81f:difficulty==1?.96f:1.f):.47f;
        float pedal=clamp((goal-speed)*.65f,-1,accel);
        Input input{std::max(0.f,pedal),std::max(0.f,-pedal),clamp(angle*2.35f,-1,1)};
        input.nitro=push&&goal>speed+3&&fabsf(angle)<.14f;
        if(goal<.25f&&speed<.6f)input={0,0,0,true};
        if(!race){
            // A legal queue is never a reason to reverse. A vehicle
            // wedged mid-turn can make a short three-point correction.
            waiting=crossing.room<5&&crossing.room>=-.65f&&speed<2?waiting+dt:0;
            bool wedged=(crossing.inside&&fabsf(angle)>.49f)||conflict;
            blockedTime=wedged&&speed<.85f?blockedTime+dt:0;
            jam=conflict?jam+dt:std::max(0.f,jam-2*dt);
            if(blockedTime>1.8f&&reverseClear){reverse=.77f;blockedTime=0;}
            if(!reverseClear)reverse=0;
        }
        if(stun>0){
            stun-=dt;input={};
        }else if(reverse>0&&(!duel||duel->rearClear)){
            reverse-=dt;input={0,.81f,angle>0?-1.f:1.f};
        }else{
            // Once the reversing manoeuvre ends, use the forward pedal
            // to stop rolling backwards, even when the target is behind us.
            if(dot(car.v,fwd(car.h))<-.2f)input={1,0,0};
            reverse=0;
            bool blocked=duel&&speed<1.2f&&duel->limit<2.f;
            bool pinned=duel&&speed<3&&fabsf(angle)>.94f;
            stuck=(blocked||pinned||(speed<(duel?2.8f:1.5f)&&goal>2))?stuck+dt:0;
            if(stuck>(blocked?1.18f:duel?.64f:1.3f)&&(race||reverseClear)&&(!duel||duel->rearClear)){
                reverse=duel?.85f:1.05f;stuck=0;
            }
        }
        car.drive(map,input,dt,dt,rain,false,false,race&&active.speed?&active:nullptr);
    }
};
#include "duel.hpp"
struct Stop {V p;int board,leave;};
struct Work {
    vector<Stop> stops;
    V turn{};
    bool via=false;
    float changeHeading=0;
    int index=0,load=0,delivered=0,paid=0,kind=0;
    float hold=0,clock=0,distance=0;
    bool done()const{return index>=int(stops.size());}
    bool last()const{return index==int(stops.size())-1;}
    int fare()const{return 1250+int(std::max(0.f,3750-clock*80000/(distance+480)));}
    const char* action()const{
        if(kind==BUS)return last()?"END OF LINE":"BUS STOP";
        if(kind==TRUCK)return last()?"DUMP":"COLLECT BINS";
        return last()?"DROP OFF":"PICK UP";
    }
    void begin(int id,int round){
        *this={};kind=id;
        auto P=flat;
        if(id==BUS){
            stops={{P(-4,675),9,0},{P(-4,90),5,4},{P(-4,-310),8,6},{P(325,-404),3,5},{P(404,-120),4,7},{P(404,130),0,7}};
        }else if(id==TRUCK){
            stops={{P(-125,804),1,0},{P(-395,804),1,0},{P(-780,804),1,0},{P(-1070,804),1,0},
                   {P(-1310,804),1,0},{P(-1396,965),1,0},{P(-1396,1280),0,0}};
        }else{
            int city=round%3;
            auto& c=cities[city];
            float x=c.x0+200*(1+(round/3)%2),z=c.z1()-110;
            float dx=c.x1()-60-(round%2)*100;
            stops={{P(x-3,z),1,0},{P(dx,c.z0-3),0,1}};
            distance=z-c.z0+dx-x;
        }
    }
    // Returns a payment exactly once per service, even if the driver stays stopped.
    int tick(V pos,float speed,float dt){
        if(done())return 0;
        if(index>0)clock+=dt;
        if(len(pos-stops[index].p)>10||speed>1.3f){hold=0;return 0;}
        hold+=dt;
        if(hold<1.25f)return 0;
        hold=0;
        auto stop=stops[index];
        load+=stop.board-stop.leave;
        delivered+=stop.leave;
        int amount=0;
        if(kind==BUS)amount=stop.leave*300;
        if(kind==TAXI&&last())amount=fare();
        if(kind==TRUCK&&last()){delivered=load;amount=load*850;load=0;}
        index++;paid+=amount;via=false;return amount;
    }
};
enum Mode {DRIVE,GARAGE,MAP,PAUSE,RESULT,HELP,TITLE,DISPLAY,SETTINGS,EVENT};
struct Finish {
    float age=-1,time=0;
    int race=0,rank=0,payout=0;
    bool best=false,duel=false;
    int order[opponents]{},gap[opponents]{};
    bool visible()const{return age>=0&&age<11;}
};
struct Prop {
    V home,p,v;
    float lift=0,vertical=0,angle=0,age=0;
};
// These are road approaches. The landmark itself sits off the carriageway.
struct Stamp {const char* name;V p;const char* sight;};
inline const Stamp stamps[]={
    {"SAKURA FESTIVAL",flat(-4,903),"Lantern walk and the five-storey pagoda"},
    {"ASAHI PIER",flat(3,514),"Turn east for the wheel and coaster"},
    {"HIKARI TOWER",flat(202,-174),"The city skyline from the tower plaza"},
    {"TORII TRAIL",flat(-3,-948),"Red gates on the shrine approach"},
    {"MOMIJI DOME",flat(-880,-1790),"A summit observatory above the pass"},
    {"EAST WIND",flat(1310,-1220),"The turbine ridge above Aoi Fields"},
    {"AOBANE DOCKS",flat(997,699),"Container ship and twin harbour cranes"},
    {"SOUTH LIGHT",flat(140,1840),"A lighthouse on the southern headland"},
    {"KASUMI MARKET",flat(-1200,1100),"Food stalls below the castle keep"},
    {"OLD FERRY",flat(-1400,415),"The old car ferry on the Asahi River"},
    {"TEA TERRACES",flat(-600,635),"Hedgerows and a hillside teahouse"},
    {"SUNSET BATHS",flat(-1810,550),"A hot spring inn above the river"}
};
constexpr int stampCount=sizeof(stamps)/sizeof(stamps[0]);

V placeTarget(int i){
    if(i<stampCount)return stamps[i].p;
    i-=stampCount;
    if(i<parkingCount)return parking[i].street();
    return stunts[i-parkingCount].street;
}
const char* placeName(int i){
    if(i<stampCount)return stamps[i].name;
    i-=stampCount;
    return i<parkingCount?parking[i].name:stunts[i-parkingCount].name;
}
#include "atlas.hpp"
enum Debris {PANEL,LEAF,SPARK};
struct Shard {V pos,vel,tint;float life,spin;Debris type=PANEL;};
struct Crate {V center;float age=0;};
// A challenge borrows a real traffic driver, including its speed and pose.
// Its route is a randomly sized forward slice of the driver's existing loop.
struct Encounter {
    int invite=-1,rival=-1;
    float cooldown=12,left=0,origin=0;
    RNG rng{170113};
    std::optional<Race> route;
    DuelDriver driver;
    Build streetBuild;
    void dismiss(){
        invite=-1;left=0;cooldown=rng.range(32,66);
    }
};
enum Activity {ROAM,RACING,WORKING};
struct Trail {V a,b;float age;};
struct Game {
    WaterEntry dip;
    Map map;
    Profile user;
    Display display;
    Options options;
    string savePath;
    Car car;
    vector<Bot> traffic;
    vector<Car> parked;
    // The parking brake is strong enough to settle a parked car after a
    // short shove. During the impact it can still slide, yaw or hit a neighbour.
    void moveParked(float dt){
        if(!garageFloor(car.p))return;
        for(auto& c:parked){
            if(len2(c.p-car.p)>sq(190))continue;
            if(len2(c.v)>0||fabsf(c.spinKick)>.001f){
                V old=c.p;
                c.p+=c.v*dt;c.h=wrap(c.h+c.spinKick*dt);
                c.spinKick*=expf(-4.3f*dt);
                float speed=c.speed();c.spin+=speed*dt/.36f;
                c.v*=std::max(0.f,1-(2.4f+5.6f/std::max(.001f,speed))*dt);
                c.collide(map,dt);c.elevation(old,dt);
                for(auto& other:parked)if(&other!=&c&&len2(other.p-c.p)<sq(7))bump(c,other);
            }
            c.roll=damp(c.roll,0.f,10,dt);c.pitch=damp(c.pitch,0.f,10,dt);
            c.impact=std::max(0.f,c.impact-3*dt);
            bump(car,c);
        }
    }
    std::array<Bot,opponents> bots;
    Work job;
    Encounter encounter;
    Mode mode=DRIVE,back=DRIVE,returnMode=DRIVE,optionsBack=TITLE;
    Finish finish;
    vector<Prop> cones;
    vector<Shard> shards;
    RNG fragments{258427};
    float scattering=0;
    void scatter(float dt){
        scattering-=dt;
        if(scattering>0||shards.size()>200)return;
        bool plant=car.leaves!=0;
        float force=plant?car.rustle:car.scrape;
        if(force<.14f)return;
        scattering=plant?.078f:.065f;
        int count=int((5+user.graphics()[PARTICLES]*3)*force);
        for(int i=0;i<count;i++){
            V v=fwd(fragments.range(0,tau))*fragments.range(1.7f,6.1f)+up*fragments.range(1.2f,5.3f);
            v+=car.v*fragments.range(.05f,.31f);
            V tint=plant?mix(rgb(car.leaves),white,fragments.range(0,.35f)):rgb(i%2?0xff862e:0xffe773);
            shards.push_back({car.touch,v,tint,fragments.range(.66f,1.3f)*(plant?1:.29f),
                fragments.range(-15,15),plant?LEAF:SPARK});
        }
    }
    vector<Crate> crates;
    float nextSave=45,saveNotice=0,titleTime=0,runout=0;
    bool saveOK=false,hasProgress=false,saveBlocked=false;
    int titleRow=0;
    int collected()const{return __builtin_popcount(unsigned(user.resume.stamps));}
    bool liveGate()const{
        return mode==DRIVE&&activity==RACING&&countdown<=0&&checkpoint>=0&&checkpoint<int(race().gates.size());
    }
    bool finishGate()const{
        return liveGate()&&checkpoint+1==int(race().gates.size());
    }
    Activity activity=ROAM;
    int event=0,checkpoint=0,place=0,earned=0,cam=0;
    float timer=0,countdown=0,timeOfDay=6.58f,weather=0,worldTime=0,rain=0,mist=0;
    float storm=0,fog=0,lightning=0,thunder=0;
    V wind{},rainDrift{};
    float wetness()const{return std::max(rain,.68f*smooth(151,173,weather)*smooth(230,197,weather));}
    int weatherType()const{
        if(storm>.31f)return 3;
        if(fog>.22f)return 4;
        if(rain>.1f)return 2;
        return mist>.22f?1:0;
    }
    const char* weatherName()const{
        static constexpr const char* names[]={"CLEAR","CLOUDY","RAIN","STORM","FOG"};
        return names[weatherType()];
    }
    void changeWeather(int step){
        static constexpr float phase[]={0,64,100,150,198};
        weather=phase[cycle(weatherType()+step,5)];updateWeather();
    }
    float charge=1,used=0,drift=0,driftLife=0,toastLife=0,lookH=0,orbit=0,lookUp=0;
    bool focusLatch=false,boostLatch=false;
    string hint(int action)const{
        auto& b=user.controls;
        if(b.code[gamepad][action]!=Bind::Unbound)return b.name(action,gamepad);
        return b.code[!gamepad][action]!=Bind::Unbound?b.name(action,!gamepad):"";
    }
    bool focus=false,locked=false,quit=false,gamepad=false;
    string toast;
    Build preview;
    int row=0,menu=0,bay=0,tracked=-1;
    Atlas atlas;
    V waypoint{};
    bool directGarage=false;
    V routeTarget(int id)const{return id==waypointId?waypoint:targetPoint(map,id);}
    void openMap(bool garages=false){
        directGarage=garages;
        int near=nearbyRace();
        int id=activity!=ROAM?-1:garages?nearestShop():tracked>=0?tracked:near>=0?raceFirst+near:-1;
        V anchor=id==waypointId?waypoint:car.p;
        atlas.open(map,anchor,id);
        mode=MAP;
    }
    void routePin(){
        int id=atlas.selected;
        if(id<0){
            V road=map.surface(atlas.world(atlas.cursor),true).center;
            if(tracked==waypointId&&len2(road-waypoint)<sq(30)){navigate(-1);return;}
            waypoint=road;navigate(waypointId);
        }else navigate(id==tracked?-1:id);
    }
    void prepareRace(int id){
        if(activity!=ROAM||id<0||id>=raceCount)return;
        if(encounter.invite>=0)encounter.dismiss();
        if(runout>0){runout=0;clearTraffic(45);}
        finish.age=-1;back=mode;event=id;mode=EVENT;
    }
    void settings(){
        optionsBack=mode;options={};options.device=gamepad;mode=SETTINGS;
    }
    bool visiting()const{return tracked>=workshopCount;}
    bool visited(int id)const{
        return id<stampCount?bool(user.resume.stamps&(1<<id)):
            id>=stampCount+parkingCount&&bool(user.posters&(1u<<(id-stampCount-parkingCount)));
    }

    Path guidance;
    float routeProgress=0,rerouteDelay=0;
    float showroom=0;
    Trail streaks[480]{};
    int nextTrail=0;
    Game(){
        car.build=user.builds[user.car];car.place(flat(-3,1048),0);
        for(auto& lot:parking)for(int tier=1;tier<=3;tier++)
            for(float side:{-1.f,1.f})for(float z:{-42.f,0.f})for(int j=0;j<9;j++){
                int id=j+tier*7+(side>0?3:0)+(z<0?4:0);
                if(id%4==0||id%7==1||(tier==2&&j>=5&&z<0))continue;
                constexpr int models[]={VAN,HATCH,COUPE,JEEP,WAGON,SPORT};
                Car c;c.build=stock(models[id%6]);c.build[PRIMARY]=id%12;
                c.place(lot.center+flat((15+j*4)*side,z-4.4f),id%3?0:pi,tier);
                parked.push_back(c);
            }
        for(float side:{-1.f,1.f}){
            for(auto& site:stunts)for(float distance:{36.f,65.f})
                crates.push_back({ground(site.at(distance)+right(site.heading)*(side*5.7f),.69f)});
            for(auto& lot:parking)for(int tier=1;tier<=3;tier++)
                for(int n=0;n<3;n++)crates.push_back({ground(lot.center+flat(side*(20+n*1.6f),tier==2?-33.f:-14.f),lot.level*tier+.69f)});
        }
        for(auto& c:cities)for(int z=c.z0;z<=c.z1();z+=200)
            for(int j=0;j<5;j++){
                V a=flat(c.x0+7,z+32+j*4);
                if(c.contains(a))cones.push_back({a,a,{}});
            }
        for(float z:{579.f,859.f,1100.f,1310.f})
            for(int i=0;i<6;i++){
                V a=flat(8.7f-.35f*i,z+4*i);
                cones.push_back({a,a,{}});
            }
        RNG rng;
        for(int i=0;i<int(map.loops.size());i++){
            auto& path=map.loops[i];
            int count=std::max(6,int(path.total/(path.total>5000?212:153)));
            for(int j=0;j<count;j++){
                Bot b;b.road=i;
                b.car.build=stock(rng.pick(18)==0?BUS:rng.pick(TAXI+1));
                b.car.build[PRIMARY]=rng.pick(12);
                b.lane=-3.3f;b.cruise=rng.range(12,21);
                float d=path.total*(j+rng.range(.1f,.88f))/count;
                b.grid(path,d,b.cruise);
                bool tooClose=len2(b.car.p-car.p)<sq(24);
                for(auto& old:traffic)if(len2(old.car.p-b.car.p)<sq(13)){tooClose=true;break;}
                if(!tooClose)traffic.push_back(b);
            }
        }
    }
    void loadProfile(){
        if(savePath.empty())return;
        hasProgress=user.load(savePath)||user.load(savePath+".bak");
        if(!hasProgress){
            if(auto f=openGameFile(savePath)){
                fclose(f);saveBlocked=true;saveNotice=6;
            }
        }
        auto& r=user.resume;
        car.build=user.builds[user.car];teleport(flat(r.x,r.z),r.h,user.savedDeck,user.savedLink);
        // A bay may have been cleared by the driver before saving there.
        if(garageFloor(car.p))parked.erase(std::remove_if(parked.begin(),parked.end(),[&](const Car& c){
            return c.deck==car.deck&&len2(c.p-car.p)<sq((c.model().length+car.model().length)*.52f);
        }),parked.end());
        cam=r.camera;timeOfDay=r.hour;weather=r.weather;
        updateWeather();
    }
    bool save(){
        nextSave=45;
        if(savePath.empty())return false;
        auto& r=user.resume;
        r.camera=cam;r.hour=timeOfDay;r.weather=weather;
        if(activity==ROAM&&mode!=TITLE&&dip.active){
            r.x=dip.safe.p.x;r.z=dip.safe.p.z;r.h=yaw(dip.safe.dir);
            user.savedDeck=1;user.savedLink=0;
        }else if(activity==ROAM&&mode!=TITLE&&!car.flight&&car.ramp<0&&!openWater(map,car.p)){
            r.x=car.p.x;r.z=car.p.z;r.h=wrap(car.h);
            user.savedDeck=car.deck;user.savedLink=car.link;
        }
        saveOK=!saveBlocked&&user.save(savePath);
        hasProgress|=saveOK;saveNotice=saveOK?2.3f:6;
        return saveOK;
    }
    void updateWeather(){
        // Preserve the saved 240-second cycle. Rain eases into wet fog,
        // with a drying interval as the clouds lift.
        mist=smooth(39,77,weather)*smooth(237,210,weather);
        storm=smooth(131,148,weather)*smooth(184,169,weather);
        rain=smooth(82,102,weather)*smooth(193,175,weather)*(.79f+.21f*storm);
        fog=smooth(179,197,weather)*smooth(231,212,weather);
        float gust=storm*(.78f+.16f*sinf(worldTime*2.2f)+.06f*cosf(worldTime*5));
        wind=flat(1.7f+gust*13.f,.86f+gust*4.4f);
        lightning=thunder=0;
        for(float strike:{144.5f,152.1f,164.7f,174.8f}){
            float age=weather-strike;
            lightning+=storm*smooth(-.09f,0,age)*smooth(.56f,0,age);
            thunder+=storm*smooth(.91f,1.17f,age)*smooth(4.6f,1.17f,age);
        }
    }
    void sunrise(bool quay=true){
        timeOfDay=6.58f;weather=0;updateWeather();
        if(quay){tracked=-1;teleport(flat(-3,1048),0);cam=0;}
    }
    bool dueling()const{return encounter.rival>=0;}
    int raceLevel()const{return dueling()?duelDifficulty:user.difficulty;}
    const Race& race()const{return dueling()?*encounter.route:map.races[event];}
    void message(string s,float duration=2.3f){toast=s;toastLife=duration;}
    void teleport(V pos,float h,int floor=1,int connector=0){
        if(encounter.invite>=0)encounter.dismiss();
        dip={};focusLatch=boostLatch=false;
        float fuel=car.tank,delay=car.refillDelay;
        finish.age=-1;runout=0;car.place(pos,h,floor,connector);
        car.tank=fuel;car.refillDelay=delay;lookH=h;orbit=lookUp=0;trafficClock=0;
        if(activity!=RACING)clearTraffic(13);
        for(auto& trail:streaks)trail.age=0;
    }
    Rescue recoveryPoint()const{
        auto clear=[&](V p){
            if(activity!=RACING)return true;
            if(dueling())return len2(p-traffic[encounter.rival].car.p)>sq(14);
            for(auto& bot:bots)if(!bot.retired&&len2(bot.car.p-p)<sq(12))return false;
            return true;
        };
        if(dip.bridge){
            // Search along this span, using the left lane in the direction
            // of travel. Check both lanes again just before the car respawns.
            V dir=dip.travel,side=cross(dir,up);
            Rescue fallback{dip.span-side*3.3f,dir};
            for(float shift=0;shift<=180;shift+=4){
                for(float sign:{-1.f,1.f})for(float lane:{-3.3f,3.3f}){
                    V p=dip.span+dir*(shift*sign)+side*lane;
                    if(!water(p)||map.surface(p).edge>-2.f||!clear(p))continue;
                    bool busy=false;
                    if(activity!=RACING||dueling())for(auto& b:traffic)
                        if(len2(p-b.car.p)<sq(13)){busy=true;break;}
                    if(!busy)return {p,dir};
                }
            }
            return fallback;
        }
        return shoreExit(map,dip.entry,car.model().length,car.model().width,clear);
    }
    void enterWater(V previous){
        dip={};dip.active=true;dip.entry=car.p;
        auto road=map.surface(previous);
        // Remember the departure point before momentum carries us away.
        // A riverbank beside a bridge is still a normal shoreline exit.
        dip.bridge=water(previous)&&water(road.center)&&road.edge<=1;
        dip.span=road.center;
        float heading=dot(car.v,road.dir);
        if(fabsf(heading)<.5f)heading=dot(fwd(car.h),road.dir);
        dip.travel=heading<-.001f?-road.dir:road.dir;
        dip.safe=recoveryPoint();
        dip.out=dip.bridge?norm(car.p-map.surface(car.p).center):-dip.safe.dir;
        car.overWater=true;car.jet=0;car.boosting=false;car.ramp=-1;car.flight=car.grade=0;
        // A slow roll off a lip must still clear the wall as the nose drops.
        float outward=dot(car.v,dip.out);
        car.v+=dip.out*std::max(0.f,car.model().length*1.55f-outward);
        car.slip=car.rearAngle=car.yawRate=0;
        driftLife=0;focus=focusLatch=boostLatch=false;toastLife=0;
        if(encounter.invite>=0)encounter.dismiss();
    }
    void fall(float dt){
        float y=car.base().y;
        if(dip.age<0){
            dip.airTime+=dt;
            V next=car.p+car.v*dt;
            if(openWater(map,next))car.p=next;
            else car.v={};
            car.v*=expf(-.65f*dt);
            y+=car.vertical*dt-9.8f*dt*dt;
            car.vertical-=19.6f*dt;
            car.pitch=damp(car.pitch,-.32f*dot(fwd(car.h),dip.out),4,dt);
            car.roll=damp(car.roll,.18f*dot(right(car.h),dip.out),5,dt);
            if(y<=seaLevel){
                dip.splash=car.p+up*seaLevel;dip.age=0;y=seaLevel;
                car.vertical=0;car.v*=.27f;
            }
        }else{
            dip.age+=dt;
            V next=car.p+car.v*dt;
            if(openWater(map,next))car.p=next;
            car.v*=expf(-5.4f*dt);
            y=seaLevel-(.46f+.66f*car.model().roof)*smooth(0,1.05f,dip.age);
            if(dip.age>=1.12f){
                Rescue exit=recoveryPoint();
                teleport(exit.p,yaw(exit.dir));
                dip.fade=.31f;
                if(activity==WORKING)jobRoute();
                if(tracked>=0)navigate(tracked);
                message(water(exit.p)?"BACK ON THE BRIDGE":"BACK ON SHORE",1.35f);
                return;
            }
        }
        car.lift=y-height(car.p);
    }
    void reset(){
        if(activity==RACING){
            auto& path=race().path;
            float d=checkpoint?race().gates[checkpoint-1]:0;
            teleport(path.atDistance(d),yaw(path.dir(d+1)));timer+=2;
        }else{
            auto road=map.surface(car.p,true);V dir=road.dir;
            if(dot(fwd(car.h),dir)<0)dir=-dir;
            teleport(road.center,yaw(dir));
        }
    }
    void finishActivity(){
        if(encounter.invite>=0)encounter.dismiss();
        if(dueling())releaseRival();
        else if(activity==RACING)clearTraffic(25);
        finish.age=-1;runout=0;activity=ROAM;timer=countdown=0;mode=DRIVE;toastLife=0;
    }
    int nearestShop()const{
        int best=0;
        for(int i=1;i<workshopCount;i++)
            if(len2(workshops[i].apron()-car.p)<len2(workshops[best].apron()-car.p))best=i;
        return best;
    }
    int nearbyShop()const{
        int i=nearestShop();
        return len2(workshops[i].apron()-car.p)<sq(40)?i:-1;
    }
    bool previewOnly=false;
    void parkAtShop(int id){
        tracked=-1;
        V front=workshops[id].outward();
        teleport(workshops[id].apron(),yaw(front*.7f+cross(up,front)));
    }
    void enterShop(int id,bool previewFromTitle=false){
        bay=id;
        previewOnly=previewFromTitle;
        if(!previewOnly)parkAtShop(id);
        mode=GARAGE;preview=user.builds[user.car];row=MODEL;showroom=.83f;
    }
    void navigate(int id){
        tracked=id;mode=DRIVE;
        if(tracked>=0){
            guidance=map.directions(car.p,routeTarget(id));
            routeProgress=0;rerouteDelay=1;
        }
    }
    void followDirections(float dt){
        bool work=activity==WORKING;
        if(!work&&tracked<0)return;
        if(!work&&visiting()&&len2(car.p-routeTarget(tracked))<sq(tracked>=workshopCount+stampCount?15:6)){
            if(tracked<raceFirst||tracked==waypointId)message(targetName(map,tracked));
            tracked=-1;return;
        }
        if(!work&&!visiting()&&nearbyShop()==tracked&&len2(workshops[tracked].apron()-car.p)<sq(24)){
            string key=hint(Bind::Interact);
            message(key.empty()?"BIND GARAGE / RACE IN CONTROLS":"PRESS "+key+" TO ENTER GARAGE");
            tracked=-1;return;
        }
        float nearest=1e9f;
        for(size_t i=1;i<guidance.points.size();i++){
            V a=guidance.points[i-1],d=guidance.points[i]-a;
            float t=clamp(dot(car.p-a,d)/len2(d));
            float dist=len2(a+d*t-car.p);
            if(dist<nearest){
                nearest=dist;
                routeProgress=mix(guidance.dist[i-1],guidance.dist[i],t);
            }
        }
        rerouteDelay-=dt;
        if(nearest>sq(28)&&rerouteDelay<=0){
            if(work)jobRoute();
            else navigate(tracked);
        }
        if(work){
            job.via=false;
            for(size_t i=1;i+1<guidance.points.size();i++){
                float d=guidance.dist[i];
                if(d<routeProgress+14||d>guidance.total-11)continue;
                V a=guidance.dir(d-5,4),b=guidance.dir(d+5,4);
                if(dot(a,b)>.94f)continue;
                job.turn=guidance.points[i];job.via=true;
                job.changeHeading=wrap(yaw(b)-yaw(a));break;
            }
        }
    }
    int nearbyRace()const{
        for(int i=0;i<raceCount;i++)
            if(!car.lift&&len2(car.p-map.races[i].path.points.front())<sq(28))return i;
        return -1;
    }
    std::array<Bot,opponents> raceGrid()const{
        std::array<Bot,opponents> grid{};
        // Pick five different bodies near the player's class. Rotate
        // their grid order between courses, keeping the performance spread.
        std::array<int,TAXI> field{};
        for(int i=0;i<TAXI;i++)field[i]=i;
        auto rating=[](Build b){return topSpeed(b)+acceleration(b)*8+handling(b)*44;};
        float target=rating(car.build);
        std::sort(field.begin(),field.end(),[&](int a,int b){
            return fabsf(rating(stock(a))-target)<fabsf(rating(stock(b))-target);
        });
        for(int i=0;i<opponents;i++){
            Bot& b=grid[i];b.car.build=stock(field[(i+event)%opponents]);
            b.car.build[PRIMARY]=(i*2+3)%12;
            b.lane=(i%2?1.f:-1.f)*(2.65f-.22f*i);
            b.raceSetup(car.build,user.difficulty,i);
        }
        return grid;
    }
    void startRace(){
        save();tracked=-1;activity=RACING;mode=DRIVE;checkpoint=0;timer=0;countdown=3.1f;place=6;charge=1;car.tank=1;locked=false;toastLife=0;
        auto& path=race().path;
        // Put the entire staggered grid on the first straight.
        teleport(path.points[0]+cross(path.dir(0),up)*2.3f,yaw(path.dir(0)));
        bots=raceGrid();
        for(int i=0;i<opponents;i++)bots[i].grid(path,(2-i/2)*8.5f+.5f,0);
    }
    void startJob(){
        int id=user.car;
        if(id<TAXI){message("SELECT A TAXI, BUS OR REFUSE TRUCK");return;}
        if(encounter.invite>=0)encounter.dismiss();
        save();tracked=-1;activity=WORKING;mode=DRIVE;toastLife=0;timer=0;countdown=0;
        job.begin(id,user.jobs[id-TAXI]);
        finish.age=-1;if(runout>0){runout=0;clearTraffic(45);}
        jobRoute();followDirections(0);
    }
    void jobRoute(){
        guidance=map.directions(car.p,destination());
        routeProgress=0;rerouteDelay=1;
    }
    V destination()const{
        if(activity==WORKING&&!job.done())return job.stops[job.index].p;
        if(activity==RACING&&checkpoint<int(race().gates.size()))return race().path.atDistance(race().gates[checkpoint]);
        return car.p;
    }
    V guide()const{
        return activity==WORKING&&job.via?job.turn:destination();
    }
    void updateJob(float dt){
        int prev=job.index;
        int paid=job.tick(car.p,car.speed(),dt);
        if(prev==job.index)return;
        user.earn(paid);
        if(job.done()){
            user.jobs[user.car-TAXI]++;
            earned=job.paid;mode=RESULT;toastLife=0;
        }else if(user.car==TRUCK)message(fmt("%d / 6 BINS LOADED",job.load));
        else if(user.car==TAXI)message("PASSENGER ON BOARD");
        else message(fmt("+%d BOARD    -%d EXIT    +%d YEN",job.stops[prev].board,job.stops[prev].leave,paid));
        if(!job.done()){jobRoute();followDirections(0);}
        save();
    }
    void considerChallenge(float dt){
        auto& e=encounter;
        if(e.invite>=0){
            const auto& other=traffic[e.invite].car;
            if((e.left-=dt)<=0||len2(other.p-car.p)>sq(105)||dot(fwd(car.h),fwd(other.h))<.32f)
                e.dismiss();
            return;
        }
        e.cooldown-=dt;
        if(e.cooldown>0||car.lift!=0||user.car>=TAXI||tracked>=0||finish.visible()||car.speed()<5||map.surface(car.p).edge>0)return;
        e.cooldown=e.rng.range(.6f,1.3f);
        int candidates=0;
        for(int i:localCars){
            auto& other=traffic[i].car;
            if(other.build[MODEL]>=TAXI||dot(fwd(car.h),fwd(other.h))<.91f)continue;
            V gap=other.p-car.p;
            float along=dot(gap,fwd(car.h));
            if(fabsf(dot(gap,right(car.h)))>8||along< -17||along>45)continue;
            if(!e.rng.pick(++candidates))e.invite=i;
        }
        if(e.invite>=0)e.left=9;
    }
    void acceptChallenge(){
        auto& e=encounter;
        if(e.invite<0||activity!=ROAM)return;
        auto& b=traffic[e.invite];auto& loop=map.loops[b.road];
        // Find our nearest point on the same road, including across the loop seam.
        float best=1e9f,start=0;
        for(size_t i=1;i<loop.points.size();i++){
            V a=loop.points[i-1],axis=loop.points[i]-a;
            if(dot(norm(axis),fwd(car.h))<.25f)continue;
            float t=clamp(dot(car.p-a,axis)/len2(axis));
            float d=mix(loop.dist[i-1],loop.dist[i],t);
            float gap=modulo(b.along-d+loop.total*.5f,loop.total)-loop.total*.5f;
            float error=len2(car.p-a-axis*t);
            if(fabsf(gap)<115&&error<best){start=d;best=error;}
        }
        if(best>sq(18)){e.dismiss();message("RIVAL LEFT THE ROAD");return;}
        float end=start+std::min(e.rng.range(780,1850),loop.total*.82f);
        Line points={loop.atDistance(start)};
        for(int lap=0;lap<2;lap++)for(size_t i=1;i<loop.points.size();i++){
            float s=loop.dist[i]+lap*loop.total;
            if(s>start+.1f&&s<end-.1f)points.push_back(loop.points[i]);
        }
        points.push_back(loop.atDistance(modulo(end,loop.total)));
        save();
        e.route.emplace("STREET DUEL",SPRINT,points);
        e.origin=start;e.rival=e.invite;e.invite=-1;
        b.along=modulo(b.along-start+loop.total*.5f,loop.total)-loop.total*.5f;
        e.streetBuild=b.car.build;
        e.driver={};
        b.raceSetup(car.build,duelDifficulty,0);
        b.car.build[NITRO]=std::max(2,car.build[NITRO]);
        b.car.tank=1;b.car.refillDelay=0;
        b.avoid=b.stuck=b.reverse=0;b.cap=100;
        activity=RACING;timer=countdown=0;checkpoint=0;place=b.along>0?2:1;
        finish.age=-1;tracked=-1;trafficClock=0;
        message("GO!   /   "+fmt("%.2f KM",race().path.total/1000),1.2f);
    }
    void releaseRival(){
        auto& e=encounter;auto& b=traffic[e.rival];
        b.along=modulo(e.origin+b.along,map.loops[b.road].total);
        b.car.build=e.streetBuild;b.car.boosting=false;b.car.jet=0;
        b.tune={};b.pursuit=b.boostTime=b.boostWait=0;
        b.stuck=b.reverse=b.avoid=0;b.cap=100;
        e.rival=-1;e.route.reset();e.dismiss();trafficClock=0;
    }
    void updateDuel(){
        auto& r=race();auto& b=traffic[encounter.rival];
        float goal=r.gates[checkpoint];
        float gap=len(car.p-r.path.atDistance(goal));
        place=b.along>goal-gap?2:1;
        if(gap<13.5f)checkpoint++;
        bool won=checkpoint==int(r.gates.size());
        if(!won&&b.along<r.path.total)return;
        earned=won?prize(1,duelDifficulty)/3:0;
        if(won){user.earn(earned);user.duelsWon++;}
        place=won?1:2;
        finish={};finish.age=0;finish.time=timer;finish.rank=place;finish.duel=true;finish.payout=earned;
        activity=ROAM;toastLife=0;
        releaseRival();save();
    }
    // Distant traffic advances on a coarse timetable outside the draw range.
    // Nearby cars join the same fixed-step physics and collision pass as racers.
    float trafficClock=0;
    vector<int> localCars;
    // Keep the road clear when returning from a closed course or a reset.
    void clearTraffic(float radius){
        trafficClock=0;
        for(auto& b:traffic)if(len2(b.car.p-car.p)<sq(radius)){
            const auto& path=map.loops[b.road];
            b.grid(path,modulo(b.along+radius+35,path.total),b.cruise);
        }
    }
    // Last resort for an actual nose-to-nose or side-by-side lock.
    // Rejoin the same lane in a clear gap, outside the player's immediate
    // vicinity. A red light or a stopped lead vehicle never triggers this.
    bool rejoin(Bot& b){
        const auto& path=map.loops[b.road];
        for(int i=1;i<=16;i++){
            float d=modulo(b.along-10*i,path.total);
            V dir=path.dir(d,5);
            V p=path.atDistance(d)+cross(dir,up)*b.lane;
            if(len2(p-car.p)<sq(32)||map.surface(p).edge>-2.5f||
               dot(path.dir(modulo(d+14,path.total)),dir)<.96f)continue;
            bool free=true;
            for(auto& other:traffic)if(len2(p-other.car.p)<sq(16)){free=false;break;}
            if(!free)continue;
            b.grid(path,d,4);
            return true;
        }
        return false;
    }
    void updateTraffic(float dt){
        trafficClock-=dt;
        if(trafficClock<=0){
            trafficClock=.25f;
            localCars.clear();
            for(size_t i=0;i<traffic.size();i++){
                auto& b=traffic[i];
                auto& path=map.loops[b.road];
                if(int(i)==encounter.rival){localCars.push_back(int(i));continue;}
                bool nearby=len2(b.car.p-car.p)<=sq(350)||
                    (dueling()&&len2(b.car.p-traffic[encounter.rival].car.p)<sq(180));
                if(!nearby){
                    float next=modulo(b.along+b.cruise*.25f,path.total);
                    V entry=path.atDistance(next);
                    // Do not feed a stopped queue at full cruising speed
                    // from the coarse simulation outside the local area.
                    if(len2(entry-car.p)<sq(394)){
                        V dir=path.dir(next,5);
                        float speed=b.cruise;
                        for(auto& lead:traffic)if(&lead!=&b&&len2(lead.car.p-b.car.p)<sq(38)){
                            V gap=lead.car.p-b.car.p;
                            if(dot(dir,gap)<=0||fabsf(dot(gap,cross(dir,up)))>3)continue;
                            float space=dot(dir,gap)-.5f*(lead.car.model().length+b.car.model().length)-5;
                            speed=std::min(speed,std::max(0.f,space*.8f));
                        }
                        next=modulo(b.along+speed*.25f,path.total);
                        b.grid(path,next,speed);
                    }else b.grid(path,next,b.cruise);
                }
                if(nearby)localCars.push_back(i);
            }
        }
        for(int i:localCars){
            auto& b=traffic[i];
            if(i!=encounter.rival)b.approach(map.loops[b.road],worldTime);
        }
        for(int i:localCars){
            auto& b=traffic[i];
            if(i==encounter.rival){
                const auto& route=race();
                float gate=route.gates[checkpoint];
                float playerAlong=gate-len(car.p-route.path.atDistance(gate));
                auto& driver=encounter.driver;
                b.chase(playerAlong-b.along,dt);
                driver.plan(b,route.path,car,playerAlong,traffic,localCars,duelDifficulty,dt);
                b.drive(map,route.path,dt,rain,duelDifficulty,&driver.intent);
                continue;
            }
            b.obeyLights(worldTime);
            b.watch(car,false);
            for(int j:localCars)if(i!=j){
                if(j!=encounter.rival)b.yieldTo(traffic[j],i>j);
                b.watch(traffic[j].car,false,&map.loops[b.road]);
            }
            if(b.jam>6.5f&&b.conflict&&rejoin(b))continue;
            b.drive(map,map.loops[b.road],dt,rain,-1);
        }
        for(int i:localCars){
            auto& a=traffic[i];
            a.struck(bump(car,a.car));
            for(int j:localCars)if(j>i){
                auto& b=traffic[j];
                float impulse=bump(a.car,b.car);
                a.struck(impulse);b.struck(impulse);
            }
        }
    }
    void advanceRivals(float dt,float playerAlong=0){
        auto& path=race().path;
        for(auto& b:bots){
            if(b.retired)continue;
            if(b.along>=path.total){
                b.coast+=dt;
                b.car.drive(map,{},dt,dt,rain,false,false);
                if(b.coast>4&&len2(b.car.p-car.p)>sq(60))b.retired=true;
                continue;
            }
            b.watch(car,true);
            for(auto& a:bots)if(&a!=&b&&!a.retired)b.watch(a.car,true);
            if(user.difficulty==2)b.chase(playerAlong-b.along,dt);
            b.drive(map,path,dt,rain,user.difficulty);
            if(b.along>=path.total)b.arrived=timer;
        }
        for(int i=0;i<opponents;i++){
            Bot& b=bots[i];
            if(b.retired)continue;
            b.struck(bump(car,b.car));
            for(int j=0;j<i;j++)if(!bots[j].retired){
                float impulse=bump(b.car,bots[j].car);
                b.struck(impulse);bots[j].struck(impulse);
            }
        }
    }
    void updateRace(float dt){
        auto& r=race();auto& path=r.path;
        float goal=r.gates[checkpoint],last=checkpoint?r.gates[checkpoint-1]:0;
        V dest=path.atDistance(goal);
        float progress=std::max(last,goal-len(car.p-dest));
        advanceRivals(dt,progress);
        place=1;
        for(auto& b:bots)if(b.along>progress)place++;
        if(len(car.p-dest)<13.5f){
            checkpoint++;
            if(checkpoint==int(r.gates.size())){
                place=1;
                for(auto& b:bots)if(b.along>=path.total)place++;
                earned=prize(place,user.difficulty);
                user.earn(earned);
                finish={};finish.age=0;finish.time=timer;finish.race=event;
                finish.rank=place;finish.payout=earned;
                for(int i=0;i<opponents;i++){
                    finish.order[i]=i;
                    finish.gap[i]=int(ceilf(path.total-bots[i].along));
                }
                std::sort(finish.order,finish.order+opponents,[&](int a,int b){
                    if(bots[a].arrived!=bots[b].arrived)return bots[a].arrived<bots[b].arrived;
                    return bots[a].along>bots[b].along;
                });
                activity=ROAM;toastLife=0;runout=5;trafficClock=0;
                if(place==1)user.won[event]=std::max(user.won[event],user.difficulty+1);
                float& pb=user.records[event];finish.best=!pb||pb>timer;if(finish.best)pb=timer;
                save();
            }
        }
    }
    void breakPanels(V previous,float dt){
        for(auto& s:shards){
            s.pos+=s.vel*dt;
            s.vel.y-=(s.type==LEAF?7:15)*dt;
            s.vel*=expf(-dt*(s.type==LEAF?1.86f:.56f));s.life-=dt;
        }
        shards.erase(std::remove_if(shards.begin(),shards.end(),[](auto& a){return a.life<=0;}),shards.end());
        V base=car.base(.65f);
        for(auto& c:crates){
            V diff=c.center-base;
            if(c.age>0){
                c.age+=dt;
                if(c.age>28&&len2(diff)>sq(90))c.age=0;
                continue;
            }
            if(len2(diff)>sq(8)||fabsf(diff.y)>1.5f||
               fabsf(dot(diff,fwd(car.h)))>car.model().length*.5f+.69f||
               fabsf(dot(diff,right(car.h)))>car.model().width*.5f+.69f)continue;
            c.age=dt;
            RNG r{unsigned(1+worldTime*300)};
            for(int j=0;j<12;j++){
                V kick=fwd(r.range(0,tau))*r.range(1,7)+up*r.range(2,7);
                shards.push_back({c.center,car.v*r.range(.12f,.51f)+kick,rgb(j%2?0xa35025:0xe6963e),
                                  r.range(.47f,1.26f),r.range(-13,13)});
            }
            car.v*=.975f;
        }
        if(activity!=ROAM||car.speed()<3)return;
        for(int i=0;i<stuntCount;i++){
            const auto& s=stunts[i];
            if(user.posters&(1u<<i))continue;
            float a=s.length(previous)-s.poster,b=s.length(car.p)-s.poster;
            float front=car.model().length*.47f;
            if(std::min(a,b)>front||std::max(a,b)<-front||fabsf(s.side(car.p))>6.8f)continue;
            float y=s.jump?4.1f:.3f;
            V panel=ground(s.at(s.poster),y);
            float bottom=car.base().y;
            if(bottom>panel.y+5.9f||bottom+car.model().roof<panel.y)continue;
            user.posters|=1u<<i;
            user.earn(1000);charge=1;
            RNG rng{unsigned(i*17017+281)};
            V across=right(s.heading);
            for(int k=-6;k<=6;k++)for(int j=0;j<6;j++){
                V pos=panel+across*float(k)+up*(j+.5f);
                V velocity=car.v*rng.range(.24f,.94f)+up*rng.range(.6f,8)+across*rng.range(-9,9);
                shards.push_back({pos,velocity,rgb(j%2?(k%3?0xff2856:0xffae22):0x46ffe0),rng.range(.8f,1.9f),rng.range(-11,11)});
            }
            message(fmt("POSTER   %d / %d    +1000 YEN",__builtin_popcount(user.posters),stuntCount),3);
            save();
        }
    }
    void touchWorld(float dt){
        if(activity==ROAM)for(int i=0;i<stampCount;i++){
            int flag=1<<i;
            if(!(user.resume.stamps&flag)&&len2(car.p-stamps[i].p)<sq(6)){
                if(tracked==workshopCount+i)tracked=-1;
                user.resume.stamps|=flag;user.earn(700);charge=1;
                message(fmt("%s   %d / %d   +700 YEN",stamps[i].name,collected(),stampCount));
                save();
            }
        }
        for(auto& prop:cones){
            V d=prop.p-car.p;
            if(prop.age<=0&&len2(d)>64)continue;
            if(prop.age>0){
                prop.age+=dt;
                prop.p+=prop.v*dt;
                prop.vertical-=15*dt;prop.lift+=prop.vertical*dt;
                if(prop.lift<0){prop.lift=0;prop.vertical*=-.4f;}
                prop.v*=expf(-dt*(prop.lift>.05f?.9f:4.7f));
                prop.angle=std::min(pi*.48f,prop.angle+dt*6);
                if(prop.age>18&&len2(prop.home-car.p)>sq(75))prop={prop.home,prop.home,{}};
            }
            if(car.speed()>2&&prop.lift<.4f&&fabsf(dot(d,fwd(car.h)))<car.model().length*.5f+.18f&&
               fabsf(dot(d,right(car.h)))<car.model().width*.5f+.22f){
                prop.v=car.v*.71f+norm(d)*5;prop.vertical=clamp(car.speed()*.26f,2,8);
                prop.age=.01f;prop.lift=.41f;car.v*=.994f;
            }
        }
    }
    void tick(float dt,Input in){
        saveNotice-=dt;
        if(mode==TITLE)titleTime+=dt;
        if(mode==DISPLAY)display.tick(dt);
        if(mode!=DRIVE){focusLatch=boostLatch=false;return;}
        if(finish.visible())finish.age+=dt;
        nextSave-=dt;if(nextSave<=0)save();
        toastLife-=dt;
        if(countdown>0){
            countdown-=dt;if(countdown<=0)message("GO!",.9f);return;
        }
        focus=!dip.active&&in.focus&&charge>0&&!locked;
        if(focus){charge=std::max(0.f,charge-dt*.115f);used=.72f;if(!charge){locked=true;focusLatch=false;}}
        else{
            if(!in.focus)locked=false;
            used-=dt;
            if(used<0)charge=clamp(charge+dt*(.105f+std::min(10.f,car.slip)*.012f));
        }
        float step=dt*(focus?.235f:1.f);
        if(finish.visible())step*=mix(.42f,1.f,smooth(.25f,1.52f,finish.age));
        worldTime+=step;timer+=step;
        timeOfDay=modulo(timeOfDay+step*.041f,24);
        weather=modulo(weather+step,240);
        updateWeather();
        rainDrift+=wind*step;
        rainDrift.x=modulo(rainDrift.x,40);
        rainDrift.z=modulo(rainDrift.z,40);
        dip.fade=std::max(0.f,dip.fade-dt);
        V previous=car.p;
        if(!dip.active){
            car.drive(map,in,step,dt,rain,focus);
            if(!car.tank)boostLatch=false;
            if(openWater(map,car.p))enterWater(previous);
        }
        if(dip.active){
            // World time, rivals and fares keep running. A fall cannot
            // collect a reward, cross a checkpoint or complete a job.
            if(activity==RACING&&!dueling())advanceRivals(step);
            else updateTraffic(step);
            if(activity==WORKING){job.hold=0;if(job.index>0)job.clock+=step;}
            fall(step);return;
        }
        moveParked(step);
        breakPanels(previous,step);
        touchWorld(step);
        if(dueling()){updateTraffic(step);updateDuel();}
        else if(activity==RACING)updateRace(step);
        else{
            if(runout>0){
                advanceRivals(step);
                runout-=step;
                if(runout<=0)clearTraffic(65);
            }else updateTraffic(step);
            followDirections(step);
            if(activity==WORKING)updateJob(step);
            else considerChallenge(dt);
        }
        scatter(step);
        lookH=wrap(lookH+wrap(car.h-car.rearAngle*.69f-lookH)*(1-expf(-dt*(focus?22:12))));
        for(auto& t:streaks)if(t.age>0)t.age-=step;
        if(driftLife>0&&driftLife<=step&&int(drift)>user.resume.driftBest){
            user.resume.driftBest=int(drift);
            if(drift>300)message(fmt("BEST DRIFT   %d",int(drift)),1.4f);
        }
        driftLife-=step;
        if(car.drifting()&&!car.flight&&!car.lift){
            if(driftLife<=0)drift=0;
            driftLife=1.35f;drift+=car.slip*step*8;
            for(float s:{-1.f,1.f}){
                V p=car.p-fwd(car.h)*(car.model().length*.3f)+right(car.h)*(car.model().width*.42f*s);
                streaks[nextTrail]={p-car.v*step,p,2.6f};nextTrail=(nextTrail+1)%480;
            }
        }
    }
};
