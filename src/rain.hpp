#pragma once
#include "simulation.hpp"
#include "vehicles.hpp"

// Fixed seeds on a repeating 40 x 24 x 40 m volume. Only the choice of
// periodic image depends on the camera. Turning never moves a drop.
struct RainField {
    static constexpr int limit=4800;
    struct Drop {V p;float speed,alpha;};
    std::array<Drop,limit> drops;
    int visible=0;
    RainField(){
        RNG rng{710243};
        for(auto& d:drops){
            d.p={rng.range(-20,20),rng.range(-12,12),rng.range(-20,20)};
            d.speed=rng.range(14.5f,21.5f);
            d.alpha=rng.range(.12f,.35f);
        }
    }
    V position(const Drop& drop,const Game& g,V eye)const{
        V p=drop.p+g.rainDrift-up*(drop.speed*g.worldTime)-eye;
        return eye+V{modulo(p.x+20,40)-20,modulo(p.y+12,24)-12,modulo(p.z+20,40)-20};
    }
    V trail(const Drop& d,const Game& g)const{
        V velocity=g.wind-up*d.speed-g.car.v-up*g.car.vertical;
        return velocity*(.019f/(1+.012f*g.car.speed()));
    }
    void render(Mesh& fx,const Game& g,V eye,V dir,int detail){
        visible=0;
        if(g.rain<.01f||g.car.covered())return;
        int count=std::min(limit,int((1550+840*detail)*(.89f+.3f*g.storm)));
        float focus=g.focus?.52f:1;
        V tint=mix(rgb(0xb7d2ef),white,.27f+g.lightning*.61f);
        for(int i=0;i<count;i++){
            const Drop& d=drops[i];
            V p=position(d,g,eye),ray=p-eye;
            float depth=dot(ray,dir);
            if(depth<.78f||len2(ray)>sq(20)||sq(depth)*3.2f<len2(ray))continue;
            if(auto lot=garageFloor(p)){
                if(p.z<=lot->center.z+Parking::front&&p.y<(lot->level>0?24.f:0.f))continue;
            }
            if(p.y<height(p)&&!water(p))continue;
            V streak=trail(d,g)*focus;
            V side=norm(cross(streak,ray))*(.004f+depth*.00065f);
            fx.alpha=d.alpha*g.rain*smooth(.8f,2.4f,depth)*smooth(20,12,len(ray))*smooth(12,9,fabsf(ray.y));
            fx.quad(p-side,p+side,p+streak+side*.4f,p+streak-side*.4f,tint,SHADE,up);
            ++visible;
        }
        fx.alpha=1;
    }
    static void spray(Mesh& fx,const Game& g,const Car& c,int detail){
        if(c.flight||c.covered()||c.speed()<7||g.wetness()<.15f||fabsf(c.lift)>.2f)return;
        auto surface=g.map.surface(c.p);
        if(surface.edge>1.6f&&g.map.trailGap(c.p)>4.8f)return;
        float density=g.wetness()*smooth(7,33,c.speed());
        VehicleLayout layout(c);
        V across=right(c.h);
        for(float s:{-1.f,1.f})for(int i=0;i<6+detail*3;i++){
            float t=modulo(g.worldTime*2.85f+.617f*i+.24f*s,1.f);
            V q=c.p-fwd(c.h)*layout.rear+across*(s*(layout.track+t*.45f));
            q+=g.wind*(.09f*t)-c.v*(.21f*t);
            float r=.13f+.57f*t;
            fx.alpha=.16f*density*(1-t)*(.7f+.3f*sinf(i*34));
            fx.rock(ground(q,.18f+t*(.49f+.29f*cosf(i*15.f))),V{r,r*.61f,r},rgb(0xacc7e0),SHADE,4);
        }
        fx.alpha=1;
    }
};
