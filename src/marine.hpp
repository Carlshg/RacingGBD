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
// Chine, boot stripe and rising bow share transverse sections.
        const float zs[]={-1.08f,-.89f,-.59f,-.21f,.54f,.83f,.97f};
        const float width[]={.016f,.56f,.92f,1,1,.9f,.77f};
        auto hull=[&](int i,float side,float y){
            float bow=sq(std::max(0.f,-zs[i]));
            float flare=.83f+.17f*y;
            return V{w*side*width[i]*flare,h*(y+.27f*bow*std::max(0.f,y)),l*(zs[i]+.13f*(1-y)*bow)};
        };
        for(int i=0;i<6;i++){
            for(float s:{-1.f,1.f}){
                auto plank=[&](float a,float b,V color){
                    V p=hull(i,s,a),q=hull(i+1,s,a),r=hull(i+1,s,b);
                    m.quad(p,q,r,hull(i,s,b),color,MATTE,norm(cross(r-q,q-p))*s);
                };
                plank(-.76f,.24f,red);plank(.24f,.72f,band);
                plank(.72f,.81f,white);plank(.81f,.94f,band);plank(.94f,1,cream);
                if(detailed&&type!=LAUNCH){
                    V p=hull(i,s,1),q=hull(i+1,s,1);
                    float rail=type==SAIL?.54f:1.04f;
                    m.beam(p,p+up*rail,.053f,navy);
                    m.beam(p+up*rail,q+up*rail,.057f,cream);
                    m.beam(mix(p,q,.5f),mix(p,q,.5f)+up*rail,.04f,navy);
                }
            }
            m.quad(hull(i,-1,1),hull(i,1,1),hull(i+1,1,1),hull(i+1,-1,1),cream,MATTE,up);
        }
        m.quad(hull(6,-1,-.76f),hull(6,1,-.76f),hull(6,1,1),hull(6,-1,1),band,MATTE,flat(0,1));
        // Loft chamfered sections, including raked glazing and roof eaves.
        using Ring=std::array<V,8>;
        auto deck=[](float w,float y,float a,float b)->Ring{
            return {V{-.55f*w,y,a},V{.55f*w,y,a},V{w,y,a+w*.76f},V{w,y,b-w*.39f},
                V{.7f*w,y,b},V{-.7f*w,y,b},V{-w,y,b-w*.39f},V{-w,y,a+w*.76f}};
        };
        auto loft=[&](Ring a,Ring b,V color,int mat=MATTE,bool roof=false){
            for(int i=0;i<8;i++){
                int j=(i+1)%8;
                m.quad(a[i],b[i],b[j],a[j],color,mat);
                if(roof)m.tri((b[0]+b[4])*.5f,b[i],b[j],color,mat,up);
                if(mat==GLASS&&detailed){
                    float post=type==LAUNCH?.048f:.086f;
                    m.beam(a[i],b[i],post,cream);
                    int n=int(len(b[j]-b[i])/1.95f);
                    for(int k=1;k<=n;k++){
                        float f=float(k)/(n+1);
                        m.beam(mix(a[i],a[j],f),mix(b[i],b[j],f),post,cream);
                    }
                }
            }
        };
        auto mast=[&](V p,float height){
            m.tube(p,p+up*height,.17f,.066f,navy,5);
            m.box(p+up*(height*.65f),{2.72f,.21f,.19f},cream);
            m.box(p+up*height,{.34f,.33f,.34f},red,NEON);
            for(float s:{-1.f,1.f})m.box(p+V{s*1.34f,height*.68f,0},{.21f,.19f,.24f},s<0?red:rgb(0x15feaf),NEON);
        };
        if(type==SAIL){
            V foot={0,h,-1.2f};
            m.beam(foot,foot+up*14,.13f,navy);
            m.beam(foot+up*.89f,foot+V{1,1,6.65f},.069f,navy);
            // Facets along the leech billow to leeward, with a reef stripe.
            auto sail=[&](float f,float u){
                return foot+V{(1-f)*(.96f*u+.86f*sinf(pi*u)),1+12.8f*f,(1-f)*u*6.65f};
            };
            for(int i=0;i<4;i++)for(int j=0;j<3;j++){
                float ys[]={0,.25f,.37f,1},a=ys[j],b=ys[j+1],u=i*.25f;
                V color=j==1?band:cream;
                if(j==2)m.tri(sail(a,u),sail(b,u),sail(a,u+.25f),color,LAMP);
                else m.quad(sail(a,u),sail(b,u),sail(b,u+.25f),sail(a,u+.25f),color,LAMP);
            }
            m.tri(foot+up*11.8f,foot+V{0,.4f,-5},foot+up*.38f,phase>5?gold:red,LAMP);
            m.tri(foot+up*14,foot+up*12.7f,foot+V{.46f,13.4f,2.4f},red,LAMP);
            loft(deck(1.34f,h,-1.65f,3.8f),deck(1.04f,h+.64f,-.9f,3.4f),window,GLASS);
            loft(deck(1.12f,h+.64f,-.95f,3.5f),deck(.95f,h+.78f,-.86f,3.37f),white,MATTE,true);
        }else if(type==LAUNCH){
            loft(deck(1.27f,h,-2.61f,4.24f),deck(1.1f,h+.36f,-2.26f,4.15f),red,MATTE,true);
            loft(deck(1.06f,h+.37f,-2.11f,1.34f),deck(.94f,h+1.3f,-.83f,1.22f),window,GLASS);
            loft(deck(1,h+1.28f,-1,1.44f),deck(.9f,h+1.44f,-.79f,1.26f),white,MATTE,true);
            m.box({0,h+.41f,2.58f},{1.97f,.15f,2.22f},navy);
            for(float s:{-1.f,1.f}){
                m.box({s*.54f,h+.67f,3.38f},{.79f,.75f,.41f},cream);
                m.beam({s*.53f,.12f,5.67f},{s*.53f,1.37f,5.84f},.47f,navy);
                m.box({s*.53f,1.34f,5.84f},{.71f,.49f,.81f},navy);
                m.box({s*1.08f,h+.52f,1.13f},{.16f,.16f,.27f},s<0?red:rgb(0x22ffaa),NEON);
                if(detailed)m.beam({s*1.06f,h+.45f,3.54f},{s*.92f,h+1.35f,.83f},.064f,cream);
            }
        }else if(type==CARGO){
            for(int i=0;i<5;i++)for(int j=-1;j<=1;j++)for(int k=0;k<2+(i+j+2)%2;k++){
                V colors[]={red,rgb(0x1e9bb6),gold,cream,navy};
                V p={4.2f*j,h+1.41f+2.86f*k,-20.f+i*8.15f};
                V c=colors[(i+2*j+5+k)%5];
                m.box(p,{4.09f,2.78f,8},c);
                if(j&&detailed)for(int n=-4;n<=4;n++)m.box(p+flat(2.06f*j,.84f*n),{.11f,2.52f,.14f},c*.75f);
            }
            loft(deck(5.96f,h,17,30),deck(4.62f,h+9,19,29),cream);
            loft(deck(5.8f,h+9,17,29),deck(6.6f,h+11,16,30),window,GLASS);
            loft(deck(6.88f,h+11,15.5f,30.5f),deck(6.82f,h+11.47f,15.5f,30.5f),red,MATTE,true);
            mast({0,h+11.5f,20},6);
            mast({0,h+1,-30},9.5f);
            m.tube({0,h+11,27},{0,h+15,28},1.7f,1.43f,navy,8);
            for(float s:{-1.f,1.f}){
                m.beam({0,h+9,-30},{s*5,h,-25},.068f,navy);
                if(detailed)for(int j=0;j<6;j++)m.box({6.98f*s,h*.5f,j*5.f-15},{.21f,.59f,1.1f},gold,LAMP);
            }
        }else{
            // Stepped passenger decks, forward wheelhouse and twin funnels.
            auto cabin=[&](float y,float size,float bow,float aft,V stripe){
                auto sill=deck(size,y+.81f,bow+.27f,aft);
                auto lintel=deck(size*.88f,y+2.44f,bow+2.34f,aft-.86f);
                loft(deck(size,y,bow,aft),sill,cream);
                loft(sill,lintel,window,GLASS);
                loft(deck(size*1.06f,y+2.44f,bow+1.38f,aft-.52f),
                     deck(size,y+2.79f,bow+1.56f,aft-.74f),stripe,MATTE,true);
            };
            cabin(h,3.94f,-10.51f,14.4f,band);
            cabin(h+2.79f,3.04f,-9.6f,2.88f,red);
            mast({0,h+5.58f,-3.52f},4.33f);
            for(float s:{-1.f,1.f}){
                V stack={2.14f*s,h+2.76f,6.3f};
                m.tube(stack,stack+V{0,3.41f,1.24f},.96f,.72f,red,8);
                m.tube(stack+V{0,3.41f,1.24f},stack+V{0,4.31f,1.58f},.72f,.71f,navy,8);
                V a={3.86f*s,h+3.81f,1};
                m.beam(a,a+flat(0,10.8f),.067f,cream);
                if(!detailed)continue;
                for(int j=0;j<=6;j++){
                    V post=a+flat(0,1.8f*j);
                    m.beam(post,post-up*1.22f,.054f,cream);
                }
                for(int j=-1;j<=1;j++){
                    V ring={s*4.22f,h+.46f,j*5.f+1.5f};
                    m.tube(ring,ring+flat(s*.14f,0),.48f,.48f,red,10);
                    m.tube(ring,ring+flat(s*.16f,0),.28f,.28f,cream,10);
                }
                m.tube({s*2.39f,h+3.41f,9.33f},{s*2.39f,h+3.41f,11.9f},.63f,.63f,gold,8);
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
