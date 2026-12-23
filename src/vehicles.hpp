#pragma once
#include "simulation.hpp"
#include "mesh.hpp"

Basis suspension(const Car& car){
    V f=fwd(car.h),r=right(car.h);
    V forward=norm(ground(car.p+f)-ground(car.p-f)+up*((car.pitch+car.grade)*2));
    V side=norm(ground(car.p+r)-ground(car.p-r)+up*(car.roll*2));
    if(car.overWater){forward=norm(f+up*car.pitch);side=norm(r+up*car.roll);}
    V normal=norm(cross(side,forward));
    return {car.base(.07f),norm(cross(forward,normal)),normal,-forward};
}

// Dimensions shared by the body, running gear, lamp lenses and their effects.
// Local axes are right, up and back. Only the front tire bases steer.
struct VehicleLayout {
    float w,l,r,track,front,rear,shoulder,lightY;
    bool heavy,tall,low;
    explicit VehicleLayout(const Car& car){
        int id=car.build[MODEL];
        w=car.model().width*.5f;l=car.model().length*.5f;
        heavy=id==BUS||id==TRUCK;tall=id==JEEP||id==VAN||id==PICKUP;
        low=id==EXOTIC||id==HYPER;
        r=heavy?.51f:tall?.454f:low?.332f:.359f;
        track=w-(low?.136f:.116f);
        front=-l*(id==BUS?.56f:.628f);rear=l*(id==BUS?.58f:.64f);
        shoulder=heavy?1.06f:tall?1.093f:low?.706f:id==MUSCLE?.92f:.861f;
        lightY=heavy||tall?shoulder-.22f:low?.402f:shoulder-.235f;
    }
    V headlamp(float side)const{return {side*w*.635f,lightY,-l-.03f};}
    V tailLamp(float side)const{return {side*w*.638f,shoulder-.14f,l+.04f};}
};

// Project world positions into chassis space. Use the same transform as
// the visible bodywork so banking, pitch and the parking ramps all agree.
struct LampRig {
    Basis body;
    VehicleLayout layout;
    explicit LampRig(const Car& car):body(suspension(car)),layout(car){}
    Mat worldToBody()const{
        auto& b=body;
        return {{b.x.x,b.y.x,b.z.x,0, b.x.y,b.y.y,b.z.y,0, b.x.z,b.y.z,b.z.z,0,
                 -dot(b.x,b.o),-dot(b.y,b.o),-dot(b.z,b.o),1}};
    }
    // Both lamps share a short-range depth map centred between the lenses.
    Mat viewProjection()const{
        Mat local=worldToBody();
        V mount=layout.headlamp(0);
        local.a[13]-=mount.y;local.a[14]-=mount.z;
        constexpr float near=.2f,far=64;
        Mat cone={{1.12f,0,0,0, 0,2.24f,0,0,
                   0,0,-(far+near)/(far-near),-1, 0,0,-2*near*far/(far-near),0}};
        return cone*local;
    }
};

void tires(Mesh& m,const Car& car,const VehicleLayout& fit,bool close){
    float r=fit.r;
    Basis base=m.m;
    V rim=rgb(trims[car.build[TRIM]]),dark=rgb(0x121323);
    for(float side:{-1.f,1.f})for(float z:{fit.front,fit.rear}){
        float turn=z==fit.front?car.steer*.44f:0;
        V axis=base.dir(right(turn))*side;
        V p=base({fit.track*side,r,z});
        m.m={p,axis,base.y,base.dir(-fwd(turn))};
        int n=close?16:8;
        m.tube({-.21f,0,0},{.17f,0,0},r,r,dark,n,RUBBER);
        m.tube({.16f,0,0},{.181f,0,0},r*.76f,r*.69f,rim*1.6f,n,PAINT);
        if(close){
            m.tube({.18f,0,0},{.187f,0,0},r*.62f,r*.62f,rgb(0x101324),14);
            for(int i=0;i<6;i++){
                float a=i*tau/6-car.spin;
                m.beam({.21f,0,0},{.193f,cosf(a)*r*.63f,sinf(a)*r*.63f},.036f,rim*1.38f,PAINT);
            }
            m.tube({.19f,0,0},{.236f,0,0},.072f,.076f,rgb(0xdce9fe),8);
        }
    }
    m.m=base;
}
// A ring is a cross section from sill to shoulder. Connecting rings gives the
// body a tapered plan view, bevelled corners, and separate fender highlights.
struct Ring {
    float z,w,y,raise=0;
    float edge()const{return y+raise;}
};
void bodywork(Mesh& m,const vector<Ring>& sections,float lower,V body,V second,int pattern){
    for(size_t i=1;i<sections.size();i++){
        auto a=sections[i-1],b=sections[i];
        for(float s:{-1.f,1.f}){
            auto band=[&](float lo,float hi,float w0,float w1,V col){
                m.quad({a.w*w0*s,mix(lower,a.edge(),lo),a.z},{a.w*w1*s,mix(lower,a.edge(),hi),a.z},
                       {b.w*w1*s,mix(lower,b.edge(),hi),b.z},{b.w*w0*s,mix(lower,b.edge(),lo),b.z},
                       col,PAINT,norm({s,(w0-w1)*1.3f,(a.w-b.w)/(b.z-a.z)}));
            };
            band(0,.28f,.95f,1,pattern==3?second:body*.91f);
            band(.28f,.45f,1,1,pattern==2?second:body);
            band(.45f,.86f,1,1,body);
            band(.86f,1,1,.915f,body*1.09f);
        }
        // Preserve the low centre of the hood. A separate shoulder sweeps
        // up over each tire and tapers back down towards the bumper.
        float cut=.57f;
        m.quad({-a.w*cut,a.y,a.z},{-b.w*cut,b.y,b.z},{b.w*cut,b.y,b.z},{a.w*cut,a.y,a.z},body,PAINT);
        for(float s:{-1.f,1.f}){
            m.quad({s*a.w*cut,a.y,a.z},{s*b.w*cut,b.y,b.z},
                   {s*b.w*.915f,b.edge(),b.z},{s*a.w*.915f,a.edge(),a.z},body,PAINT,
                   norm({-s*(a.raise+b.raise)*1.5f,1,(a.y-b.y)/(b.z-a.z)}));
        }
        if(pattern==1)for(float s:{-1.f,1.f})
            m.quad({.046f*s,a.y+.007f,a.z},{.046f*s,b.y+.007f,b.z},{.27f*s,b.y+.007f,b.z},{.27f*s,a.y+.007f,a.z},second,PAINT,up);
    }
    for(float s:{-1.f,1.f}){
        auto a=s<0?sections.front():sections.back();
        m.quad({-a.w,lower,a.z},{a.w,lower,a.z},{a.w,a.y,a.z},{-a.w,a.y,a.z},body,PAINT,flat(0,s));
    }
}
void cab(Mesh& m,float w,float y,float roof,float front,float rear,float topFront,float topRear,V body,V glass,bool pillar){
    float k=w*.84f;
    for(float s:{-1.f,1.f}){
        V a={s*w,y,front},b={s*k,roof,topFront},c={s*k,roof,topRear},d={s*w,y,rear};
        m.quad(a,b,c,d,glass,GLASS,norm({s,.24f,0}));
        m.beam(a,b,.055f,body,PAINT);m.beam(d,c,.074f,body,PAINT);
        m.beam(a,d,.025f,rgb(0x192138));
        m.beam(b,c,.04f,body,PAINT);
        if(pillar)m.beam(mix(a,d,.51f),mix(b,c,.51f),.048f,rgb(0x171731));
    }
    m.quad({-w,y,front},{-k,roof,topFront},{k,roof,topFront},{w,y,front},glass,GLASS,norm({0,topFront-front,y-roof}));
    m.quad({-w,y,rear},{w,y,rear},{k,roof,topRear},{-k,roof,topRear},glass,GLASS,norm({0,rear-topRear,roof-y}));
    m.box({0,roof,(topFront+topRear)*.5f},{2*k+.04f,.068f,topRear-topFront+.05f},body,PAINT);
}
void vehicle(Mesh& m,const Car& car,bool close=true){
    Build b=car.build;int type=b[MODEL];auto& spec=car.model();
    VehicleLayout fit(car);
    float l=fit.l,w=fit.w,H=spec.roof;
    V body=b.primary(),accent=b.second(),glass=rgb(0x1a2947),trim=rgb(trims[b[TRIM]]);
    V black=rgb(0x101124),red=rgb(0xff1036),lamp=rgb(0xfff9d7);
    bool tall=fit.tall,exotic=fit.low,heavy=fit.heavy;
    bool longRoof=type==JEEP||type==HATCH||type==VAN||type==WAGON||type==RALLY;
    float r=fit.r,y=fit.shoulder,ax=fit.front,az=fit.rear;
    m.m=suspension(car);
    m.box({0,r*.78f,0},{w*1.79f,.25f,l*1.94f},black);
    if(type==BUS){
        m.box({0,1.74f,0},{2*w,2.86f,2*l},body,PAINT);
        m.box({0,2.06f,0},{2*w+.035f,1.35f,2*l+.04f},glass,GLASS);
        m.box({0,1.06f,0},{2*w+.05f,.31f,2*l+.05f},accent,PAINT);
        m.box({0,H,0},{2*w,.22f,2*l},accent,PAINT);
        for(float s:{-1.f,1.f}){
            for(float z=-l+.1f;z<=l;z+=1.3f)m.box({s*w,2.09f,z},{.13f,1.51f,.115f},black);
            m.box({s*w,1.62f,-l+2.6f},{.16f,2.43f,1.12f},glass,GLASS);
            m.box({s*w,1.62f,-l+2.6f},{.18f,2.43f,.062f},accent);
            m.box({0,2.92f,s*(l+.03f)},{1.98f,.39f,.08f},black);
            m.word({0,2.92f,s*(l+.078f)},{s,0,0},"07  HIKARI",.239f,rgb(0xffbe40));
        }
        m.box({0,3.38f,1.1f},{1.9f,.23f,3.1f},rgb(0xcfd6e1));
    }else if(type==TRUCK){
        m.box({0,1.45f,-l+1.19f},{2*w,2.34f,2.4f},accent,PAINT);
        m.box({0,1.96f,-l+1.13f},{2*w+.03f,1.01f,2.36f},glass,GLASS);
        m.box({0,1.7f,1.11f},{2*w,2.52f,4.4f},body,PAINT);
        m.box({0,1.85f,l-.17f},{2*w-.33f,1.74f,.25f},black);
        for(int i=-2;i<=2;i++)m.rock({i*.33f,1.27f,l-.02f},{.32f,.45f,.23f},trim);
        for(float s:{-1.f,1.f}){
            m.box({s*w,1.43f,1.2f},{.11f,.36f,4.39f},accent);
            m.box({s*w,1.66f,l-.2f},{.18f,2.67f,.42f},accent);
            m.box({s*.9f,2.72f,-l+1},{.29f,.22f,.26f},rgb(0xff8328),NEON);
        }
        m.box({0,2.84f,l-.14f},{2*w,.42f,.38f},accent);
        m.word({0,2.85f,l+.06f},{1,0,0},"ECO  /  08",.235f,black,1,DECAL);
    }else{
        float nose=y*(exotic?.64f:tall?.95f:.89f),tail=y*(type==MUSCLE?1.05f:1);
        float crown=2*r+.12f;
        float rise=exotic?crown-y*.96f:0;
        bodywork(m,{{-l,w*.884f,nose},{-l*.83f,w*.978f,nose+.025f,exotic?.092f:0},
                    {ax-.205f,w*.994f,mix(nose+.025f,y*.96f,.59f),exotic?.158f:0},
                    {ax,w,y*.96f,rise},{ax+.21f,w,y*.976f,rise*.71f},
                    {-.31f*l,w*.976f,y},{.36f*l,w*.982f,y},{az,w,y+.018f,exotic?crown-y-.018f:0},
                    {l*.87f,w,y+.012f},{l,w*.917f,tail}},tall?.34f:.193f,body,accent,b[LIVERY]);
        float front=l*(type==VAN?-.86f:type==MUSCLE?-.28f:exotic?-.55f:-.405f);
        float rear=l*(type==PICKUP?.098f:longRoof?.925f:.648f);
        float topFront=front+l*(tall?.12f:exotic?.42f:.29f);
        float topRear=rear-l*(longRoof||type==PICKUP?.083f:exotic?.5f:.35f);
        cab(m,w*.872f,y,H,front,rear,topFront,topRear,b[LIVERY]==3?accent:body,glass,type!=SPORT&&!exotic);
        if(type==PICKUP){
            m.box({0,y+.024f,l*.54f},{1.6f*w,.04f,l*.77f},black);
            for(float side:{-1.f,1.f})m.box({side*w*.84f,y+.09f,l*.54f},{.14f,.22f,l*.86f},body,PAINT);
        }
        if(type==JEEP){
            m.tube({0,y+.08f,l},{0,y+.08f,l+.25f},.47f,.47f,black,16);
            m.tube({0,y+.08f,l+.25f},{0,y+.08f,l+.28f},.31f,.29f,trim*1.55f,12);
        }
        if(type==TAXI){
            m.box({0,H+.14f,.1f},{.79f,.25f,.31f},white,LAMP);
            for(float s:{-1.f,1.f})m.word({0,H+.14f,.1f+s*.16f},{s,0,0},"TAXI",.16f,black,1,DECAL);
        }
        for(float s:{-1.f,1.f}){
            m.box({s*w*.942f,y+.09f,front+.21f},{.39f,.145f,.205f},accent,PAINT);
            m.box({s*w*.942f,y+.09f,front+.32f},{.29f,.098f,.033f},trim,GLASS);
            m.box({s*w*.964f,tall?.34f:.191f,0},{.14f,.112f,l*1.13f},accent,PAINT);
            m.box({s*w*.986f,y*.866f,.12f},{.033f,.047f,.24f},trim);
            if(type==TAXI||b[LIVERY]==2)
                for(int i=0;i<7;i++)m.box({s*w*.99f,y*.6f,-.7f+.215f*i},{.028f,.18f,.209f},i%2?white:accent);
        }
        if(type==RALLY||type==MUSCLE)
            m.box({0,nose+.09f,-l*.66f},{w*.68f,.117f,.54f},accent);
        if(b[LIVERY]==1)for(float s:{-1.f,1.f})
            m.box({s*.15f,H+.037f,(topFront+topRear)*.5f},{.19f,.01f,topRear-topFront},accent,PAINT);
    }
    for(float s:{-1.f,1.f}){
        // A solid arch covers the tread all the way from the shoulder
        // to the wheel lip, including the lower-detail traffic model.
        for(float z:{ax,az}){
            const int slices=close?12:8;
            V paint=tall||heavy?trim:body;
            auto arch=[&](int i,float x,float extra){
                float t=i*pi/slices;
                return V{s*x,r+sinf(t)*(r+extra),z+cosf(t)*(r+extra)};
            };
            for(int i=0;i<slices;i++){
                V outer=arch(i,w+.089f,.072f),next=arch(i+1,w+.089f,.072f);
                V n=norm(outer-V{s*(w+.089f),r,z}+next-V{s*(w+.089f),r,z});
                m.quad(arch(i,w*.77f,.098f),outer,next,arch(i+1,w*.77f,.098f),
                       paint,PAINT,norm(n+flat(s*.089f,0)));
                m.quad(outer,arch(i,w+.089f,.022f),arch(i+1,w+.089f,.022f),next,
                       paint*.91f,PAINT,flat(s,0));
            }
        }
    }
    if(heavy&&b[LIVERY]){
        float sign=type==BUS?1.26f:1.04f;
        for(float s:{-1.f,1.f}){
            if(b[LIVERY]==1){
                m.box({s*.28f,(type==BUS?H+.121f:2.966f),(type==BUS?0.f:1.11f)},{.22f,.025f,(type==BUS?1.96f*l:4.35f)},accent,PAINT);
                m.box({s*.28f,1.14f,l+.061f},{.22f,1.44f,.045f},accent,PAINT);
            }else if(b[LIVERY]==2){
                for(int i=0;i<8;i++)m.box({s*(w+.088f),sign,-l*.19f+.32f*i},{.04f,.32f,.315f},i%2?white:trim);
            }else{
                m.box({s*(w+.075f),.65f,0},{.045f,.51f,1.95f*l},accent,PAINT);
                m.box({0,.55f,s*(l+.024f)},{1.98f*w,.37f,.055f},accent,PAINT);
            }
        }
    }
    // Rear valance, lamp housings, brake lights, badge and exhausts.
    float bumper=heavy?.56f:tall?.52f:.352f;
    m.box({0,bumper,l},{w*1.81f,.24f,.08f},body,PAINT);
    m.box({0,bumper-.149f,l},{w*1.87f,.123f,.13f},trim);
    m.box({0,y-.152f,l+.014f},{w*1.81f,.277f,.04f},black);
    m.box({0,bumper,-l},{w*1.79f,.222f,.08f},trim);
    m.box({0,bumper-.131f,-l},{w*1.87f,.058f,.173f},accent,PAINT);
    int brake=car.brakingNow?NEON:BRAKE;
    for(float s:{-1.f,1.f}){
        if((type==COUPE||type==GT||type==RALLY)&&close){
            for(int k=0;k<2;k++){
                V a={s*w*(.49f+k*.263f),y-.145f,l+.025f};
                m.tube(a,a+flat(0,.045f),.127f,.122f,red,14,brake);
                m.tube(a+flat(0,.045f),a+flat(0,.05f),.074f,.074f,rgb(0x621022),12,brake);
                m.tube(a+flat(0,.05f),a+flat(0,.055f),.041f,.041f,rgb(0xff6a4e),10,brake);
            }
        }else if(type==MUSCLE){
            for(int j=0;j<3;j++)m.box({s*(.45f+.146f*j),y-.151f,l+.04f},{.094f,.208f,.04f},red,brake);
        }else m.box(fit.tailLamp(s),{.48f*w,exotic?.072f:.167f,.045f},red,brake);
        m.box(fit.headlamp(s),{.47f*w,.109f,.068f},lamp,HEADLAMP);
        if(close){
            V e={s*w*.69f,bumper-.154f,l+.01f};
            m.tube(e,e+flat(0,.129f),.097f,.097f,rgb(0xb9c7d7),10);
            m.tube(e+flat(0,.132f),e+flat(0,.136f),.07f,.07f,black,10);
        }
    }
    if(close){
        m.box({0,bumper+.043f,l+.063f},{.503f,.211f,.047f},rgb(0xf8f2d3),LAMP);
        m.word({0,bumper+.043f,l+.089f},{1,0,0},"86-27",.125f,rgb(0x0d2931),1,DECAL);
        m.word({0,y-.13f,l+.041f},{1,0,0},"K A Z E",.067f,white);
        if(!heavy&&!longRoof&&type!=PICKUP) m.box({0,y+.048f,l*.648f-.025f},{.57f,.039f,.05f},red,brake);
    }
    if(b[WING]){
        float base=type==TRUCK?2.99f:heavy||longRoof?H+.05f:y;
        float high=base+(b[WING]==1?.064f:b[WING]==2?.273f:.447f);
        float z=l*(longRoof?.84f:.926f);
        for(float s:{-1.f,1.f}){
            m.box({s*w*.63f,(high+base)*.5f,z},{.083f,high-base+.09f,.18f},trim);
            if(b[WING]>1)m.box({s*w*.95f,high,z},{.055f,.177f,.327f},body,PAINT);
        }
        m.box({0,high,z},{w*1.93f,.071f,b[WING]==3?.373f:.227f},accent,PAINT);
    }
    if(b[GLOW])for(float s:{-1.f,1.f})
        m.box({0,bumper-.219f,s*l*.987f},{1.4f*w,.023f,.069f},b.light(),NEON);
    tires(m,car,fit,close);
    m.m={};
}
