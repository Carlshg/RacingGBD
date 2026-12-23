#pragma once
#include "world.hpp"
#include "vehicles.hpp"
#include "shaders.hpp"
#include "rain.hpp"
#include "marine.hpp"

struct Renderer {
    World world;
    RainField drops;
    u32 stage,sky,shadow,depths,framebuffer,empty;
    Mat vp;
    V eye,dir;
    Buffer actors,overlay,glowBuffer;
    Mesh moving,effects,glows;
    int mirroredStart=0,mirroredCount=0;
    int width=1280,heightPx=800;
    float night=0,glowGain=1;
    int shadowPixels=2048;
    u32 lampDepth=0;
    bool lampShadows=false;
    int reduction=0,slowWindows=0,fastWindows=0;
    // The HUD always runs at native resolution. Allocate a smaller 3D
    // surface only after distance and shadow reductions prove insufficient.
    u32 scaled=0,colorSurface=0,depthSurface=0;
    int sceneWidth=0,sceneHeight=0;
    bool surfaceReady=false;
    u32 puddleTarget=0,puddleColor=0,puddleDepth=0;
    int wetWidth=0,wetHeight=0;
    bool liveReflections=false;
    // Render a local, mirrored view into a separate half-resolution surface.
    // Uncovered pixels are transparent, leaving the sky/roughness term intact.
    static Mat mirrorPlane(V p,V n){
        // Householder reflection about the tangent plane of the pavement.
        V x=flat(1,0)-n*(2*n.x),y=up-n*(2*n.y),z=flat(0,1)-n*(2*n.z);
        V t=n*(2*dot(p,n));
        return {{x.x,x.y,x.z,0, y.x,y.y,y.z,0, z.x,z.y,z.z,0, t.x,t.y,t.z,1}};
    }
    bool wetRoad(V p,V normal){
        if(!puddleTarget){
            glGenFramebuffers(1,&puddleTarget);
            glGenTextures(1,&puddleColor);glGenRenderbuffers(1,&puddleDepth);
        }
        glBindFramebuffer(GL_FRAMEBUFFER,puddleTarget);
        glActiveTexture(0x84c3);
        int w=std::max(1,width/2),h=std::max(1,heightPx/2);
        if(w!=wetWidth||h!=wetHeight){
            glBindTexture(GL_TEXTURE_2D,puddleColor);
            glTexImage2D(GL_TEXTURE_2D,0,0x8058,w,h,0,0x1908,0x1401,nullptr);
            for(u32 key:{0x2800,0x2801})glTexParameteri(GL_TEXTURE_2D,key,0x2601);
            for(u32 key:{0x2802,0x2803})glTexParameteri(GL_TEXTURE_2D,key,0x812f);
            glFramebufferTexture2D(GL_FRAMEBUFFER,0x8ce0,GL_TEXTURE_2D,puddleColor,0);
            glBindRenderbuffer(0x8d41,puddleDepth);
            glRenderbufferStorage(0x8d41,0x81a6,w,h);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER,0x8d00,0x8d41,puddleDepth);
            glBindRenderbuffer(0x8d41,0);
            if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=0x8cd5){
                wetWidth=wetHeight=0;
                glActiveTexture(0x84c0);glBindFramebuffer(GL_FRAMEBUFFER,0);return false;
            }
            wetWidth=w;wetHeight=h;
        }
        glBindTexture(GL_TEXTURE_2D,0); // never sample the active draw target
        glViewport(0,0,w,h);glClearColor(0,0,0,0);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        Mat reflection=vp*mirrorPlane(p,normal);
        V mirrored=eye-normal*(2*dot(eye-p,normal));
        uniform(stage,"camera",reflection);uniform(stage,"eye",mirrored);
        uniform(stage,"wetSurface",V{-1,0,0});
        actors.draw();
        for(auto& c:world.chunks)if(c.distance2(eye)<sq(166)&&c.visible(reflection)){
            c.distant.draw();if(c.distance2(eye)<sq(85))c.local.draw();
        }
        // Replay only the player's jets, drift ink and sparks, after the
        // opaque reflection. Do not duplicate rain, spray or roadside HUD.
        if(mirroredCount){
            glDepthMask(0);glEnable(GL_BLEND);glBlendFunc(0x0302,0x0303);
            glBindVertexArray(overlay.vao);glDrawArrays(4,mirroredStart,mirroredCount);
            glDisable(GL_BLEND);glDepthMask(1);
        }
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        glBindTexture(GL_TEXTURE_2D,puddleColor);glActiveTexture(0x84c0);
        uniform(stage,"camera",vp);uniform(stage,"eye",eye);
        return true;
    }
    void beginScene(float scale){
        glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,width,heightPx);
        if(scale==1)return;
        constexpr u32 renderbuffer=0x8d41;
        if(!scaled){
            glGenFramebuffers(1,&scaled);
            glGenRenderbuffers(1,&colorSurface);glGenRenderbuffers(1,&depthSurface);
        }
        int w=std::max(1,int(width*scale+.5f)),h=std::max(1,int(heightPx*scale+.5f));
        glBindFramebuffer(GL_FRAMEBUFFER,scaled);
        if(w!=sceneWidth||h!=sceneHeight){
            sceneWidth=w;sceneHeight=h;
            auto attach=[&](u32 surface,u32 format,u32 point){
                glBindRenderbuffer(renderbuffer,surface);
                glRenderbufferStorage(renderbuffer,format,w,h);
                glFramebufferRenderbuffer(GL_FRAMEBUFFER,point,renderbuffer,surface);
            };
            attach(colorSurface,0x8058,0x8ce0); // RGBA8
            attach(depthSurface,0x81a6,0x8d00); // Depth 24
            glBindRenderbuffer(renderbuffer,0);
            surfaceReady=glCheckFramebufferStatus(GL_FRAMEBUFFER)==0x8cd5;
        }
        if(surfaceReady)glViewport(0,0,w,h);
        else glBindFramebuffer(GL_FRAMEBUFFER,0);
    }
    void presentScene(float scale){
        if(scale==1||!surfaceReady)return;
        glBindFramebuffer(0x8ca9,0); // draw to the window, read from scaled
        glBlitFramebuffer(0,0,sceneWidth,sceneHeight,0,0,width,heightPx,GL_COLOR_BUFFER_BIT,0x2601);
        glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,width,heightPx);
    }
    // Require a sustained slowdown and allow time for recovery between steps.
    void adapt(float fps,bool enabled){
        if(!enabled){reduction=slowWindows=fastWindows=0;return;}
        slowWindows=fps<57?slowWindows+1:0;
        fastWindows=fps>59?fastWindows+1:0;
        if(slowWindows>=2){reduction=std::min(4,reduction+1);slowWindows=0;}
        if(fastWindows>=20){reduction=std::max(0,reduction-1);fastWindows=0;}
    }
    void depthMap(u32& texture,int unit,int w,int h){
        glGenTextures(1,&texture);glActiveTexture(0x84c0+unit);glBindTexture(GL_TEXTURE_2D,texture);
        glTexImage2D(GL_TEXTURE_2D,0,0x81a6,w,h,0,0x1902,GL_FLOAT,nullptr);
        for(u32 key:{0x2800,0x2801})glTexParameteri(GL_TEXTURE_2D,key,0x2601);
        for(u32 key:{0x2802,0x2803})glTexParameteri(GL_TEXTURE_2D,key,0x812f);
        glTexParameteri(GL_TEXTURE_2D,0x884c,0x884e);
    }
    explicit Renderer(Map& map):world(map){
        glGenVertexArrays(1,&empty);
        loadType();
        stage=shaderProgram(sceneVS.c_str(),sceneFS);
        sky=shaderProgram(skyVS,skyFS);
        shadow=shaderProgram(shadowVS.c_str(),shadowFS);
        depthMap(depths,1,2048,2048);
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
        float fov=.945f+(g.user.fov-2)*(pi/36)+smooth(6,76,car.speed())*.184f-(g.focus?.079f:0)+car.jet*.067f;
        if(g.mode==TITLE){
            float a=.13f+.05f*sinf(g.titleTime*.21f);
            V center=ground(car.p,.52f*tall);
            eye=center-fwd(a)*(dist*2.44f+2.06f)+up*(1.44f+.32f*tall);
            dir=norm(fwd(a)-right(a)*.215f-up*.111f);
            fov=.864f;
        }else if(garage){
            V center=ground(car.p,tall*.52f);
            float a=car.h+g.showroom;
            eye=center-fwd(a)*(dist*2.99f+1.29f)+up*(1.23f+.31f*tall);
            dir=norm(center-eye-right(a)*(dist*.67f));fov=.774f;
        }else if(car.overWater){
            V across=cross(g.dip.out,up);
            V q=car.p+g.dip.out*(5.2f+dist)+across*(6.1f+dist);
            if(!openWater(g.map,q))q=car.p+g.dip.out*(6.1f+dist)-across*(5.2f+dist);
            if(!openWater(g.map,q))q=car.p+g.dip.out*(7+dist);
            eye=q+up*(std::max(seaLevel,car.base().y)+3.36f+dist*.45f);
            dir=norm(car.base(tall*.31f)-eye);
        }else if(g.cam==2){
            Basis body=suspension(car);
            eye=body({0,tall+.11f,-dist*.47f});
            float a=angle-car.h;
            dir=norm(body.dir(fwd(a)+up*tanf(-.081f+g.lookUp)));
        }else{
            float gap=dist+(g.cam?7.4f:4.47f)+std::max(0.f,tall-1.36f)*1.61f+smooth(4,70,car.speed())*.86f;
            V p=car.p-fwd(angle)*gap;
            // Keep the eye above the actual road behind us on descents.
            float y=height(p)+tall+(g.cam?3.14f:1.55f);
            if(garageFloor(car.p)){
                y=height(p)+car.floorHeight(p)+tall+(g.cam?3.14f:1.55f);
                if(car.covered())y=std::min(y,height(p)+car.floorHeight(p)+5.1f);
            }else if(car.lift>0)y+=car.lift;
            y=std::max(y,car.base().y+tall+.39f);
            eye={p.x,y,p.z};
            // Move in if the chase camera intersects a facade.
            for(int j=1;j<=9;j++){
                float t=j/9.f;
                V q=mix(car.p,p,t);
                bool hit=false;
                for(auto& obj:g.map.solid[key(q)])if(obj.kind==STRUCTURE&&car.solidHere(obj)&&(obj.w>1||obj.d>3)&&fabsf(q.x-obj.center.x)<obj.w+.15f&&fabsf(q.z-obj.center.z)<obj.d+.15f)hit=true;
                if(hit){
                    eye=mix(car.base(),eye,std::max(.23f,t-.14f));
                    eye.y=y+(car.covered()?.27f:1.6f);break;
                }
            }
            V aim=ground(car.p+fwd(angle)*(g.cam?5.3f:4.1f),.86f+.52f*(tall-1.3f)+car.lift+car.grade*2.7f);
            // Keep the rear axle on screen uphill and behind long or tall vehicles.
            float nearEdge=std::max(1.f,len(flat(car.p.x-eye.x,car.p.z-eye.z))-dist);
            float rearY=height(car.p-fwd(angle)*dist)+.1f+car.lift;
            float pitch=std::max(atan2f(eye.y-aim.y,len(flat(aim.x-eye.x,aim.z-eye.z))),
                                 atan2f(eye.y-rearY,nearEdge)-fov*.388f);
            dir=norm(fwd(angle)-up*tanf(pitch-g.lookUp));
            if(g.user.shake)eye.x+=sinf(g.worldTime*93)*car.impact*.07f;
        }
        vp=perspective(fov,aspect)*look(eye,dir);
        glUseProgram(sky);
        V r=norm(cross(dir,up));
        uniform(sky,"forward",dir);uniform(sky,"side",r*(tanf(fov*.5f)*aspect));
        uniform(sky,"top",cross(r,dir)*tanf(fov*.5f));
    }
    void marker(Game& g){
        if(g.mode!=DRIVE)return;
        if(g.activity==RACING&&!g.liveGate())return;
        if(g.activity!=RACING){
            if(g.tracked>=0||g.activity==WORKING){
                const auto& road=g.guidance;
                for(float d=ceilf((g.routeProgress+5)/13)*13;d<std::min(road.total,g.routeProgress+120);d+=13){
                    V p=road.atDistance(d),f=road.dir(d,3),r=cross(f,up);
                    for(float side:{-1.f,1.f}){
                        V a=ground(p-r*3+f*.79f,.16f),b=ground(p-r*(3+1.1f*side),.16f);
                        moving.beam(a,b,.12f,rgb(g.activity==WORKING?0xffbe24:0x2defc8),NEON);
                    }
                }
            }
            if(g.activity==ROAM)return;
        }
        V p=g.destination();if(len(p-g.car.p)>450)return;
        bool race=g.activity==RACING;
        V mint=rgb(0x29fcd7),hot=rgb(0xff3463);
        if(race){
            float d=g.race().gates[g.checkpoint];
            V f=g.race().path.dir(d,12);
            bool finish=g.finishGate();
            V col=finish?hot:mint;
            moving.m=at(ground(p),yaw(f));
            // All finish geometry belongs exclusively to this live last gate.
            if(finish){
                moving.box({0,7.36f,0},{14.1f,1.98f,.3f},rgb(0x12162d));
                moving.box({0,8.41f,0},{14.4f,.19f,.43f},col,BEACON);
                moving.word({0,7.38f,.17f},{1,0,0},"FINISH",1.3f,white);
                for(float s:{-1.f,1.f})for(int i=0;i<6;i++)for(int j=0;j<3;j++)
                    moving.box({s*(3.46f+.58f*i),6.79f+j*.58f,.18f},{.58f,.58f,.04f},(i+j)%2?col:white,LAMP);
            }
            for(float s:{-1.f,1.f}){
                moving.box({s*7,3.8f,0},{.22f,7.6f,.22f},col,BEACON);
                moving.box({s*6.7f,6.6f,0},{.8f,2,.15f},col,BEACON);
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
    // Depth-tested radial halos are drawn additively after transparent
    // geometry. A wall, vehicle or tree can cover the light source.
    void glow(V p,V color,float size,float intensity){
        V to=p-eye;
        intensity*=glowGain;
        if(intensity<=.01f||dot(to,dir)<.7f||len2(to)>sq(193))return;
        V r=norm(cross(dir,up))*size,u=cross(r,dir);
        auto vert=[&](float x,float y){glows.put(p+r*x+u*y,up,color,HALO,x,y);};
        glows.alpha=clamp(intensity)*(1-smooth(112,193,len(to)));
        vert(-1,-1);vert(1,-1);vert(1,1);vert(-1,-1);vert(1,1);vert(-1,1);
    }
    void vehicleLights(const Car& c,float strength){
        if(len2(c.p-eye)>sq(95))return;
        LampRig rig(c);V f=-rig.body.z;
        float facing=dot(norm(eye-rig.body.o),f);
        for(float side:{-1.f,1.f}){
            if(facing>.1f)glow(rig.body(rig.layout.headlamp(side))+f*.09f,rgb(0xffe6aa),1.83f,facing*strength*.92f);
            if(facing<-.1f)glow(rig.body(rig.layout.tailLamp(side))-f*.12f,rgb(0xff1235),c.brakingNow?1.f:.74f,
                                   -facing*(strength*.43f+(c.brakingNow?.53f:0)));
        }
    }
    void signalHeads(Game& g,bool fast){
        for(auto [p,i]:g.map.signals){
            if(len2(eye-p)>sq(fast?148:239))continue;
            int active=signal(p,i%2==0,g.worldTime);
            moving.m=at(ground(p),i*pi/2);
            static const u32 glass[]={0x00ee9a,0xffac0b,0xff1236};
            for(int k=0;k<3;k++){
                V center={1.73f+.77f*k,6.85f,-12.17f};
                V col=rgb(glass[k]);
                moving.tube(center,center-flat(0,.15f),.285f,.277f,k==active?col:col*.14f,8,k==active?NEON:MATTE);
                if(k==active){
                    glow(moving.m(center-flat(0,.22f)),col,1.3f,.37f+.5f*night);
                }
            }
            moving.m={};
        }
    }
    void posters(Game& g){
        V hot=rgb(0xff1a52),yellow=rgb(0xffcd28),ink=rgb(0x151632);
        for(int i=0;i<stuntCount;i++){
            const auto& s=stunts[i];
            V p=ground(s.at(s.poster),s.jump?7.1f:3.3f);
            if(len2(eye-p)>sq(400)||(g.user.posters&(1u<<i)))continue;
            moving.m=at(p,s.heading);
            moving.box({0,0,0},{15.25f,6,.23f},ink);
            for(float q:{-1.f,1.f}){
                V x={q,0,0};
                moving.box({0,2.77f*q,0},{15.42f,.34f,.3f},hot,LAMP);
                for(int k=0;k<4;k++){
                    float a=4.07f+k*.68f;
                    V u={q*a,-2.53f,q*.14f},v=u+V{q*1.1f,5.08f,0};
                    moving.quad(u,u+x*.43f,v+x*.43f,v,k%2?hot:yellow,LAMP);
                    u.x=-u.x;v.x=-v.x;
                    moving.quad(u,u-x*.43f,v-x*.43f,v,k%2?hot:yellow,LAMP);
                }
                moving.word({0,.42f,q*.15f},x,"SMASH",1.82f,white);
                moving.word({0,-1.62f,q*.15f},x,fmt("%02d   /   KAZE",i+1),.7f,yellow);
            }
            moving.m={};
        }
        for(const auto& shard:g.shards){
            float a=shard.life*shard.spin;
            V x=fwd(a),y=up*cosf(a)+right(a)*sinf(a);
            if(shard.type==SPARK){
                V tip=shard.pos+shard.vel*.067f;
                moving.tri(shard.pos-up*.022f,tip,shard.pos+up*.022f,shard.tint,NEON);
                continue;
            }
            if(shard.type==LEAF){
                V u=x*(.132f*clamp(shard.life*4)),v=y*.078f,p=shard.pos;
                moving.quad(p-u,p-v,p+u,p+v,shard.tint,BLOSSOM,up);
                continue;
            }
            moving.m={shard.pos,x,y,cross(x,y)};
            moving.box({},{.89f*clamp(shard.life*3),.87f*clamp(shard.life*3),.052f},shard.tint,LAMP);
            moving.m={};
        }
    }
    void roadside(Game& g){
        // A single roadside board marks a start. No gate spans the road
        // until the player accepts the race and reaches its final checkpoint.
        if(g.activity==ROAM)for(const auto& race:g.map.races){
            const auto& path=race.path;
            V start=path.points.front();
            if(len2(eye-start)>sq(132))continue;
            V f=path.dir(0,6);
            float verge=g.map.surface(start).distance-g.map.surface(start).edge;
            moving.m=at(ground(start-cross(f,up)*(verge+.33f)+f*7.7f),yaw(f));
            moving.box({0,2.4f,0},{.22f,4.8f,.22f},rgb(0x161b30));
            moving.box({0,3.32f,0},{2.35f,3.1f,.24f},rgb(0xf02655),LAMP);
            for(float q:{-1.f,1.f}){
                moving.word({0,3.97f,q*.14f},{q,0,0},">>",1.08f,white);
                moving.word({0,2.72f,q*.14f},{q,0,0},"START",.53f,white);
            }
            moving.m={};
        }
        for(const auto& crate:g.crates)if(!crate.age&&len2(crate.center-eye)<sq(170)){
            V wood=rgb(0xffc270);
            moving.m=at(crate.center);
            moving.box({},{1.4f,1.4f,1.4f},rgb(0xb3622c));
            for(float q:{-1.f,1.f}){
                moving.box({0,q*.61f,0},{1.48f,.16f,1.48f},wood);
                for(float s:{-1.f,1.f}){
                    moving.box({q*.63f,0,s*.63f},{.16f,1.36f,.16f},wood);
                    moving.beam({-.55f,s*.55f,q*.71f},{.55f,-s*.55f,q*.71f},.093f,wood);
                    moving.beam({q*.71f,s*.55f,-.55f},{q*.71f,-s*.55f,.55f},.093f,wood);
                }
            }
            moving.m={};
        }
        for(auto& c:g.cones)if(len2(c.p-eye)<sq(110)){
            V lean=norm(c.v);
            if(len2(lean)<.5f)lean=flat(1,0);
            V y=up*cosf(c.angle)+lean*sinf(c.angle);
            V x=cross(y,lean);
            moving.m={ground(c.p,.13f+c.lift+.125f*sinf(c.angle)),x,y,cross(x,y)};
            moving.box({0,.035f,0},{.46f,.09f,.46f},rgb(0x261835));
            moving.tube({0,.07f,0},{0,.8f,0},.2f,.046f,rgb(0xff4a14),7,LAMP);
            moving.tube({0,.38f,0},{0,.54f,0},.146f,.11f,white,7,LAMP);
            moving.m={};
        }
        if(g.activity==ROAM)for(int i=0;i<stampCount;i++){
            V p=stamps[i].p;
            if((g.user.resume.stamps&(1<<i))||len2(p-eye)>sq(142))continue;
            float t=g.worldTime*2+i;
            V a=ground(p,1.58f+.16f*sinf(t));
            moving.m=at(a,t*.69f);
            V gold=rgb(0xffbe28);
            for(int j=0;j<20;j++){
                auto point=[](float s){return V{cosf(s),sinf(s),0}*.73f;};
                moving.beam(point(j*tau/20),point((j+1)*tau/20),.075f,gold,NEON);
            }
            for(float s:{-1.f,1.f})moving.kanji({0,0,s*.035f},{s,0,0},U"風",.91f,gold);
            moving.m={};
        }
    }
    // A soft patch of light follows the surface even on dry pavement
    // and at quality levels without a mirrored scene.
    void spill(const Car& car,V p,V axis,V color,float width,float length,float strength){
        if(car.flight||car.overWater||glowGain<=0)return;
        axis=norm(flat(axis.x,axis.z));
        V lateral=cross(axis,up);
        glows.alpha=clamp(strength*glowGain);
        auto vert=[&](float x,float z){
            V q=p+lateral*(width*x)+axis*(length*z);
            V pos=ground(q,car.floorHeight(q)+.085f);
            if(car.ramp>=0)pos.y=car.base().y+.085f+dot(q-car.p,fwd(car.h))*car.grade;
            glows.put(pos,up,color,HALO,x,z);
        };
        vert(-1,-1);vert(1,-1);vert(1,1);vert(-1,-1);vert(1,1);vert(-1,1);
    }
    void exhaustJets(const Car& car,float time){
        if(car.jet<.025f||car.overWater)return;
        VehicleLayout body(car);
        Basis frame=suspension(car);
        for(float side:{-1.f,1.f}){
            V p=frame(body.exhaust(side)+flat(0,.14f));
            float length=car.jet*(1.06f+car.build[NITRO]*.21f+.13f*sinf(time*61+side));
            V axis=frame.z+frame.y*.088f;
            V mid=p+axis*(length*.27f);
            V blue=rgb(0x1678ff),ice=rgb(0x5cfbff);
            effects.alpha=.73f*car.jet;
            effects.tube(p,mid,.074f,.136f,blue,7,NEON,false);
            effects.tube(mid,p+axis*length,.136f,.007f,blue,7,NEON,false);
            effects.alpha=.96f;
            effects.tube(p,p+axis*(length*.78f),.08f,.013f,ice,6,NEON,false);
            for(int i=0;i<4;i++){
                float t=modulo(time*4.4f+i*.23f,1);
                V a=mid+frame.x*(sinf(i*2.f)*(.09f+t*.18f))+frame.y*(t*.18f-.04f)+axis*(length*t);
                effects.alpha=1-t;
                effects.tri(a,a+axis*(.14f+length*.22f),a+frame.y*.036f,i%2?ice:white,NEON);
            }
            glow(mid,ice,.87f,.82f*car.jet);
            spill(car,mid+axis*(length*.24f),axis,blue,1.52f,1.12f+length,.98f*car.jet);
            spill(car,mid+axis*.19f,axis,ice,.58f,length,.84f*car.jet);
        }
        effects.alpha=1;
    }
    void driftArt(const Car& car,float time,bool fast){
        // Ink-like strips grow from the rear wheels, with smoke and angular
        // sparks in world space. Keep the strips in the Fast preset too.
        int style=car.build[ART];
        if(!car.drifting()||car.flight||style==4)return;
        V travel=norm(car.v),side=cross(travel,up);
        float strength=clamp(car.slip/15.f,.38f,1);
        for(float s:{-1.f,1.f}){
            const u32 colors[][2]={{0xff2856,0x25ffcf},{0xff338c,0xff85bf},{0x347cff,0x41ecff},{0xff4816,0xffac20}};
            V color=rgb(colors[style][s>0]);
            V start=car.p-fwd(car.h)*(car.model().length*.31f)+right(car.h)*(car.model().width*.48f*s);
            V tail=travel*-4.77f+side*(s*1.9f);
            spill(car,start+tail*.18f,tail,color,1.76f,2.95f,strength);
            spill(car,start+tail*.56f,tail,color,1.05f,2.78f,.66f*strength);
            auto ink=[&](float t,int layer){
                V p=start-travel*(t*4.77f)+side*(s*(1.9f*t+.095f*layer));
                float curl=.24f*sinf(9*t-14*time+layer*.8f);
                if(style==1)curl+=.45f*sinf(t*6+time*5);
                if(style==2)curl+=int(t*12+.5f)%2?.49f:-.39f;
                if(style==3)curl+=.89f*fabsf(sinf(15*t+layer+time*8));
                return ground(p,car.lift+.25f+t*(.68f+layer*.24f+curl));
            };
            for(int k=0;k<3;k++)for(int j=0;j<12;j++){
                float t=j/12.f;
                if(style==1&&k!=1)continue;
                V a=ink(t,k),b=ink((j+1)/12.f,k);
                effects.alpha=clamp((1-t)*strength*1.65f);
                V w=up*((k==1?.17f:.073f)*(1-t));
                effects.quad(a,b,b+w,a+w,k==1?color:white,SHADE);
            }
            for(int i=0;i<(fast?6:15);i++){
                float t=modulo(i*.377f+time*1.82f,1);
                V p=start-car.v*(t*.213f)+side*(s*(.14f+1.9f*t+.18f*sinf(i*7)));
                V b=ground(p,car.lift+.23f+1.2f*t);
                effects.alpha=(1-t)*.52f*strength;
                float r=.18f+t*.72f;
                effects.rock(b,{r,r*.83f,r},mix(color,white,.32f+t*.48f),SHADE,5);
                V spark=ground(p,car.lift+.33f+t*(1.5f+sinf(i*7)));
                V tip=spark+side*(s*.63f)-travel*.62f+up*(.11f+.26f*cosf(i*19));
                effects.alpha=1-t;
                if(style==1){
                    // Five floating petals around each lit centre.
                    V along=norm(side+travel*(.46f*s));
                    for(int petal=0;petal<5;petal++){
                        float a=time*2+i+tau*petal/5;
                        V u=along*cosf(a)+up*sinf(a),v=along*sinf(a)-up*cosf(a);
                        effects.quad(spark,spark+u*.14f-v*.095f,spark+u*.26f,spark+u*.14f+v*.095f,
                                     petal%2?color:rgb(0xffdaee),NEON);
                    }
                }else if(style==3){
                    V flame=up*(.52f+fabsf(sinf(time*9+i))*.83f);
                    effects.tri(spark-side*.16f,spark+side*.16f,spark+flame-travel*.37f,color,NEON);
                }else effects.tri(spark,tip,spark+up*(style==2?.155f:.083f),i%3?color:white,NEON);
            }
            // Segmented wheel halo, offset outside the tire with the same axle.
            Basis m=suspension(car);
            VehicleLayout fit(car);
            for(int k=0;k<14;k++){
                if((k+int(time*16))%5==0)continue;
                auto rim=[&](float a){return m({s*(fit.track+.224f),fit.r+(fit.r+.014f)*cosf(a),fit.rear+(fit.r+.014f)*sinf(a)});};
                moving.beam(rim(k*tau/14),rim((k+1)*tau/14),.036f,color,NEON);
            }
        }
        effects.alpha=1;
    }
    void shoreDetails(const Game& g,const Car& car,bool opening){
        for(auto& rail:world.shoreRails){
            V p=(rail.a+rail.b)*.5f;
            if(len2(eye-p)>sq(400))continue;
            V a=rail.a,b=rail.b,d=b-a;
            float age=g.worldTime-rail.broken;
            V q=car.base();
            V gap=a+d*clamp(dot(q-a,d)/len2(d))-q;
            if(!opening&&age>12&&fabsf(gap.y)<2&&
                fabsf(dot(gap,fwd(car.h)))<car.model().length*.51f&&
                fabsf(dot(gap,right(car.h)))<car.model().width*.52f){
                rail.broken=g.worldTime;age=0;
            }
            if(age<12){
                if(age>.63f)continue;
                V tip=up*(age*3-13*age*age);
                a+=tip+flat(age*2,0);b+=tip+up*(age*2)-flat(age*2,0);
            }
            if(rail.quay){
                for(float dy:{.44f,1.f})moving.beam(a+up*dy,b+up*dy,.081f,rgb(0xb72d2a));
                moving.box(a+up*.46f,{.24f,1.23f,.23f},rgb(0xfc4a2d));
            }else{
                moving.beam(a+up*.7f,b+up*.7f,.17f,rgb(0xf4eeeb));
                moving.beam(a,a+up*.85f,.14f,rgb(0x404566));
            }
        }
        if(!car.overWater||g.dip.age<0)return;
        float age=g.dip.age;
        RNG r{71891};
        V p=g.dip.splash;
        // An expanding foam ring, a displaced bow wave and ballistic droplets.
        for(int i=0;i<42;i++){
            V axis=fwd(tau*i/42),next=fwd(tau*(i+1)/42);
            float radius=1.3f+age*6;
            effects.alpha=.67f*smooth(1.09f,.1f,age);
            effects.quad(p+axis*radius+up*.07f,p+next*radius+up*.07f,
                p+next*(radius+.57f)+up*.07f,p+axis*(radius+.57f)+up*.07f,rgb(0xb8efff),SHADE,up);
            float height=age*(r.range(4.5f,11.4f)-age*13);
            V a=p+axis*(1+age*r.range(2,7));
            if(height>0){
                V tangent=cross(axis,up);
                float scale=r.range(.05f,.17f);
                V tip=a+up*height;
                effects.rock(tip,V{1,1.13f,1}*scale,white,SHADE,5);
                effects.rock(tip+axis*.31f+up*.25f,V{.052f,.076f,.052f},white,SHADE,4);
                effects.rock(a+up*.17f,V{.49f,.29f,.42f},rgb(0xd6f6ff),SHADE,5);
                effects.alpha*=.75f;
                V base=a-axis*.86f;
                effects.quad(base,base+tangent*.54f,tip+tangent*.12f,tip,rgb(0xa6eaff),SHADE);
                effects.tri(a-axis*.84f,a+tangent*.6f,tip-up*.14f,rgb(0xebffff),SHADE);
            }
        }
        effects.alpha=1;
    }
    void render(Game& g){
        auto& user=g.user;
        bool garage=g.mode==GARAGE,opening=g.mode==TITLE;
        mirroredCount=0;
        Car car=g.car;
        if(opening){car.build=user.builds[user.car];car.place(flat(-3,1048),-.57f);}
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
        float hour=opening?6.65f+.08f*sinf(g.titleTime*.15f):garage?15.f:g.timeOfDay;
        float phase=(hour-6)*pi/12;
        float altitude=sinf(phase),haze=garage||opening?0:g.mist*.85f;
        night=1-smooth(-.21f,.22f,altitude);
        float dusk=1-smooth(0,.52f,fabsf(altitude));
        V lightDir=norm({.135f*cosf(phase)+.53f*altitude,std::max(.064f,fabsf(altitude)),.99f*altitude-.95f*cosf(phase)});
        V horizon=mix(mix(rgb(0xaceaff),rgb(0xff9571),dusk),rgb(0x383261),night);
        V zenith=mix(mix(rgb(0x117eed),rgb(0x9752ba),dusk),rgb(0x080c28),night);
        horizon=mix(horizon,mix(rgb(0xabbccc),rgb(0x282b48),night),haze);
        zenith=mix(zenith,mix(rgb(0x5c6783),rgb(0x0d152d),night),haze);
        V climate=opening||garage?V{}:V{g.fog,g.storm,g.lightning};
        float waterFilm=opening?.24f:garage?0:g.wetness();
        horizon=mix(horizon,mix(rgb(0x68748a),rgb(0x151c35),night),climate.y);
        horizon+=rgb(0x9facdf)*(.28f*climate.z);
        zenith*=1-.37f*climate.y;
        Graphics options=user.graphics();
        int reduced=options[ADAPTIVE]?reduction:0;
        int shadowQuality=reduced>=2?0:options[SHADOWS];
        int particles=reduced?0:options[PARTICLES];
        glowGain=reduced>=2||!options[LIGHTS]?0:options[LIGHTS]==2?1.38f:1;
        float resolution=percentages[options[SCALE]]*.01f;
        if(reduced>=3)resolution=std::min(resolution,reduced==3?.80f:.70f);
        if(g.mode!=DRIVE)resolution=1;
        float range=distances[options[RANGE]],detailRange=details[options[DETAIL]];
        if(reduced){
            range=std::min(range,reduced>=2?630.f:815.f);
            detailRange=std::min(detailRange,reduced>=2?167.f:203.f);
        }
        float viewRange=mix(range*(1-haze*.54f),std::min(range,460.f),climate.x);
        if(garage||opening||g.cam!=2||car.overWater)vehicle(moving,car);
        if(garage&&g.row==ART){
            // Preview the selected effect on the turntable without changing
            // the actual vehicle, its drift score or its fuel.
            Car preview=car;preview.v=fwd(car.h)*18;preview.slip=11;preview.rearAngle=.42f;
            driftArt(preview,g.showroom*4,particles==0);
        }
        if(!garage)shoreDetails(g,car,opening);
        const Car* nearby[4]{};
        float nearest[4]={6400,6400,6400,6400};
        float intensity=clamp(night+.5f*dusk+.36f*haze+(car.covered()?.8f:0));
        if(!garage&&glowGain>0&&intensity>.03f){
            for(const auto& e:world.emitters)glow(e.p,e.tint,e.radius,intensity*.62f);
            if(g.cam!=2)vehicleLights(car,intensity);
        }
        auto drawBot=[&](Bot& b){
            float dist=len(b.car.p-eye);
            if(dist>285||dot(b.car.p-eye,dir)<-7)return;
            vehicle(moving,b.car,dist<43);
            if(dist<70)exhaustJets(b.car,g.worldTime);
            if(!opening&&dist<38)RainField::spray(effects,g,b.car,0);
            if(glowGain>0)vehicleLights(b.car,intensity);
            int i=int(std::max_element(nearest,nearest+4)-nearest);
            if(dist*dist<nearest[i]){
                nearest[i]=dist*dist;nearby[i]=&b.car;
            }
        };
        int solidVehicles=0;
        if(!garage){
            if((g.activity==RACING&&!g.dueling())||(!opening&&g.runout>0)){
                for(auto& b:g.bots)if(!b.retired)drawBot(b);
            }
            else for(auto& b:g.traffic)drawBot(b);
            // Full geometry on the current deck, light silhouettes through
            // the openings on adjacent floors and from the street.
            for(auto& c:g.parked){
                float d=len2(c.p-eye);
                if(d>sq(228)||dot(c.base()-eye,dir)<-6)continue;
                if(d<sq(50)&&fabsf(c.lift-car.lift)<5)vehicle(moving,c,d<sq(21));
                else{
                    auto& spec=c.model();V color=c.build.primary();
                    moving.m=suspension(c);
                    moving.box({0,.59f,0},{spec.width,.78f,spec.length},color,PAINT);
                    moving.box({0,.5f*(spec.roof+.85f),0},{spec.width*.92f,spec.roof-.84f,spec.length*.69f},rgb(0x162139),GLASS);
                    moving.box({0,spec.roof,0},{spec.width*.9f,.11f,spec.length*.65f},color);
                    for(float q:{-1.f,1.f})for(float r:{-1.f,1.f}){
                        moving.box({q*.85f,.28f,r*spec.length*.32f},{.34f,.62f,.67f},rgb(0x121323));
                        moving.box({q*.64f,.66f,r*spec.length*.5f},{.51f,.18f,.08f},r>0?rgb(0xc63642):white);
                    }
                    moving.m={};
                }
            }
            solidVehicles=int(moving.v.size());
            signalHeads(g,detailRange<200);
            if(!opening&&!car.overWater)marker(g);
            world.movingLandmarks(moving,eye,opening?g.titleTime:g.worldTime,viewRange);
            for(auto& skid:g.streaks)if(skid.age>0){
                V off=norm(cross(skid.b-skid.a,up))*.124f;
                V a=ground(skid.a,.078f),b=ground(skid.b,.078f);
                effects.alpha=clamp(skid.age*.48f,0,.62f);
                effects.quad(a-off,a+off,b+off,b-off,rgb(0x141224),SHADE,up);
            }
            effects.alpha=1;
            if(!opening){
                roadside(g);posters(g);
                mirroredStart=int(effects.v.size());
                exhaustJets(car,g.worldTime);
                driftArt(car,g.worldTime,particles==0);
                mirroredCount=int(effects.v.size())-mirroredStart;
                auto surface=g.map.footing(car.p);
                if(!car.lift&&car.speed()>8&&surface.loose*surface.gravel>.35f){
                    for(int i=0;i<(10+14*particles);i++){
                        float t=modulo(i*.383f+g.worldTime*1.91f,1);
                        V p=car.p-fwd(car.h)*(car.model().length*.3f)-car.v*(t*.45f);
                        p+=right(car.h)*((i%2?-1:1)*(.87f+t*(1.21f+sinf(i*31))));
                        effects.alpha=(1-t)*.33f*(1-g.rain*.73f)*smooth(8,19,car.speed());
                        effects.rock(ground(p,.19f+t*1.15f),V{1,.72f,1}*(.39f+t*.81f),rgb(0xf6d49d),SHADE,5);
                    }
                    effects.alpha=1;
                }
            }
            float wind=opening?g.titleTime:g.worldTime;
            if(len2(eye-inn)<sq(150))for(int i=0;i<(9+21*particles);i++){
                float t=modulo(wind*.19f+i*.2393f,1);
                V p=ground(inn+flat(-31+sinf(i*13.4f)*5,18*(i%3-1)+cosf(i*7.3f)*5),1+10*t);
                effects.alpha=.16f*sinf(t*pi);
                effects.rock(p+flat(3*t,0),V{1.87f,1.34f,1.75f}*(1+t),white,SHADE,5);
            }
            effects.alpha=1;
            // Wind-blown cherry blossom petals near the trees.
            for(auto p:world.blossoms)if(len2(p-eye)<sq(43))for(int i=0;i<(7+22*particles);i++){
                float a=i*11.7f+p.z,t=wind;
                V v=p+V{6.7f*cosf(a)+2.4f*sinf(t+a),4-10*modulo(a*5+t*.14f,1),6*sinf(a)+cosf(a+t)};
                V dx=right(t*2+a)*.082f;
                moving.tri(v-dx,v+dx,v+V{.021f,.1f,.062f},rgb(i%2?0xff84bb:0xffc7e4),BLOSSOM,up);
            }
        }
        Marine::draw(moving,effects,eye,opening?g.titleTime:g.worldTime,viewRange,climate.y,garage);
        drops.visible=0;
        if(!opening&&!garage){
            RainField::spray(effects,g,car,particles);
            drops.render(effects,g,eye,dir,particles);
        }
        actors.upload(moving,true);overlay.upload(effects,true);glowBuffer.upload(glows,true);
        glEnable(GL_DEPTH_TEST);glDepthMask(1);glDisable(GL_BLEND);
        float span=garage?16:65;
        Mat ortho={{1/span,0,0,0,0,1/span,0,0,0,0,-1.f/200,0,0,0,0,1}};
        V center=car.base()+(garage?V{}:dir*26);
        Mat light=ortho*look(center,-lightDir);
        LampRig player(car);
        lampShadows=shadowQuality>=3&&!reduced&&!garage&&intensity>.035f;
        if(shadowQuality){
            int size=shadowQuality==3?4096:shadowQuality==2?2048:1024;
            if(size!=shadowPixels){
                glActiveTexture(0x84c1);glBindTexture(GL_TEXTURE_2D,depths);
                glTexImage2D(GL_TEXTURE_2D,0,0x81a6,size,size,0,0x1902,GL_FLOAT,nullptr);
                glActiveTexture(0x84c0);shadowPixels=size;
            }
            glBindFramebuffer(GL_FRAMEBUFFER,framebuffer);glViewport(0,0,size,size);
            glClear(GL_DEPTH_BUFFER_BIT);
            glUseProgram(shadow);uniform(shadow,"light",light);
            uniform(shadow,"lampPass",0);uniform(shadow,"climate",climate);
            uniform(shadow,"time",opening?g.titleTime:g.worldTime);
            uniform(shadow,"car",car.base());uniform(shadow,"dir",fwd(car.h));
            uniform(shadow,"dimensions",V{car.model().width*.53f,car.model().length*.49f,0});
            for(auto& c:world.chunks)if(c.visible(light)){
                c.distant.draw();c.local.draw();
            }
            actors.draw();
            // Stop the beams at crests, vehicles and solid walls. Limit the
            // extra pass to Ultra Soft shadows and exclude markers and FX.
            if(lampShadows){
                if(!lampDepth){depthMap(lampDepth,4,1024,512);glActiveTexture(0x84c0);}
                glFramebufferTexture2D(GL_FRAMEBUFFER,0x8d00,GL_TEXTURE_2D,lampDepth,0);
                glViewport(0,0,1024,512);glClear(GL_DEPTH_BUFFER_BIT);
                Mat clip=player.viewProjection();
                uniform(shadow,"light",clip);uniform(shadow,"lampPass",1);
                for(auto& c:world.chunks)if(c.visible(clip)){
                    c.distant.draw();c.local.draw();
                }
                if(solidVehicles){glBindVertexArray(actors.vao);glDrawArrays(4,0,solidVehicles);}
                glFramebufferTexture2D(GL_FRAMEBUFFER,0x8d00,GL_TEXTURE_2D,depths,0);
            }
        }
        for(u32 prog:{stage,sky}){
            glUseProgram(prog);
            uniform(prog,"climate",climate);
            uniform(prog,"lightDir",lightDir);uniform(prog,"night",night);
            uniform(prog,"horizon",horizon);uniform(prog,"zenith",zenith);
            uniform(prog,"time",opening?g.titleTime:g.worldTime);uniform(prog,"haze",haze);uniform(prog,"dusk",dusk);
        }
        glUseProgram(stage);
        uniform(stage,"camera",vp);uniform(stage,"light",light);uniform(stage,"eye",eye);
        uniform(stage,"depths",1);uniform(stage,"shadows",float(shadowQuality));
        uniform(stage,"rain",opening?.24f:garage?0:g.rain);
        uniform(stage,"waterFilm",waterFilm);
        uniform(stage,"polish",reduced>=2?0.f:float(options[REFLECTIONS]));
        uniform(stage,"lightMap",2);uniform(stage,"lamps",car.brakingNow?1.f:0.f);
        uniform(stage,"lampDepth",4);uniform(stage,"lampShadows",int(lampShadows));
        if(lampShadows)uniform(stage,"lampClip",player.viewProjection());
        auto lamps=[&](const string& name,const LampRig& rig){
            uniform(stage,(name+".frame").c_str(),rig.worldToBody());
            uniform(stage,(name+".lens").c_str(),rig.layout.headlamp(1));
        };
        lamps("player",player);
        for(int i=0;i<4;i++){
            string name=fmt("traffic[%d]",i);
            if(nearby[i])lamps(name,LampRig(*nearby[i]));
            else uniform(stage,(name+".lens").c_str(),V{});
        }
        uniform(stage,"focus",g.focus&&!garage?1.f:0.f);
        uniform(stage,"viewRange",viewRange);uniform(stage,"car",car.base());
        uniform(stage,"dir",fwd(car.h));uniform(stage,"under",car.build.light());
        uniform(stage,"dimensions",V{car.model().width*.53f,car.model().length*.49f,0});
        uniform(stage,"puddles",3);
        V normal=roadNormal(car.p);
        uniform(stage,"wetNormal",normal);
        liveReflections=options[REFLECTIONS]==3&&!reduced&&!garage&&!car.covered()&&!car.flight
            &&!car.overWater&&car.ramp<0&&waterFilm>.06f&&wetRoad(car.base(),normal);
        beginScene(resolution);
        glClear(GL_DEPTH_BUFFER_BIT);
        bool scaledScene=resolution!=1&&surfaceReady;
        uniform(stage,"wetSurface",V{liveReflections?1.f/(scaledScene?sceneWidth:width):0.f,
            1.f/(scaledScene?sceneHeight:heightPx),0});
        // Opaque objects occlude distant streets and mountains. Submit the
        // nearest sectors first so the depth test can reject hidden fragments.
        actors.draw();
        std::array<std::pair<float,Chunk*>,chunkCount*chunkCount> visible;
        int count=0;
        for(auto& c:world.chunks){
            float distance2=c.distance2(eye);
            if(distance2>sq(viewRange)||!c.visible(vp))continue;
            visible[count++]={distance2,&c};
        }
        std::sort(visible.begin(),visible.begin()+count);
        for(int i=0;i<count;i++){
            auto [dist,c]=visible[i];
            c->distant.draw();
            if(dist<sq(detailRange))c->local.draw();
        }
        world.terrain.draw();world.back.draw();
        // The sky triangle is at far depth. Only pixels that are still
        // uncovered need the procedural cloud and sunrise shader.
        glDepthMask(0);glDepthFunc(0x0203); // LEQUAL
        glUseProgram(sky);glBindVertexArray(empty);glDrawArrays(4,0,3);
        glDepthFunc(0x0201);glUseProgram(stage); // LESS
        glEnable(GL_BLEND);glBlendFunc(0x0302,0x0303);overlay.draw();
        glBlendFunc(0x0302,1);glowBuffer.draw();glBlendFunc(0x0302,0x0303);
        glDepthMask(1);glDisable(GL_DEPTH_TEST);presentScene(resolution);
    }
};
