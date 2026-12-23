#pragma once
#include "coast.hpp"
#include "mesh.hpp"

enum Vessel {LAUNCH,FERRY,SAIL,CARGO};
struct Channel {
    Vessel type;
    V center;
    float heading,straight,radius,speed,start;
    float distance()const{return straight*2+tau*radius;}
    // Closed shipping lanes with straight sides and semicircular ends.
    // Boats turn at a constant speed without reversing or snapping back.
    Basis pose(float t)const{
        float s=modulo(start+speed*t,distance());
        float angle=heading;
        if(s>=straight+pi*radius){s-=straight+pi*radius;angle+=pi;}
        V forward=fwd(angle);
        V p=center+forward*(std::min(s,straight)-straight*.5f);
        angle+=std::max(0.f,s-straight)/radius;
        return at(p-right(angle)*radius+up*seaLevel,angle);
    }
};
// The bridge spans have no navigable clearance. Each river loop stays
// between a pair of spans, with room for the old ferry and the wheel pier.
inline const Channel channels[]={
    {FERRY,flat(171,873),0,432,81,8,74},
    {LAUNCH,flat(171,873),0,432,81,8,757},
    {SAIL,flat(435,828),0,407,112,4,144},
    {SAIL,flat(435,828),0,407,112,4,900},
    {CARGO,flat(691,849),pi,448,65,6,233},
    {FERRY,flat(577,357),pi/2,946,36,9,48},
    {LAUNCH,flat(577,357),pi/2,946,36,9,1091},
    {LAUNCH,flat(-300,391),pi/2,413,58,8,273},
    {FERRY,flat(-994,390),pi/2,548,55,7,30},
    {LAUNCH,flat(-1638,386),pi/2,142,54,6,72},
    {FERRY,flat(1397,392),pi/2,211,56,8,17},
    {SAIL,flat(1813,390),pi/2,213,52,5,109},
    {SAIL,flat(10,2184),pi/2,3430,134,7,1910},
    {CARGO,flat(10,2184),pi/2,3430,134,7,1269},
    {FERRY,flat(10,2184),pi/2,3430,134,7,2490},
    {CARGO,flat(2180,0),0,3340,115,8,1290},
    {FERRY,flat(-2150,0),pi,3390,98,8,1920},
    {SAIL,flat(0,-2155),pi/2,3465,107,6,1510}
};

struct Marine {
    static void vessel(Mesh& m,Mesh& foam,Basis pose,Vessel type,float time,float phase,float storm,bool sailing,float distance){
        const V navy=rgb(0x192949),cream=rgb(0xfff1cc),red=rgb(0xf04936),window=rgb(0x284670),gold=rgb(0xffa429);
        V band=type==SAIL?rgb(0x2a719e):type==LAUNCH?red:type==FERRY?rgb(0x1497a5):navy;
        float l=type==CARGO?36:type==FERRY?17:type==SAIL?6.6f:5.7f,w=l*(type==CARGO?.21f:.258f);
        float h=type==CARGO?4.7f:type==FERRY?2.36f:1.04f;
        bool detailed=distance<345;
        float t=time*1.7f+phase;
        foam.m=pose;
        // Wet contact at the waterline and tapered ribbons behind the stern.
        foam.alpha=.37f;
        foam.quad({-w*1.3f,.048f,l},{-w*.7f,.048f,-l},{w,.048f,-l},{w*1.3f,.048f,l},rgb(0x084369),SHADE,up);
        if(sailing&&distance<630){
            for(float side:{-1.f,1.f})for(int i=0;i<9;i++){
                auto wave=[&](int j,float offset){
                    float k=j/9.f;
                    return V{side*(w*.64f+k*l*.83f+offset*(.28f+1.6f*k)+sinf(t*3-j)*.22f),.088f,l*(-.61f+k*3.48f)};
                };
                foam.alpha=.57f*(1-i/9.f);
                foam.quad(wave(i,0),wave(i,1),wave(i+1,1),wave(i+1,0),rgb(0xd0ffff),SHADE,up);
                if(detailed){
                    V p=wave(i,.14f);
                    foam.rock(p+up*.1f,{.59f,.16f+.15f*storm,.83f},white,SHADE,4);
                }
            }
        }
        foam.alpha=1;foam.m={};
        float bob=sinf(t)*(.12f+.21f*storm);
        pose.o.y+=bob;
        float tilt=cosf(.73f*t)*(.032f+.058f*storm)*(type==CARGO?.35f:1);
        pose.x=norm(pose.x+up*tilt);pose.y=norm(cross(pose.z,pose.x));
        m.m=pose;
        // Taper the bow and flare the gunwales with a coloured boot stripe.
        float zs[]={-1.08f,-.64f,.58f,.97f},width[]={.02f,.95f,1,.85f};
        for(int i=0;i<3;i++){
            auto corner=[&](int k,float side,float height){return V{side*width[k]*w*(.9f+.1f*height),height*h,l*zs[k]};};
            for(float side:{-1.f,1.f}){
                auto plank=[&](float a,float b,V color){
                    m.quad(corner(i,side,a),corner(i+1,side,a),corner(i+1,side,b),corner(i,side,b),color,MATTE,
                           norm({side,-.13f,i==0?-.41f:0.f}));
                };
                plank(-.76f,.28f,red);plank(.28f,.8f,band);plank(.8f,1,cream);
            }
            m.quad(corner(i,-1,1),corner(i,1,1),corner(i+1,1,1),corner(i+1,-1,1),cream,MATTE,up);
        }
        m.box({0,h*.38f,l*.957f},{1.6f*w,h*1.16f,.19f},band);
        if(type==SAIL){
            V mast={0,h,-1.2f};
            m.beam(mast,mast+up*14,.14f,navy);
            m.tri(mast+up*13.8f,mast+up*.8f,mast+V{1,1,6.65f},cream,LAMP);
            m.tri(mast+up*11.8f,mast+V{0,.4f,-5},mast+up*.38f,phase>5?gold:red,LAMP);
            m.tri(mast+up*14,mast+up*12.7f,mast+V{.46f,13.4f,2.4f},red,LAMP);
            m.box({0,h+.34f,1.9f},{2.5f,.69f,3.8f},window);
        }else if(type==CARGO){
            for(int i=0;i<6;i++)for(int j=-1;j<=1;j++)for(int k=0;k<2+(i+j)%2;k++){
                V colors[]={red,rgb(0x1e9bb6),gold,cream,navy};
                m.box({4.2f*j,h+1.41f+2.86f*k,-l*.66f+i*8.15f},{4.09f,2.78f,8},colors[(i+2*j+5+k)%5]);
            }
            m.box({0,h+6,l*.68f},{w*1.49f,12,10},cream);
            m.box({0,h+11,l*.68f},{w*1.77f,2,11},window);
            m.box({0,h+12.4f,l*.68f},{w*1.89f,.7f,11.21f},red);
            m.tube({0,h+10,l*.73f},{0,h+18,l*.73f},1.7f,1.7f,navy,8);
        }else{
            float top=h;
            for(int k=0;k<(type==FERRY?2:1);k++){
                float len=l*(k?1.12f:1.39f),size=w*(k?1.40f:1.61f);
                float y=type==FERRY?2.42f:1.72f;
                m.box({0,top+y*.5f,l*.094f},{size,y,len},cream);
                m.box({0,top+y*.64f,l*.094f},{size+.13f,y*.48f,len+.13f},window,GLASS);
                m.box({0,top+y,l*.094f},{size+.45f,.34f,len+.53f},k?red:band);
                if(detailed)for(float s:{-1.f,1.f})for(int j=0;j<=8;j++)
                    m.box({s*size*.5f,top+y*.6f,l*.094f+len*(j/8.f-.5f)},{.2f,y*.64f,.18f},cream);
                top+=y;
            }
            m.beam({0,top,0},{0,top+3.4f,0},.128f,navy);
            m.box({0,top+2.3f,0},{2.37f,.27f,.24f},cream);
            m.box({0,top+3.45f,0},{.31f,.29f,.31f},red,NEON);
            for(float s:{-1.f,1.f}){
                m.box({s*w*.84f,top,-l*.48f},{.43f,.36f,.42f},s<0?red:rgb(0x43f597),NEON);
                if(detailed)for(int j=-1;j<=1;j++){
                    V ring={s*.91f*w,h+.26f,j*l*.43f};
                    m.tube(ring,ring+flat(s*.14f,0),.48f,.48f,red,9);
                    m.tube(ring,ring+flat(s*.16f,0),.28f,.28f,cream,9);
                }
            }
        }
        m.m={};
    }
    static void draw(Mesh& m,Mesh& foam,V eye,float time,float range,float storm,bool showroom){
        auto boat=[&](Basis pose,Vessel type,float phase,bool moving){
            float d=len(pose.o-eye);
            float limit=type==CARGO?2000:1170;
            if(d>std::min(range,limit)|| (showroom&&len2(pose.o-flat(245,960))<sq(48)))return;
            vessel(m,foam,pose,type,time,phase,storm,moving,d);
        };
        for(auto& c:channels)boat(c.pose(time),c.type,c.start,true);
        // Floating pontoons just off Sakura Quay. Keep the land side clear.
        for(float z:{586.f,770.f,936.f,1070.f,1168.f}){
            if(len(eye-flat(53,z))>std::min(730.f,range))continue;
            m.m=at({53,seaLevel,z});
            m.box({0,.27f,0},{26,.64f,3.2f},rgb(0x725046));
            for(int i=-2;i<=2;i++){
                m.box({i*6.f,.5f,0},{.5f,3.4f,.52f},rgb(0x343450));
                m.box({i*6.f,2.21f,0},{.54f,.39f,.54f},rgb(0xffe6ba),LAMP);
            }
            m.m={};
            boat(at({49,seaLevel,z-5},pi*.5f),LAUNCH,z,false);
            boat(at({57,seaLevel,z+5},-pi*.5f),SAIL,z+1,false);
        }
        for(int i=0;i<7;i++)
            boat(at({288.f+4*i,seaLevel,589.f+91*i},.4f*i),SAIL,float(i),false);
    }
};
