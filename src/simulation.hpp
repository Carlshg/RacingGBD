#pragma once
#include "fleet.hpp"
#include "map.hpp"
struct Input {float throttle=0,brake=0,steer=0;bool hand=false,focus=false;};
struct Car {
    V p{},v{};
    float h=0,steer=0,yawRate=0,slip=0,spin=0,roll=0,pitch=0,rpm=.1f,impact=0;
    int gear=1;
    Build build;
    bool brakingNow=false;
    float speed()const{return len(v);}
    const Model& model()const{return cars[build[MODEL]];}
    void place(V pos,float angle){Build b=build;*this={};build=b;p=pos;h=angle;}
    void hit(V normal,float depth){
        p+=normal*depth;
        float closing=-dot(v,normal);
        if(closing<=0)return;
        v+=normal*(closing*1.22f);
        v*=1-.15f*clamp(closing/12);
        impact=std::max(impact,clamp(closing/11));
    }
    void collide(const Map& map){
        float radius=model().width*.49f;
        for(int i=-1;i<=1;i++){
            V center=p+fwd(h)*(i*(model().length*.44f-radius));
            for(auto& obj:map.solid[key(center)]){
                V off=center-obj.center;
                V d=off-flat(clamp(off.x,-obj.w,obj.w),clamp(off.z,-obj.d,obj.d));
                float rr=len2(d);
                if(rr>=sq(radius))continue;
                if(rr>.00001f)hit(norm(d),radius-sqrtf(rr));
                else{
                    bool x=obj.w-fabsf(off.x)<obj.d-fabsf(off.z);
                    hit(x?flat(copysignf(1,off.x),0):flat(0,copysignf(1,off.z)),radius);
                }
            }
        }
        auto s=map.surface(p);
        if(water(p)&&s.edge>-.88f){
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
    void drive(const Map& map,Input in,float dt,float realDt,float rain,bool focus,bool driver=true){
        const auto& spec=model();
        float speedF=dot(v,fwd(h-rearAngle)),absF=fabsf(speedF);
        float off=smooth(.2f,3.8f,map.surface(p).edge);
        float traction=mix(1.f,spec.offroad,off)*(1-.13f*rain);
        float grip=traction*handling(build);
        float input=clamp(in.steer,-1,1);
        float response=(input*steer<=0||fabsf(input)<fabsf(steer))?30:17;
        steer=damp(steer,input,focus?42:response,realDt);

        // A tap is buffered so handbrake and steering can arrive in either order.
        if(driver&&((in.hand&&!lastHand)||(in.brake>.52f&&!brakeHeld&&in.throttle>.18f)))
            breakaway=.29f;
        brakeHeld=in.brake>.52f;lastHand=in.hand;
        breakaway-=dt;
        if(driver&&speedF>8.5f&&fabsf(input)>.21f&&(breakaway>0||in.hand)&&!focus){
            if(!driftSide||input*driftSide<-.48f){
                driftSide=copysignf(1,input);driftTime=0;
            }
            breakaway=0;
        }
        driftTime+=dt;
        if(speedF<6||focus||impact>.68f||
            (driftTime>.32f&&!in.hand&&(in.throttle<.13f||steer*driftSide<.06f)))
            driftSide=0;
        float oldAngle=rearAngle;
        float targetSlip=driftSide*(.26f+.34f*fabsf(steer)+.12f*in.throttle+.09f*in.hand);
        rearAngle=damp(rearAngle,targetSlip,driftSide?7.8f:(focus?20.f:9.6f),dt);
        if(fabsf(rearAngle)<.001f)rearAngle=0;
        float drift=clamp(fabsf(rearAngle)*1.8f);
        float wheelbase=spec.length*(build[MODEL]==BUS?.57f:.62f);
        float turn=std::min(absF*tanf(.585f)/wheelbase,2.50f/(1+.022f*absF));
        float boost=focus?2.66f:1;
        float target=steer*copysignf(turn,speedF)*grip*boost*(1+.31f*drift);
        yawRate=damp(yawRate,target,focus?40:19,focus?realDt:dt);
        float turnStep=yawRate*dt;
        h=wrap(h+turnStep+rearAngle-oldAngle+spinKick*dt);
        spinKick*=expf(-4.4f*dt);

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
        float top=topSpeed(build)/3.6f;
        float power=acceleration(build)*traction;
        float slope=(height(p+forward)-height(p-forward))*.5f;
        float accel=0;
        if(drive*speedF<-.04f)accel=drive*braking(build)*traction;
        else if(drive!=0)accel=drive*power*clamp(1-.8f*sq(speedF/(drive<0?14:top)),.08f,1);
        if(absF>1||drive!=0)accel-=slope*8.5f;
        speedF+=accel*dt;
        float drag=.28f+.14f*power*sq(absF/top);
        // Rolling resistance builds progressively on grass, without an
        // instantaneous speed clamp when two wheels cross the verge.
        float dirtLimit=(100+65*(spec.offroad-.62f))/3.6f;
        float resistance=std::max(.1f,power*(1-.94f*sq(dirtLimit/top))-.28f);
        drag+=off*std::min(resistance*sq(absF/dirtLimit),power+12.f);
        if(!drive)drag+=1.35f;
        drag+=sq(steer)*smooth(8,45,absF)*(6+drift*4)+drift*2.7f;
        if(in.hand)drag+=driftSide?5.4f:14.f;
        speedF=clamp(speedF,-14,top);
        speedF-=clamp(speedF,-drag*dt,drag*dt);
        float sideForce=(focus?115.f:48.f)*grip;
        float change=lateral*(1-expf(-dt*(focus?40.f:24.f)));
        lateral-=clamp(change,-sideForce*dt,sideForce*dt);
        v=forward*speedF+side*lateral;
        V old=p;
        p+=v*dt;
        p.x=clamp(p.x,-1978,1978);p.z=clamp(p.z,-1978,1978);
        if(water(p)&&!water(old)&&map.surface(p).edge>-.88f){
            V n=flat(0,old.z<p.z?-1:1);
            if(!water(flat(old.x,p.z)))n=flat(old.x<p.x?-1:1,0);
            p=old;hit(n,.05f);
        }
        collide(map);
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

// Resolve the minimum overlap of two oriented footprints. Transmit both
// linear and angular impulses. Every vehicle keeps the result for its next step.
float bump(Car& a,Car& b){
    V delta=b.p-a.p;
    float la=a.model().length*.49f,wa=a.model().width*.48f;
    float lb=b.model().length*.49f,wb=b.model().width*.48f;
    if(len2(delta)>sq(la+lb+1.4f))return 0;
    V fa=fwd(a.h),fb=fwd(b.h),ra=right(a.h),rb=right(b.h);
    float depth=100;
    V n{};
    for(auto axis:{fa,ra,fb,rb}){
        float extent=la*fabsf(dot(axis,fa))+wa*fabsf(dot(axis,ra))+
                     lb*fabsf(dot(axis,fb))+wb*fabsf(dot(axis,rb));
        float penetration=extent-fabsf(dot(delta,axis));
        if(penetration<=0)return 0;
        if(penetration<depth){depth=penetration;n=dot(delta,axis)>=0?axis:-axis;}
    }
    float ia=1/a.model().mass,ib=1/b.model().mass;
    V offset=n*(std::max(0.f,depth-.001f)*.92f/(ia+ib));
    a.p-=offset*ia;b.p+=offset*ib;
    float closing=dot(a.v-b.v,n);
    if(closing<=.01f)return 0;
    V t=cross(n,up);
    float friction=clamp(dot(a.v-b.v,t)*.22f,-closing*.36f,closing*.36f);
    V impulse=(n*(closing*1.29f)+t*friction)/(ia+ib);
    a.v-=impulse*ia;b.v+=impulse*ib;
    float lever=dot(delta,t)*.5f;
    auto spin=[&](Car& c,float inv,float half){
        c.spinKick=clamp(c.spinKick-lever*closing*inv*.58f/(sq(half)*(ia+ib)),-3.6f,3.6f);
        c.impact=std::max(c.impact,clamp(closing*.075f));
    };
    spin(a,ia,la);spin(b,ib,lb);
    return closing;
}
constexpr int opponents=5;
int prize(int place,int difficulty){
    constexpr int places[3][3]={{6000,3600,1800},{9000,5400,2700},{13500,8100,4050}};
    return place>=1&&place<=3?places[difficulty][place-1]:0;
}
struct Bot {
    Car car;
    int road=0;
    float along=0,lane=0,pace=1,cruise=0;
    float arrived=1e8f;
    float stun=0,stuck=0,reverse=0,coast=0,avoid=0,cap=100;
    bool retired=false;
    void grid(const Path& path,float d,float speed){
        along=d;
        V f=path.dir(d,5);
        car.place(path.atDistance(d)+cross(f,up)*lane,yaw(f));
        car.v=f*speed;
        stuck=reverse=stun=avoid=0;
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
        if(loop&&along>=path.total-5&&len2(car.p-path.points.back())<sq(10))along=0;
    }
    void watch(const Car& other,bool racing){
        V gap=other.p-car.p;
        if(len2(gap)>sq(41))return;
        V front=fwd(car.h);
        float lateral=dot(gap,right(car.h)),ahead=dot(gap,front);
        if(ahead<0||fabsf(lateral)>2.35f)return;
        float space=ahead-(other.model().length+car.model().length)*.5f;
        float lead=std::max(0.f,dot(other.v,front));
        if(racing){
            if(space>1&&space<31&&lead<car.speed()+1){
                float side=fabsf(lateral)>.42f?copysignf(1,-lateral):copysignf(1,-lane);
                avoid=side*3.1f;
            }
        }else if(space<28){
            cap=std::min(cap,lead+std::max(0.f,(space-3)*1.24f));
        }
    }
    // The path feeds steering and pedal targets, never the pose of a racing
    // or nearby car. Losing grip, a collision or a missed turn costs time.
    void drive(const Map& map,const Path& path,float dt,float rain,int difficulty){
        bool race=difficulty>=0;
        if(race&&along>=path.total)return;
        locate(path,!race);
        float speed=car.speed(),look=5.1f+speed*.31f;
        if(race&&along>path.total-14&&len2(car.p-path.points.back())<=sq(13.5f)){
            along=path.total;return;
        }
        if(race)along=std::min(along,path.total-.02f);
        auto sample=[&](float d){return path.atDistance(race?d:modulo(d,path.total));};
        float goal=race?(difficulty==0?31.f:difficulty==1?45.f:65.f)*pace:cruise;
        float corner=race?10.f+difficulty*1.7f:8.f;
        int i=std::upper_bound(path.dist.begin(),path.dist.end(),along)-path.dist.begin();
        for(;i<int(path.points.size());i++){
            float distance=path.dist[i]-along;
            if(distance>180)break;
            if(i+1==int(path.points.size())&&race)break;
            V a=path.points[i]-path.points[i-1];
            V b=i+1==int(path.points.size())?path.points[1]-path.points[0]:path.points[i+1]-path.points[i];
            float angle=1-dot(norm(a),norm(b));
            if(angle<.012f)continue;
            float limit=angle>.44f?corner:angle>.1f?corner+9:corner+23;
            goal=std::min(goal,sqrtf(sq(limit)+21*std::max(0.f,distance-5)));
        }
        float laneTarget=clamp(lane+avoid,-4.75f,4.75f);
        avoid*=expf(-dt*2);
        V aim=sample(along+look);
        V tangent=norm(sample(along+look+4)-sample(along+look-4));
        V target=aim+cross(tangent,up)*laneTarget;
        float angle=wrap(yaw(target-car.p)-car.h);
        goal=std::min(goal*(1-.12f*rain),cap);
        cap=100;
        if(fabsf(angle)>.56f)goal=std::min(goal,8.f);
        if(fabsf(angle)>1.4f)goal=std::min(goal,5.f);
        float accel=race?(difficulty==0?.58f:difficulty==1?.86f:1.f):.47f;
        float pedal=clamp((goal-speed)*.65f,-1,accel);
        Input input{std::max(0.f,pedal),std::max(0.f,-pedal),clamp(angle*2.35f,-1,1)};
        if(goal<.25f&&speed<.6f)input={0,0,0,true};
        if(stun>0){
            stun-=dt;input={};
        }else if(reverse>0){
            reverse-=dt;input={0,.81f,angle>0?-1.f:1.f};
        }else{
            stuck=(speed<1.5f&&goal>2)?stuck+dt:0;
            if(stuck>1.3f){reverse=1.05f;stuck=0;}
        }
        car.drive(map,input,dt,dt,rain,false,false);
    }
};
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
enum Mode {DRIVE,GARAGE,MAP,PAUSE,RESULT,HELP,TITLE};
struct Finish {
    float age=-1,time=0;
    int race=0,rank=0,payout=0;
    bool best=false;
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
    {"ASAHI WHEEL",flat(3,389),"Ride past the illuminated river wheel"},
    {"HIKARI TOWER",flat(202,-174),"The city skyline from the tower plaza"},
    {"TORII TRAIL",flat(-3,-948),"Red gates on the shrine approach"},
    {"MOMIJI DOME",flat(-880,-1790),"A summit observatory above the pass"},
    {"EAST WIND",flat(1310,-1220),"The turbine ridge above Aoi Fields"},
    {"AOBANE DOCKS",flat(1204,720),"Gantry cranes and stacked containers"},
    {"SOUTH LIGHT",flat(140,1840),"A lighthouse on the southern headland"},
    {"KASUMI MARKET",flat(-1200,1100),"Food stalls below the castle keep"},
    {"OLD FERRY",flat(-1400,415),"The old car ferry on the Asahi River"},
    {"TEA TERRACES",flat(-600,635),"Hedgerows and a hillside teahouse"},
    {"SUNSET BATHS",flat(-1810,550),"A hot spring inn above the river"}
};
constexpr int stampCount=sizeof(stamps)/sizeof(stamps[0]);
V routeTarget(int id){return id<workshopCount?workshops[id].apron():stamps[id-workshopCount].p;}
enum Activity {ROAM,RACING,WORKING};
struct Trail {V a,b;float age;};
struct Game {
    Map map;
    Profile user;
    string savePath;
    Car car;
    vector<Bot> traffic;
    std::array<Bot,opponents> bots;
    Work job;
    Mode mode=DRIVE,back=DRIVE,returnMode=DRIVE;
    Finish finish;
    vector<Prop> cones;
    float nextSave=45,saveNotice=0,titleTime=0,runout=0;
    bool saveOK=false,hasProgress=false,saveBlocked=false;
    int titleRow=0;
    int collected()const{return __builtin_popcount(unsigned(user.resume.stamps));}
    bool finishGate()const{
        return activity==RACING&&countdown<=0&&checkpoint+1==int(race().gates.size());
    }
    Activity activity=ROAM;
    int event=0,checkpoint=0,place=0,earned=0,cam=0;
    float timer=0,countdown=0,timeOfDay=6.58f,weather=0,worldTime=0,rain=0,mist=0;
    float charge=1,used=0,drift=0,driftLife=0,toastLife=0,lookH=0,orbit=0,lookUp=0;
    bool focus=false,locked=false,quit=false,gamepad=false;
    string toast;
    Build preview;
    int row=0,menu=0,bay=0,selectedShop=0,tracked=-1;
    bool shopMap=false,places=false,directGarage=false;
    int selectedPlace=0;
    bool visiting()const{return tracked>=workshopCount;}
    bool visited(int id)const{return user.resume.stamps&(1<<id);}
    int selectedTarget()const{return places?workshopCount+selectedPlace:selectedShop;}
    Path guidance;
    float routeProgress=0,rerouteDelay=0;
    float showroom=0;
    Trail streaks[480]{};
    int nextTrail=0;
    Game(){
        car.build=user.builds[user.car];car.place(flat(-3,1048),0);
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
            if(auto f=fopen(savePath.c_str(),"rb")){
                fclose(f);saveBlocked=true;saveNotice=6;
            }
        }
        auto& r=user.resume;
        car.build=user.builds[user.car];teleport(flat(r.x,r.z),r.h);
        cam=r.camera;timeOfDay=r.hour;weather=r.weather;
        updateWeather();
    }
    bool save(){
        nextSave=45;
        if(savePath.empty())return false;
        auto& r=user.resume;
        r.camera=cam;r.hour=timeOfDay;r.weather=weather;
        if(activity==ROAM&&mode!=TITLE){
            r.x=car.p.x;r.z=car.p.z;r.h=wrap(car.h);
        }
        saveOK=!saveBlocked&&user.save(savePath);
        hasProgress|=saveOK;saveNotice=saveOK?2.3f:6;
        return saveOK;
    }
    void updateWeather(){
        rain=smooth(88,116,weather)*smooth(174,151,weather);
        mist=smooth(48,85,weather)*smooth(222,181,weather);
    }
    void sunrise(bool quay=true){
        timeOfDay=6.58f;weather=0;updateWeather();
        if(quay){tracked=-1;teleport(flat(-3,1048),0);cam=0;}
    }
    const Race& race()const{return map.races[event];}
    void message(string s,float duration=2.3f){toast=s;toastLife=duration;}
    void teleport(V pos,float h){
        finish.age=-1;runout=0;car.place(pos,h);lookH=h;orbit=lookUp=0;trafficClock=0;
        if(activity!=RACING)clearTraffic(13);
        for(auto& trail:streaks)trail.age=0;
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
        if(activity==RACING)clearTraffic(25);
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
        bay=selectedShop=id;places=shopMap=false;
        previewOnly=previewFromTitle;
        if(!previewOnly)parkAtShop(id);
        mode=GARAGE;preview=user.builds[user.car];row=MODEL;showroom=.83f;
    }
    void navigate(int id){
        tracked=id;mode=DRIVE;places=shopMap=false;
        if(tracked>=0){
            guidance=map.directions(car.p,routeTarget(id));
            routeProgress=0;rerouteDelay=1;
        }
    }
    void followDirections(float dt){
        bool work=activity==WORKING;
        if(!work&&tracked<0)return;
        if(!work&&visiting()&&len2(car.p-routeTarget(tracked))<sq(6)){
            message(stamps[tracked-workshopCount].name);
            tracked=-1;return;
        }
        if(!work&&!visiting()&&nearbyShop()==tracked&&len2(workshops[tracked].apron()-car.p)<sq(24)){
            message(gamepad?"PRESS X TO ENTER GARAGE":"PRESS G TO ENTER GARAGE");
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
            if(len2(car.p-map.races[i].path.points.front())<sq(24))return i;
        return -1;
    }
    void startRace(){
        save();tracked=-1;activity=RACING;mode=DRIVE;checkpoint=0;timer=0;countdown=3.1f;place=6;charge=1;locked=false;toastLife=0;
        auto& path=race().path;
        // Put the entire staggered grid on the first straight.
        teleport(path.points[0]+cross(path.dir(0),up)*2.3f,yaw(path.dir(0)));
        for(int i=0;i<opponents;i++){
            Bot b;b.car.build=stock((i*5+event+2)%TAXI);
            b.car.build[PRIMARY]=(i*2+3)%12;
            b.lane=(i%2?1.f:-1.f)*(2.65f-.22f*i);
            b.car.build[ENGINE]=user.difficulty;
            b.pace=1.04f-i*.044f;
            b.grid(path,(2-i/2)*8.5f+.5f,0);bots[i]=b;
        }
    }
    void startJob(){
        int id=user.car;
        if(id<TAXI){message("SELECT A TAXI, BUS OR REFUSE TRUCK");return;}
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
    void updateTraffic(float dt){
        trafficClock-=dt;
        if(trafficClock<=0){
            trafficClock=.25f;
            localCars.clear();
            for(size_t i=0;i<traffic.size();i++){
                auto& b=traffic[i];
                auto& path=map.loops[b.road];
                if(len2(b.car.p-car.p)>sq(350)){
                    b.grid(path,modulo(b.along+b.cruise*.25f,path.total),b.cruise);
                }
                if(len2(b.car.p-car.p)<sq(350))localCars.push_back(i);
            }
        }
        for(int i:localCars){
            auto& b=traffic[i];
            b.watch(car,false);
            for(int j:localCars)if(i!=j)b.watch(traffic[j].car,false);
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
    void advanceRivals(float dt){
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
        advanceRivals(dt);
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
        if(mode!=DRIVE)return;
        if(finish.visible())finish.age+=dt;
        nextSave-=dt;if(nextSave<=0)save();
        toastLife-=dt;
        if(countdown>0){
            countdown-=dt;if(countdown<=0)message("GO!",.9f);return;
        }
        focus=in.focus&&charge>0&&!locked;
        if(focus){charge=std::max(0.f,charge-dt*.115f);used=.72f;if(!charge)locked=true;}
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
        car.drive(map,in,step,dt,rain,focus);
        touchWorld(step);
        if(activity==RACING)updateRace(step);
        else{
            if(runout>0){
                advanceRivals(step);
                runout-=step;
                if(runout<=0)clearTraffic(65);
            }else updateTraffic(step);
            followDirections(step);
            if(activity==WORKING)updateJob(step);
        }
        lookH=wrap(lookH+wrap(car.h-car.rearAngle*.69f-lookH)*(1-expf(-dt*(focus?22:12))));
        for(auto& t:streaks)if(t.age>0)t.age-=step;
        if(driftLife>0&&driftLife<=step&&int(drift)>user.resume.driftBest){
            user.resume.driftBest=int(drift);
            if(drift>300)message(fmt("BEST DRIFT   %d",int(drift)),1.4f);
        }
        driftLife-=step;
        if(car.drifting()){
            if(driftLife<=0)drift=0;
            driftLife=1.35f;drift+=car.slip*step*8;
            for(float s:{-1.f,1.f}){
                V p=car.p-fwd(car.h)*(car.model().length*.3f)+right(car.h)*(car.model().width*.42f*s);
                streaks[nextTrail]={p-car.v*step,p,2.6f};nextTrail=(nextTrail+1)%480;
            }
        }
    }
};
