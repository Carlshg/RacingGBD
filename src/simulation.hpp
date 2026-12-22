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
    // Longitudinal engine/brake forces, lateral tire slip and a speed-sensitive yaw servo.
    // Split the real-time steering response from world time for the focus ability.
    void drive(const Map& map,Input in,float dt,float realDt,float rain,bool focus){
        const auto& spec=model();
        V forward=fwd(h),side=right(h);
        float speedF=dot(v,forward),absF=fabsf(speedF);
        float off=smooth(.2f,3.8f,map.surface(p).edge);
        float traction=mix(1.f,spec.offroad,off)*(1-.15f*rain);
        float grip=traction*handling(build);
        steer=damp(steer,in.steer,focus?22:9,realDt);
        float reverse=speedF<-.1f?-1.f:1.f;
        float target=steer*reverse*std::min(absF*.235f,2.38f/(1+absF*.042f))*grip;
        if(in.hand)target*=1.33f;
        if(focus)target*=1.87f;
        yawRate=damp(yawRate,target,focus?24:8,dt);
        h=wrap(h+yawRate*dt);
        forward=fwd(h);side=right(h);
        float lateral=dot(v,side);
        speedF=dot(v,forward);
        float drive=in.throttle-in.brake;
        brakingNow=(in.brake>0&&speedF>0)||(in.throttle>0&&speedF<-.1f)||in.hand;
        float top=topSpeed(build)/3.6f;
        float power=acceleration(build)*traction;
        float slope=(height(p+forward)-height(p-forward))*.5f;
        float accel=0;
        if(drive*speedF<-.04f)accel=drive*braking(build)*traction;
        else if(drive!=0)accel=drive*power*clamp(1-.8f*sq(speedF/(drive<0?14:top)),.08f,1);
        if(absF>1||drive!=0)accel-=slope*8.5f;
        speedF+=accel*dt;
        float drag=.28f+.14f*power*sq(absF/top)+off*(1-spec.offroad*.92f)*absF*.78f;
        if(!drive)drag+=.9f;
        if(in.hand)drag+=7.5f;
        speedF=clamp(speedF,-14,top);
        speedF-=clamp(speedF,-drag*dt,drag*dt);
        // Friction saturates in a drift. Lifting the handbrake progressively restores grip.
        float sideForce=(in.hand?3.2f:31.5f)*grip*(focus?2.45f:1.f);
        float change=lateral*(1-expf(-dt*(in.hand?1.1f:9.9f)*(focus?2.1f:1.f)));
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
        slip=fabsf(lateral);
        spin+=dt*speedF/.36f;
        roll=damp(roll,clamp(yawRate*speedF*.0025f,-.08f,.08f),6,dt);
        pitch=damp(pitch,clamp(-accel*.0028f,-.05f,.05f),6,dt);
        float rev=std::abs(speedF)/top*6;
        gear=speedF<-.3f?-1:std::min(6,int(rev)+1);
        rpm=damp(rpm,clamp(.19f+.32f*smooth(0,.95f,rev)+.42f*(rev-floorf(rev))+.07f*in.throttle),14,dt);
        impact=std::max(0.f,impact-3*dt);
    }
};
constexpr int opponents=5;
int prize(int place,int difficulty){
    constexpr int places[3][3]={{6000,3600,1800},{9000,5400,2700},{13500,8100,4050}};
    return place>=1&&place<=3?places[difficulty][place-1]:0;
}
struct Bot {
    Car car;
    float along=0,lane=0,pace=0,vel=0,slow=0;
    int road=0;
    void follow(const Path& path,float dt,float speed,float accel,bool loop){
        float d=std::max(along,0.f);
        float turn=0;
        for(int i=1;i<=8;i++){
            float pos=d+i*std::max(vel*.25f,4.f);
            V a=path.dir(pos-8,6),b=path.dir(pos+8,6);
            if(len2(a)>.5f&&len2(b)>.5f)
                turn=std::max(turn,(1-dot(a,b))*(1-i*.061f));
        }
        float goal=speed*pace*(1-.73f*clamp(turn*1.65f))*(1-.64f*slow);
        slow=std::max(0.f,slow-dt*1.7f);
        vel+=clamp(goal-vel,-22*dt,accel*dt);
        along+=vel*dt;
        if(loop&&along>=path.total)along-=path.total;
        if(!loop)along=std::min(along,path.total);
        V dir=path.dir(along,8);
        if(along<=0)dir=path.dir(0);
        V p=path.atDistance(along)+dir*std::min(along,0.f);
        car.h=yaw(dir);
        car.p=p+right(car.h)*lane;
        car.v=dir*vel;car.spin+=dt*vel/.355f;
        car.brakingNow=goal<vel-1;
    }
};
struct Stop {V p;int board,leave;};
struct Work {
    vector<Stop> stops;
    V turn{};
    bool via=false;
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
    void routeToNext(V from){
        via=false;
        if(done())return;
        V end=stops[index].p;
        if(fabsf(end.x-from.x)<26||fabsf(end.z-from.z)<26)return;
        // All job legs follow the grid. Give a turn at the intermediate intersection.
        bool northFirst=kind==TAXI||(kind==BUS&&index==3);
        turn=northFirst?flat(from.x,end.z):flat(end.x,from.z);
        via=true;
    }
    // Returns a payment exactly once per service, even if the driver stays stopped.
    int tick(V pos,float speed,float dt){
        if(done())return 0;
        if(index>0)clock+=dt;
        if(via&&(len(pos-turn)<24||len(pos-stops[index].p)<len(turn-stops[index].p)-15))via=false;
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
        index++;paid+=amount;routeToNext(stop.p);return amount;
    }
};
enum Mode {DRIVE,GARAGE,MAP,PAUSE,RESULT,HELP};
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
    Mode mode=DRIVE,back=DRIVE;
    Activity activity=ROAM;
    int event=0,checkpoint=0,place=0,earned=0,cam=0;
    float timer=0,countdown=0,timeOfDay=14.75f,weather=0,worldTime=0,rain=0,mist=0;
    float charge=1,used=0,drift=0,driftLife=0,toastLife=0,lookH=0,orbit=0;
    bool focus=false,locked=false,quit=false,gamepad=false;
    string toast;
    Build preview;
    int row=0,menu=0,bay=0,selectedShop=0,tracked=-1;
    bool shopMap=false;
    Path guidance;
    float routeProgress=0,rerouteDelay=0;
    float showroom=0;
    Trail streaks[480]{};
    int nextTrail=0;
    Game(){
        car.build=user.builds[user.car];car.place(flat(-3,1048),0);
        RNG rng;
        for(int i=0;i<int(map.loops.size());i++)for(int j=0;j<10;j++){
            Bot b;b.road=i;
            b.car.build=stock(rng.pick(TAXI+2));
            b.car.build[PRIMARY]=rng.pick(12);
            b.along=map.loops[i].total*(j+.17f)/10;
            b.pace=rng.range(.73f,1.08f);b.vel=15;b.lane=-3.1f;
            b.follow(map.loops[i],0,18,4,true);
            traffic.push_back(b);
        }
    }
    void save(){user.save(savePath);}
    const Race& race()const{return map.races[event];}
    void message(string s,float duration=2.3f){toast=s;toastLife=duration;}
    void teleport(V pos,float h){
        car.place(pos,h);lookH=h;orbit=0;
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
        activity=ROAM;timer=countdown=0;mode=DRIVE;toastLife=0;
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
    void enterShop(int id){
        tracked=-1;bay=selectedShop=id;shopMap=false;
        V front=workshops[id].outward();
        teleport(workshops[id].apron(),yaw(front*.7f+cross(up,front)));
        mode=GARAGE;preview=user.builds[user.car];row=MODEL;showroom=.83f;
    }
    void navigate(int id){
        tracked=id;mode=DRIVE;shopMap=false;
        if(tracked>=0){
            guidance=map.directions(car.p,id);
            routeProgress=0;rerouteDelay=1;
        }
    }
    void followDirections(float dt){
        if(tracked<0)return;
        if(nearbyShop()==tracked&&len2(workshops[tracked].apron()-car.p)<sq(24)){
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
        if(nearest>sq(28)&&rerouteDelay<=0)navigate(tracked);
    }
    int nearbyRace()const{
        for(int i=0;i<raceCount;i++)
            if(len2(car.p-map.races[i].path.points.front())<sq(24))return i;
        return -1;
    }
    void startRace(){
        tracked=-1;activity=RACING;mode=DRIVE;checkpoint=0;timer=0;countdown=3.1f;place=6;charge=1;locked=false;toastLife=0;
        auto& path=race().path;
        // Put the entire staggered grid on the first straight.
        teleport(path.points[0]+cross(path.dir(0),up)*2.3f,yaw(path.dir(0)));
        for(int i=0;i<opponents;i++){
            Bot b;b.car.build=stock((i*3+event+2)%TAXI);
            b.car.build[PRIMARY]=(i*2+3)%12;
            b.lane=(i%2?1.f:-1.f)*(2.65f-.22f*i);
            b.along=(2-i/2)*8.5f+.5f;
            b.pace=1.04f-i*.044f;
            b.follow(path,0,0,0,false);bots[i]=b;
        }
    }
    void startJob(){
        int id=user.car;
        if(id<TAXI){message("SELECT A TAXI, BUS OR REFUSE TRUCK");return;}
        tracked=-1;activity=WORKING;mode=DRIVE;toastLife=0;timer=0;countdown=0;
        job.begin(id,user.jobs[id-TAXI]);
        V direction=id==TRUCK?flat(-1,0):flat(0,-1);
        teleport(job.stops.front().p-direction*65,yaw(direction));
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
        save();
    }
    void contact(Bot& b){
        V d=car.p-b.car.p;
        if(len2(d)>144)return;
        float dist=car.model().width*.44f+b.car.model().width*.44f;
        for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++){
            V gap=car.p-b.car.p+fwd(car.h)*(i*car.model().length*.29f)-fwd(b.car.h)*(j*b.car.model().length*.29f);
            float l=len(gap);if(l>=dist||l<.01f)continue;
            V n=gap/l;
            float delta=dot(b.car.v-car.v,n);
            if(delta>0){
                car.v+=n*(delta*1.28f*b.car.model().mass/(car.model().mass+b.car.model().mass));
                b.slow=.92f;car.impact=clamp(delta*.065f);
            }
            car.p+=n*(dist-l);return;
        }
    }
    void updateRace(float dt){
        auto& r=race();auto& path=r.path;
        float goal=r.gates[checkpoint],last=checkpoint?r.gates[checkpoint-1]:0;
        V dest=path.atDistance(goal);
        float progress=std::max(last,goal-len(car.p-dest));
        place=1;
        for(auto& b:bots){
            int d=user.difficulty;
            float maxSpeed=(d==0?32.f:d==1?47.f:62.f);
            float power=(d==0?5.4f:d==1?8.2f:11.2f);
            b.follow(path,dt,maxSpeed*(1-rain*.15f),power,false);
            if(b.along>progress)place++;
            if(b.along<path.total)contact(b);
        }
        if(len(car.p-dest)<13.5f){
            checkpoint++;
            if(checkpoint==int(r.gates.size())){
                place=1;
                for(auto& b:bots)if(b.along>=path.total-13.5f)place++;
                earned=prize(place,user.difficulty);
                mode=RESULT;user.earn(earned);
                if(place==1)user.won[event]=std::max(user.won[event],user.difficulty+1);
                float& pb=user.records[event];if(!pb||pb>timer)pb=timer;
                save();
            }
        }
    }
    void tick(float dt,Input in){
        if(mode!=DRIVE)return;
        toastLife-=dt;
        if(countdown>0){
            countdown-=dt;if(countdown<=0)message("GO!",.9f);return;
        }
        focus=in.focus&&charge>0&&!locked;
        if(focus){charge=std::max(0.f,charge-dt*.24f);used=1.3f;if(!charge)locked=true;}
        else{
            if(!in.focus)locked=false;
            used-=dt;
            if(used<0)charge=clamp(charge+dt*(.061f+std::min(10.f,car.slip)*.008f));
        }
        float step=dt*(focus?.34f:1.f);
        worldTime+=step;timer+=step;
        timeOfDay=modulo(timeOfDay+step*.041f,24);
        weather=modulo(weather+step,240);
        rain=smooth(88,116,weather)*smooth(174,151,weather);
        mist=smooth(48,85,weather)*smooth(222,181,weather);
        car.drive(map,in,step,dt,rain,focus);
        if(activity==RACING)updateRace(step);
        else{
            for(auto& b:traffic){
                V off=car.p-b.car.p;
                float ahead=dot(off,fwd(b.car.h));
                if(ahead>0&&ahead<29&&fabsf(dot(off,right(b.car.h)))<2.8f&&car.speed()<15){
                    // Slow down behind a stopped bus instead of pushing it out of the pickup zone.
                    float gap=(car.model().length+b.car.model().length)*.5f+2;
                    b.vel=std::min(b.vel,std::max(0.f,(ahead-gap)*1.6f));
                    b.slow=1;
                }
                b.follow(map.loops[b.road],step,17,4,true);contact(b);
            }
            if(activity==WORKING)updateJob(step);
            else followDirections(step);
        }
        lookH=wrap(lookH+wrap(car.h-lookH)*(1-expf(-step*8)));
        for(auto& t:streaks)if(t.age>0)t.age-=step;
        driftLife-=step;
        if(car.slip>4&&car.speed()>9){
            if(driftLife<=0)drift=0;
            driftLife=1.35f;drift+=car.slip*step*8;
            for(float s:{-1.f,1.f}){
                V p=car.p-fwd(car.h)*(car.model().length*.3f)+right(car.h)*(car.model().width*.42f*s);
                streaks[nextTrail]={p-car.v*step,p,2.6f};nextTrail=(nextTrail+1)%480;
            }
        }
    }
};
