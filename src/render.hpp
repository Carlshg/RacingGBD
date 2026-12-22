#pragma once
#include "world.hpp"
#include "vehicles.hpp"
#include "shaders.hpp"

struct Renderer {
    World world;
    u32 stage,sky,shadow,depths,framebuffer,empty;
    Mat vp;
    V eye,dir;
    Buffer actors,overlay;
    Mesh moving,effects;
    int width=1280,heightPx=800;
    float night=0;
    int reduction=0,slowWindows=0,fastWindows=0;
    // Deck preset adjusts sector count first. Only drop the shadow pass
    // under sustained load. Hysteresis prevents toggling near 60 Hz.
    void adapt(float fps,int preset){
        if(preset!=1){reduction=slowWindows=fastWindows=0;return;}
        slowWindows=fps<57?slowWindows+1:0;
        fastWindows=fps>59?fastWindows+1:0;
        if(slowWindows>=2){reduction=std::min(2,reduction+1);slowWindows=0;}
        if(fastWindows>=20){reduction=std::max(0,reduction-1);fastWindows=0;}
    }
    explicit Renderer(Map& map):world(map){
        glGenVertexArrays(1,&empty);
        loadType();
        stage=shaderProgram(sceneVS,sceneFS);
        sky=shaderProgram(skyVS,skyFS);
        shadow=shaderProgram(shadowVS,shadowFS);
        glGenTextures(1,&depths);glActiveTexture(0x84c1);glBindTexture(GL_TEXTURE_2D,depths);
        glTexImage2D(GL_TEXTURE_2D,0,0x81a6,2048,2048,0,0x1902,GL_FLOAT,nullptr);
        for(u32 key:{0x2800,0x2801})glTexParameteri(GL_TEXTURE_2D,key,0x2601);
        glTexParameteri(GL_TEXTURE_2D,0x884c,0x884e);
        glGenFramebuffers(1,&framebuffer);glBindFramebuffer(GL_FRAMEBUFFER,framebuffer);
        glFramebufferTexture2D(GL_FRAMEBUFFER,0x8d00,GL_TEXTURE_2D,depths,0);
        glDrawBuffer(0);glReadBuffer(0);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=0x8cd5){fprintf(stderr,"Shadow framebuffer failed\n");exit(1);}
        glBindFramebuffer(GL_FRAMEBUFFER,0);glActiveTexture(0x84c0);
        world.build();
    }
    void view(const Game& g,const Car& car,bool garage){
        float dist=car.model().length*.5f;
        float tall=car.model().roof;
        float aspect=float(width)/heightPx;
        float angle=g.lookH+g.orbit;
        float fov=.945f+smooth(6,76,car.speed())*.184f-(g.focus?.079f:0);
        if(garage){
            V center=ground(car.p,tall*.52f);
            float a=car.h+g.showroom;
            eye=center-fwd(a)*(dist*2.99f+1.29f)+up*(1.23f+.31f*tall);
            dir=norm(center-eye-right(a)*(dist*.67f));fov=.774f;
        }else if(g.cam==2){
            eye=ground(car.p+fwd(car.h)*dist*.47f,tall+.18f);
            dir=norm(fwd(angle)+up*(-.081f+car.pitch));
        }else{
            float gap=dist+(g.cam?7.4f:4.47f)+std::max(0.f,tall-1.36f)*1.61f+smooth(4,70,car.speed())*.86f;
            V p=car.p-fwd(angle)*gap;
            float y=std::max(height(p)+1.f,height(car.p)+tall+(g.cam?3.14f:1.55f));
            eye={p.x,y,p.z};
            // Move in if the chase camera intersects a facade.
            for(int j=1;j<=9;j++){
                float t=j/9.f;
                V q=mix(car.p,p,t);
                bool hit=false;
                for(auto& obj:g.map.solid[key(q)])if(obj.w>1&&fabsf(q.x-obj.center.x)<obj.w+.15f&&fabsf(q.z-obj.center.z)<obj.d+.15f)hit=true;
                if(hit){
                    eye=mix(ground(car.p),eye,std::max(.23f,t-.14f));
                    eye.y=y+1.6f;break;
                }
            }
            V aim=ground(car.p+fwd(angle)*(g.cam?5.3f:4.1f),.86f+.52f*(tall-1.3f));
            // Keep the rear axle on screen uphill and behind long or tall vehicles.
            float nearEdge=std::max(1.f,len(flat(car.p.x-eye.x,car.p.z-eye.z))-dist);
            float rearY=height(car.p-fwd(angle)*dist)+.1f;
            float pitch=std::max(atan2f(eye.y-aim.y,len(flat(aim.x-eye.x,aim.z-eye.z))),
                                 atan2f(eye.y-rearY,nearEdge)-fov*.388f);
            dir=norm(fwd(angle)-up*tanf(pitch));
            eye.x+=sinf(g.worldTime*93)*car.impact*.07f;
        }
        vp=perspective(fov,aspect)*look(eye,dir);
        glUseProgram(sky);
        V r=norm(cross(dir,up));
        uniform(sky,"forward",dir);uniform(sky,"side",r*(tanf(fov*.5f)*aspect));
        uniform(sky,"top",cross(r,dir)*tanf(fov*.5f));
    }
    void marker(Game& g){
        if(g.mode==RESULT)return;
        if(g.activity==ROAM){
            if(g.tracked>=0){
                const auto& road=g.guidance;
                for(float d=ceilf((g.routeProgress+5)/13)*13;d<std::min(road.total,g.routeProgress+120);d+=13){
                    V p=road.atDistance(d),f=road.dir(d,3),r=cross(f,up);
                    for(float side:{-1.f,1.f}){
                        V a=ground(p-r*3+f*.79f,.16f),b=ground(p-r*(3+1.1f*side),.16f);
                        moving.beam(a,b,.12f,rgb(0x2defc8),NEON);
                    }
                }
            }
            // Roadside start flags match the pink race markers on the minimap.
            for(auto& race:g.map.races){
                V p=race.path.points.front();
                if(len2(p-g.car.p)>sq(210))continue;
                moving.m=at(ground(p),yaw(race.path.dir(0)));
                for(float s:{-1.f,1.f}){
                    V red=rgb(0xff255d);
                    moving.box({s*7.8f,2.38f,0},{.083f,5.25f,.083f},rgb(0x13182c));
                    moving.box({s*7.2f,3.39f,0},{1.17f,3.19f,.048f},red,LAMP);
                    for(int i=0;i<4;i++)for(int j=0;j<4;j++)if((i+j)%2==0)
                        moving.box({s*7.2f+(i-1.5f)*.284f,4.76f-j*.28f,0},{.287f,.28f,.063f},white,LAMP);
                }
                moving.m={};
            }
            return;
        }
        V p=g.destination();if(len(p-g.car.p)>450)return;
        bool race=g.activity==RACING;
        V mint=rgb(0x29fcd7),hot=rgb(0xff3463);
        if(race){
            float d=g.race().gates[g.checkpoint];
            V f=g.race().path.dir(d,12);
            bool finish=g.checkpoint+1==int(g.race().gates.size());
            V col=finish?hot:mint;
            moving.m=at(ground(p),yaw(f));
            for(float s:{-1.f,1.f}){
                moving.box({s*7,3.8f,0},{.22f,7.6f,.22f},col,BEACON);
                moving.box({s*6.7f,6.6f,0},{.8f,2,.15f},col,BEACON);
                if(finish)moving.box({0,7.5f,0},{14,.25f,.19f},col,BEACON);
                effects.m=moving.m;effects.alpha=.22f;
                effects.box({s*7,3.2f,0},{.7f,6.4f,.42f},col,BEACON);
            }
            moving.m=effects.m={};effects.alpha=1;
        }else{
            V col=g.job.hold>0?mint:rgb(0xffcb29);
            for(int i=0;i<32;i++){
                V a=ground(p+fwd(i*tau/32)*8,.23f),b=ground(p+fwd((i+1)*tau/32)*8,.23f);
                moving.beam(a,b,.075f,col,NEON);
                effects.alpha=.18f;effects.quad(a,b,b+up*2,a+up*2,col,BEACON);
            }
            effects.alpha=1;
            if(g.job.kind==TRUCK){
                if(g.job.last()){
                    moving.box(ground(p+flat(7,0),1),{3,2,6},rgb(0x207058));
                    moving.word(ground(p+flat(7,-3.04f),1),{-1,0,0},"DUMP",.57f,white);
                }else for(float k:{-1.f,1.f}){
                    V origin=ground(p+flat(k,-5));
                    moving.box(origin+up*.6f,{.88f,1.2f,.81f},rgb(0x226353));
                    moving.box(origin+up*1.25f,{.96f,.15f,.88f},rgb(0x59dd69));
                }
            }else if(!g.job.last())for(int i=0;i<std::min(g.job.stops[g.job.index].board,5);i++){
                V a=ground(p+flat(-6,1.1f*i-1.7f));
                moving.box(a+up*.42f,{.36f,.81f,.31f},rgb(0x263459));
                moving.box(a+up*1.11f,{.48f,.65f,.34f},rgb(paints[(i+3)%12]));
                moving.rock(a+up*1.62f,{.21f,.27f,.21f},rgb(0xffbc8a));
                moving.box(a+up*1.81f,{.39f,.17f,.37f},rgb(0x322236));
            }
        }
    }
    void render(Game& g){
        auto& user=g.user;
        bool garage=g.mode==GARAGE;
        Car car=g.car;
        if(garage){
            car.build=g.preview;car.place(flat(245,960),0);
            // The showroom has clear sight lines even for the full-length city bus.
            Basis base=suspension(car);base.o.y-=.07f;moving.m=base;
            moving.tube({0,-14,0},{0,-.055f,0},11,11,rgb(0x293045),48);
            moving.tube({0,-.07f,0},{0,0,0},9.9f,9.9f,rgb(0x34394b),48,ROAD);
            float radius=car.model().length*.59f+.24f;
            for(int i=0;i<80;i++){
                V a=fwd(tau*i/80),b=fwd(tau*(i+1)/80);
                for(float r:{radius,radius+.16f,10.3f}){
                    float w=r==radius?.085f:.04f;
                    moving.quad(a*r+up*.012f,b*r+up*.012f,b*(r+w)+up*.012f,a*(r+w)+up*.012f,
                                rgb(r==radius?(i<40?0x43fadc:0xff315f):0xbcc4da),LAMP,up);
                }
            }
            moving.m={};
        }
        view(g,car,garage);
        float hour=garage?15.f:g.timeOfDay;
        float phase=(hour-6)*pi/12;
        float altitude=sinf(phase),haze=garage?0:g.mist*.85f;
        night=1-smooth(-.21f,.22f,altitude);
        float dusk=1-smooth(0,.52f,fabsf(altitude));
        V lightDir=norm({-cosf(phase),std::max(.23f,fabsf(altitude)),.56f});
        V horizon=mix(mix(rgb(0xaceaff),rgb(0xff9571),dusk),rgb(0x383261),night);
        V zenith=mix(mix(rgb(0x117eed),rgb(0x9752ba),dusk),rgb(0x080c28),night);
        horizon=mix(horizon,mix(rgb(0xabbccc),rgb(0x282b48),night),haze);
        zenith=mix(zenith,mix(rgb(0x5c6783),rgb(0x0d152d),night),haze);
        bool fast=user.quality==0||(user.quality==1&&reduction==2);
        float viewRange=(fast?630:user.quality==2?1510:reduction?815:1120)*(1-haze*.54f);
        if(garage||g.cam!=2)vehicle(moving,car);
        auto drawBot=[&](Bot& b){
            float dist=len(b.car.p-eye);
            if(dist>285||dot(b.car.p-eye,dir)<-7)return;
            vehicle(moving,b.car,dist<43);
        };
        if(!garage){
            if(g.activity==RACING){for(auto& b:g.bots)if(b.along<g.race().path.total)drawBot(b);}
            else for(auto& b:g.traffic)drawBot(b);
            marker(g);
            for(auto& skid:g.streaks)if(skid.age>0){
                V off=norm(cross(skid.b-skid.a,up))*.124f;
                V a=ground(skid.a,.078f),b=ground(skid.b,.078f);
                effects.alpha=clamp(skid.age*.48f,0,.62f);
                effects.quad(a-off,a+off,b+off,b-off,rgb(0x141224),SHADE,up);
            }
            effects.alpha=1;
            if(car.slip>4&&car.speed()>9&&!fast){
                for(int i=0;i<12;i++){
                    float a=modulo(g.worldTime*1.7f+i/12.f,1);
                    V p=car.p-fwd(car.h)*car.model().length*.31f+right(car.h)*((i%2?1.f:-1.f)*(.83f+a*.9f))-car.v*(a*.31f);
                    float radius=.14f+a*.47f;
                    effects.alpha=.18f*(1-a);
                    effects.rock(ground(p,.21f+a*.8f),{radius,radius,radius},rgb(0xd7d8ec),SHADE,5);
                }
                effects.alpha=1;
            }
            // Wind-blown cherry blossom petals near the trees.
            if(!fast)for(auto p:world.blossoms)if(len2(p-eye)<sq(50))for(int i=0;i<11;i++){
                float a=i*11.7f+p.z,t=g.worldTime;
                V v=p+V{4*cosf(a)+sinf(t+a),3-8*fabsf(modulo(a*5+t*.14f,1)),4*sinf(a)+cosf(a+t)};
                moving.tri(v,v+V{.11f,.066f,0},v+V{-.042f,.063f,.09f},rgb(0xffbad7),LAMP);
            }
        }
        actors.upload(moving,true);overlay.upload(effects,true);
        glEnable(GL_DEPTH_TEST);glDepthMask(1);glDisable(GL_BLEND);
        float span=garage?16:65;
        Mat ortho={{1/span,0,0,0,0,1/span,0,0,0,0,-1.f/200,0,0,0,0,1}};
        V center=ground(car.p)+(garage?V{}:dir*26);
        Mat light=ortho*look(center,-lightDir);
        if(!fast){
            glBindFramebuffer(GL_FRAMEBUFFER,framebuffer);glViewport(0,0,2048,2048);
            glClear(GL_DEPTH_BUFFER_BIT);
            glUseProgram(shadow);uniform(shadow,"light",light);
            for(auto& c:world.chunks)if(len2(c.pos-center)<sq(202)){
                c.distant.draw();c.local.draw();
            }
            actors.draw();
        }
        glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,width,heightPx);
        glClear(GL_DEPTH_BUFFER_BIT);glDisable(GL_DEPTH_TEST);
        for(u32 prog:{stage,sky}){
            glUseProgram(prog);
            uniform(prog,"lightDir",lightDir);uniform(prog,"night",night);
            uniform(prog,"horizon",horizon);uniform(prog,"zenith",zenith);
            uniform(prog,"time",g.worldTime);uniform(prog,"haze",haze);
        }
        glBindVertexArray(empty);glDrawArrays(4,0,3);
        glEnable(GL_DEPTH_TEST);glUseProgram(stage);
        uniform(stage,"camera",vp);uniform(stage,"light",light);uniform(stage,"eye",eye);
        uniform(stage,"depths",1);uniform(stage,"shadows",fast?0.f:1.f);
        uniform(stage,"dusk",dusk);uniform(stage,"rain",garage?0:g.rain);
        uniform(stage,"focus",g.focus&&!garage?1.f:0.f);
        uniform(stage,"viewRange",viewRange);uniform(stage,"car",ground(car.p));
        uniform(stage,"dir",fwd(car.h));uniform(stage,"under",car.build.light());
        uniform(stage,"dimensions",V{car.model().width*.53f,car.model().length*.49f,0});
        world.back.draw();actors.draw();
        V forward=norm(flat(dir.x,dir.z));
        float halfFrustum=atanf(float(width)/heightPx*.68f);
        for(auto& c:world.chunks){
            V delta=c.pos-eye;
            float dist=len(delta);
            if(dist>viewRange+98)continue;
            if(dot(delta,forward)<dist*cosf(halfFrustum)-176)continue;
            c.distant.draw();
            if(dist<(fast?167:reduction==1?203:272))c.local.draw();
        }
        world.terrain.draw();
        glEnable(GL_BLEND);glBlendFunc(0x0302,0x0303);glDepthMask(0);overlay.draw();
        glDepthMask(1);glDisable(GL_DEPTH_TEST);
    }
};
