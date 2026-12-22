#pragma once
#include "map.hpp"
#include "mesh.hpp"

constexpr int chunkCount=32;
struct Chunk {
    Mesh detail,base;
    Buffer local,distant;
    V pos;
    void finish(){local.upload(detail);distant.upload(base);detail=Mesh();base=Mesh();}
};
struct World {
    Map& map;
    RNG rng;
    Chunk chunks[chunkCount*chunkCount];
    Buffer back,terrain;
    Mesh land,peaks;
    vector<V> blossoms;
    World(Map& map):map(map){}
    Chunk& chunk(V p){
        int x=std::clamp(int(p.x/128+16),0,31),z=std::clamp(int(p.z/128+16),0,31);
        auto& ch=chunks[z*32+x];
        ch.pos=ground(flat(x*128-1984,z*128-1984));return ch;
    }
    void landscape(){
        // Faceted ridgelines ring the island. A fluted, snow-capped volcano to the north.
        for(int i=0;i<80;i++){
            float a=i*tau/80;
            V p=fwd(a)*rng.range(3600,5100);
            float h=rng.range(270,780);
            peaks.rock(p-up*170,{960,h,820},rgb(0x6081ac)*rng.range(.65f,1.15f),MOUNTAIN,8);
        }
        constexpr int rays=70;
        V rings[6][rays];
        float radius[]={3100,2250,1310,890,550,205};
        float alt[]={-40,320,675,950,1270,1620};
        for(int j=0;j<rays;j++){
            float a=tau*j/rays,k=rng.range(.94f,1.08f);
            for(int i=0;i<6;i++)rings[i][j]=V{90,0,-6650}+fwd(a)*(radius[i]*k)+
                up*(alt[i]+(i==3?rng.range(-150,130):rng.range(-36,36)));
        }
        for(int j=0;j<rays;j++)for(int i=0;i<5;i++){
            int k=(j+1)%rays;
            V a=rings[i][j],b=rings[i][k],c=rings[i+1][k],d=rings[i+1][j];
            V base=rgb(i<2?0x536eab:0x6677ac),snow=rgb(0xfffcfa);
            float tone=.92f+.08f*sinf(j*1.7f)+.09f*sinf(j*tau/rays);
            peaks.tri(a,b,d,(i>=3?snow:base)*tone,MOUNTAIN);
            peaks.tri(b,c,d,(i>=3||(i==2&&j%3==0)?snow:base)*std::min(tone+.09f,1.f),MOUNTAIN);
        }
        back.upload(peaks);peaks=Mesh();
        land.quad({-6000,-2,-6000},{-6000,-2,6000},{6000,-2,6000},{6000,-2,-6000},rgb(0x18b6cb),SEA,up);
        // Insert exact breaks where the terrain meets the harbour.
        vector<int> xs={21,815},zs={290,490,1230};
        for(int i=-1980;i<=1980;i+=12){xs.push_back(i);zs.push_back(i);}
        std::sort(xs.begin(),xs.end());std::sort(zs.begin(),zs.end());
        auto vert=[](int x,int z){return ground(flat(x,z),-.24f);};
        for(size_t i=1;i<xs.size();i++)for(size_t j=1;j<zs.size();j++){
            V a=vert(xs[i-1],zs[j-1]),b=vert(xs[i-1],zs[j]),c=vert(xs[i],zs[j]),d=vert(xs[i],zs[j-1]);
            if(water((a+c)*.5f))continue;
            Mesh& m=chunk((a+c)*.5f).base;
            V grass=mix(rgb(0x75b958),rgb(0xb7d857),.5f+.25f*sinf(a.x*.024f)+.25f*cosf(a.z*.039f));
            m.tri(a,b,d,grass*rng.range(.96f,1.04f),GRASS);
            m.tri(d,b,c,grass*rng.range(.96f,1.04f),GRASS);
            auto bank=[&](V a,V b,V step){if(water((a+b)*.5f+step))
                m.quad(a,b,b-up*42,a-up*42,rgb(0x717083));};
            bank(a,b,flat(-1,0));bank(b,c,flat(0,1));bank(c,d,flat(1,0));bank(d,a,flat(0,-1));
        }
        terrain.upload(land);land=Mesh();
    }
    bool junction(V p,V f,float margin=2){
        for(auto& s:map.nearRoad[key(p)]){
            V d=s.b-s.a;
            if(fabsf(dot(norm(d),f))>.79f)continue;
            if(len(p-(s.a+d*clamp(dot(p-s.a,d)/len2(d))))<s.half+margin)return true;
        }
        return false;
    }
    void asphalt(){
        for(auto& road:map.roads){
            float w=road.width*.5f;
            Line& points=road.pts;
            auto edge=[&](int i){
                V a=norm(points[i]-points[std::max(i-1,0)]),b=norm(points[std::min(i+1,int(points.size()-1))]-points[i]);
                V r=cross(norm(a+b),up);
                return r/std::max(.7f,dot(r,cross(i?a:b,up)));
            };
            for(int i=1;i<int(points.size());i++){
                V a=points[i-1],b=points[i],f=norm(b-a);
                V r0=edge(i-1),r1=edge(i);
                float dist=len(b-a);
                int n=int(ceilf(dist/6));
                for(int j=0;j<n;j++){
                    float t=float(j)/n,s=float(j+1)/n;
                    V p=mix(a,b,t),q=mix(a,b,s),r=mix(r0,r1,t),u=mix(r0,r1,s),mid=(p+q)*.5f;
                    Chunk& ch=chunk(mid);Mesh& m=ch.base;
                    bool join=junction(mid,f),bridge=water(mid);
                    // Use the same surface plane for paint and asphalt on a slope.
                    auto pt=[&](float x,float offset,float along){
                        V start=mix(ground(p-r*w),ground(p+r*w),(x+w)/(2*w));
                        V end=mix(ground(q-u*w),ground(q+u*w),(x+w)/(2*w));
                        return mix(start,end,along)+up*offset;
                    };
                    auto strip=[&](float x,float y,float off,V color,int mat=STRIPE,float end=1){
                        m.quad(pt(x,off,0),pt(y,off,0),pt(y,off,end),pt(x,off,end),color,mat,up);
                    };
                    strip(-w,w,.02f,rgb(0x4d5061),ROAD);
                    if(join)continue;
                    V paint=rgb(0xfff9df),gold=rgb(0xffaa32);
                    strip(-.11,.11,.047f,gold);
                    for(float side:{-1.f,1.f}){
                        float x=(w-.65f)*side;
                        strip(x-.105f,x+.105f,.053f,paint);
                        if(w>=9)strip(w*.49f*side-.09f,w*.49f*side+.09f,.055f,paint,STRIPE,.50f);
                        if(!bridge){
                            strip(w*side,(w+2.7f)*side,-.06f,rgb(0x93959b),MATTE);
                            strip(w*side,(w+.29f)*side,.036f,rgb(0xddd4c6),MATTE);
                        }else{
                            V l=pt(w*side,0,0),k=pt(w*side,0,1);
                            m.quad(l,k,k-up*4,l-up*4,rgb(0x6a6275));
                            m.beam(l+up*.7f,k+up*.7f,.17f,rgb(0xf4eeeb));
                            m.beam(l,l+up*.85f,.14f,rgb(0x404566));
                        }
                    }
                }
            }
        }
        for(auto& c:cities) for(int x=c.x0;x<=c.x1();x+=200)for(int z=c.z0;z<=c.z1();z+=200){
            V p=flat(x,z);Mesh& m=chunk(p).detail;
            for(int i=0;i<4;i++){
                V f=fwd(i*pi*.5f);
                if(!c.contains(p+f*20))continue;
                m.m=at(ground(p),i*pi*.5f);
                for(float a=-6.6;a<7;a+=1.2f)m.quad({a,.077f,-14},{a+.58f,.077f,-14},{a+.58f,.077f,-11},{a,.077f,-11},rgb(0xfff5e1),STRIPE,up);
                m.box({8.2f,3.8f,-12},{.16f,7.6f,.16f},rgb(0x383c52));
                m.box({5,7.25f,-12},{6.4f,.12f,.13f},rgb(0x383c52));
                m.box({2.5f,6.85f,-12},{2.5f,.85f,.35f},rgb(0x1e2339));
                for(int k=0;k<3;k++)m.box({1.73f+.77f*k,6.85f,-12.2f},{.5f,.5f,.12f},rgb(k==0?0x23ffaf:0x48183b),k==0?NEON:MATTE);
                m.m={};
            }
        }
    }
    void lamp(V p,float heading){
        Mesh& m=chunk(p).detail;m.m=at(ground(p,-.3f),heading);
        V pole=rgb(0x444560);
        m.box({0,3.8f,0},{.18f,7.6f,.18f},pole);
        m.beam({0,7.5f,0},{0,8.35f,2.4f},.12f,pole);
        m.box({0,8.3f,2.8f},{.55f,.19f,1.45f},pole);
        m.box({0,8.18f,2.8f},{.48f,.075f,1.34f},rgb(0xffeaaa),LAMP);m.m={};
    }
    void tree(V p,float size,int kind){
        auto& ch=chunk(p);Mesh& m=ch.base;
        V b=ground(p,-.3f),h=b+up*size;
        V trunk=rgb(0x57393c);
        m.tube(b,h,.095f*size,.036f*size,trunk,5,MATTE,false);
        if(kind==0){
            for(int i=0;i<3;i++)m.tube(h+up*(size*(i*.45f-.42f)),h+up*(size*(.6f+.42f*i)),
                size*(.58f-.09f*i),0,rgb(i?0x258769:0x186458),6,MATTE,false);
        }else{
            bool sak=kind==2;
            if(sak)blossoms.push_back(h);
            V tint=sak?rgb(0xff8eba):kind==3?rgb(0xff8132):rgb(0x72bc41);
            m.rock(h+up*(size*.42f),{size*.76f,size*.59f,size*.68f},tint*1.12f,MATTE,6);
            for(int i=0;i<4;i++){
                V k=h+fwd(i*1.57f+.6f)*(size*.62f)+up*rng.range(-.42f,.35f);
                ch.detail.beam(h-up*(size*.55f),k,.055f*size,trunk);
                ch.detail.rock(k,{size*.54f,size*.38f,size*.6f},mix(tint,sak?rgb(0xffdfed):rgb(0xf4ef61),rng.range(.05f,.65f)),MATTE,6);
            }
        }
        if(size>3.1f)map.block(p,.35f,.35f);
    }
    void torii(V p,float angle,float s){
        Mesh& m=chunk(p).base;m.m=at(ground(p,-.28f),angle);
        V red=rgb(0xed3521),black=rgb(0x30253a);
        for(float side:{-1.f,1.f}){
            float x=side*3.1f*s;
            m.tube({x,0,0},{x*.93f,6*s,0},.36f*s,.29f*s,red,8);
            m.tube({x,0,0},{x*.985f,1.1f*s,0},.4f*s,.39f*s,black,8);
            map.block(m.m({x,0,0}),s*.55f,s*.55f);
            m.beam(V{side*3.1f,6.1f,0}*s,V{side*4.85f,6.5f,0}*s,.32f*s,black);
        }
        m.box(V{0,4.6f,0}*s,V{8.25f,.37f,.37f}*s,red);
        m.box(V{0,5.75f,0}*s,V{8.7f,.5f,.59f}*s,red);
        m.box(V{0,6.1f,0}*s,V{7,.27f,.92f}*s,black);
        m.box(V{0,5.2f,0}*s,V{.85f,1.42f,.56f}*s,black);
        m.kanji(V{0,5.2f,.31f}*s,{1,0,0},U"風",.61f*s,rgb(0xffda73));
        m.m={};
    }
    void roof(Mesh& m,V p,float w,float d,float h){
        V slate=rgb(0x344263);
        for(float side:{-1.f,1.f}){
            V a=p+flat(-w,side*d),b=p+flat(w,side*d);
            V c=p+V{w*.72f,h,0},e=p+V{-w*.72f,h,0};
            m.quad(a,b,c,e,slate,MATTE,norm({0,d,h*side}));
            m.beam(a,b,.16f,slate*.72f);
            m.tri(p+flat(w*side,-d),p+flat(w*side,d),p+V{w*.72f*side,h,0},slate,MATTE,norm({h*side,w*.28f,0}));
            m.beam(p+flat(w*side,-d),p+flat(w*side,d),.14f,slate);
        }
        m.beam(p+V{-w*.78f,h,0},p+V{w*.78f,h,0},.22f,slate*.75f);
    }
    void pagoda(V p){
        Mesh& m=chunk(p).base;m.m=at(ground(p),.32f);map.block(p,17,17);
        for(int i=0;i<5;i++){
            float w=10-i*1.14f,y=i*6;
            m.box({0,y+2,0},{w*1.55f,5,w*1.55f},rgb(0xb92721));
            m.box({0,y+1.6f,0},{w*1.6f,2,w*1.6f},rgb(0xffdfa0),LAMP);
            for(float s:{-1.f,1.f})for(float k=-1;k<=1;k+=.5f){
                m.box({s*w*.8f,y+2,k*w*.8f},{.55f,4,.55f},rgb(0xe83e24));
                m.box({k*w*.8f,y+2,s*w*.8f},{.55f,4,.55f},rgb(0xe83e24));
            }
            roof(m,{0,y+4,0},w,w,4);
        }
        m.tube({0,31,0},{0,42,0},.65f,.14f,rgb(0xffb837),7);m.m={};
    }
    void shopfront(Mesh& m,float w,float h,float z,int id,bool old){
        static const std::u32string signs[]={U"ラーメン",U"温泉旅館",U"寿司",U"海岸道",U"風モータース",U"ゲームセンター",U"焼肉",U"カゼホテル",U"新東京",U"青葉銀行",U"レース",U"酒屋"};
        static const u32 neon[]={0xf1324a,0x128695,0xff5726,0x2457bc,0xd02263,0x553aca};
        V col=rgb(neon[id%6]),wood=rgb(0x432d3a);
        m.box({0,2.1f,z},{w*.95f,3.8f,.3f},old?wood:rgb(0x172648));
        for(int i=-2;i<=2;i++){
            float x=i*w*.176f;
            m.box({x,1.8f,z+.22f},{w*.153f,2.6f,.13f},old?rgb(0xffbc75):rgb(0x57b8d5),LAMP);
            if(old)m.box({x,1.8f,z+.35f},{.16f,2.61f,.1f},wood);
        }
        m.box({0,3.85f,z+.7f},{w,1.36f,1},col,LAMP);
        m.kanji({0,3.85f,z+1.23f},{1,0,0},signs[id%12],.89f,white);
        if(old){
            roof(m,{0,4.52f,z+.52f},w*.51f,1.5f,.64f);
            for(float side:{-1.f,1.f}){
                m.tube({side*w*.39f,2.17f,z+1.24f},{side*w*.39f,3.28f,z+1.24f},.39f,.39f,rgb(0xff3f27),8,LAMP);
                m.box({side*w*.39f,2.17f,z+1.24f},{.45f,.13f,.45f},wood);
            }
        }
        float x=-w*.39f,length=std::min(h-1,old?6.f:13.f),width=old?1.67f:2.33f;
        m.box({x,5+length*.5f,z+.88f},{width,length,1.2f},col,LAMP);
        m.box({x+width*.48f,5+length*.5f,z+1.52f},{.11f,length,.08f},white,LAMP);
        auto& label=signs[(id+3)%12];
        m.kanji({x,5+length*.5f,z+1.53f},{1,0,0},label,std::min(width*.7f,length/(label.size()*1.23f)),white,true);
    }
    void building(V p,float w,float depth,float h,float rot,int city,bool old=false){
        auto& ch=chunk(p);Mesh& m=ch.base;Mesh& d=ch.detail;
        p=ground(p,-.36f);d.m=m.m=at(p,rot);
        if(fabsf(sinf(rot))>.7f)map.block(p,depth,w);else map.block(p,w,depth);
        static const u32 colors[]={0x90b4ce,0xbec9da,0xe2dacb,0x7297be,0xffb3a5,0xcac1df,0xe6e1d4,0x8cacc7};
        int id=rng.pick(12);
        V color=rgb(colors[(rng.pick(5)+city)%8]);
        m.box({0,h*.5f-1,0},{w,h+2,depth},old?rgb(0xffe6c6):color,old?MATTE:OFFICES);
        if(old){
            roof(m,{0,h,0},w*.57f,depth*.56f,2.4f);
            for(int i=-2;i<=2;i++)d.box({i*w*.187f,6.1f,depth*.5f},{w*.16f,1.78f,.24f},rgb(0x443446));
        }else{
            m.box({0,h-.3f,0},{w+.5f,1.35f,depth+.5f},color*.91f);
            d.box({0,h+1.6f,0},{w*.44f,3.2f,depth*.57f},color*.75f);
            if(h>32){
                m.box({0,h+4,0},{.22f,8,.22f},rgb(0x49577b));
                m.box({0,h+8,0},{.5f,.6f,.5f},rgb(0xff1829),NEON);
            }
            if(h>23&&id%3==0){
                m.box({0,h-4,depth*.5f},{w*.94f,5,.9f},rgb(id%2?0x285ae3:0xf72d56),LAMP);
                m.word({0,h-4,depth*.5f+.5f},{1,0,0},id%2?"SORA":"KAIDO",2.4f,white);
            }
        }
        if(w<32)shopfront(d,w,h,depth*.5f,id,old);
        m.m=d.m={};
    }
    void cityBlocks(){
        for(int k=0;k<3;k++){
            auto& c=cities[k];
            for(int x=c.x0;x<c.x1();x+=200)for(int z=c.z0;z<c.z1();z+=200){
                V mid=flat(x+100,z+100);
                V base=ground(mid,-.28f);
                Mesh& pavement=chunk(mid).base;
                pavement.box(base,{177,.38f,177},rgb(0xa6a7ad));
                bool park=rng.pick(8)==0;
                for(int s=0;s<4;s++){
                    float a=pi*.5f*s;
                    V along=right(a),out=-fwd(a);
                    for(int i=0;i<5;i++){
                        V p=mid+along*(-56+28*i)+out*69;
                        if(park||rng.pick(8)==0){tree(p,5,rng.pick(2)+1);continue;}
                        float h=k==0?rng.range(14,79):rng.range(10,36);
                        if(k==0&&fabsf(p.x)<125)h*=.66f;
                        bool old=k==1&&rng.pick(5)<3;
                        building(p,old?19:rng.range(19,26),old?18:22,old?8.3f:h,a,k,old);
                    }
                    for(int i=-1;i<=1;i++){
                        V p=mid+along*(i*56)+out*86;
                        lamp(p,a);tree(p+along*14,3.65f,k==1?2:1);
                    }
                }
                if(park){pagoda(mid);continue;}
                for(float a:{-1.f,1.f})for(float b:{-1.f,1.f})
                    building(mid+flat(27*a,27*b),39,41,rng.range(32,k==0?130:60),0,k);
            }
        }
    }
    void bridge(float x){
        for(float s:{-1.f,1.f}){
            V red=rgb(0xf34630);float side=x+s*(x==0?11.2f:10.4f);
            Mesh& m=chunk(flat(x,390)).base;
            for(float z:{325.f,455.f}){
                m.box({side,17,z},{1.95f,44,2.6f},red);
                m.box({side,39,z},{2,.25f,2.7f},rgb(0xffb592),NEON);
                if(s>0)for(float y:{15.f,32.f,37.f})
                    m.box({x,y,z},{2*(side-x),2,2.6f},red);
            }
            for(int i=-5;i<18;i++){
                auto cable=[&](float t){
                    float y=9+29*sq((t-6.5f)/6.5f);
                    if(t<0||t>13)y=38-(fabsf(t-6.5f)-6.5f)*7;
                    return V{side,y,325+t*10};
                };
                V p=cable(i);
                m.beam(p,cable(i+1),.23f,red);
                m.beam(ground(p),p,.084f,red);
            }
        }
    }
    void quay(){
        for(float x:{0.f,1200.f})bridge(x);
        for(int i=0;i<32;i++){
            float z=551+21*i;
            if(fabsf(z-800)<26)continue;
            bool garageSlot=fabsf(z-1013)<15;
            if(!garageSlot)building(flat(-24,z),17.8f,16,rng.range(7.43f,9.1f),-pi*.5f,1,true);
            if(i%2==0&&!garageSlot){
                lamp(flat(-11.6f,z),-pi*.5f);
                tree(flat(-13,z+8),rng.range(4.5f,6.45f),2);
            }
            V p=flat(14,z);
            if(i%3==1)tree(p,5.75f,2);
            else lamp(p,pi*.5f);
            Mesh& d=chunk(p).detail;
            // Paving, sea wall and lacquered railing
            for(int j=0;j<3;j++){
                V a=ground(flat(11,z+j*7)),b=ground(flat(11,z+j*7+7));
                d.quad(a,b,b+flat(10,0),a+flat(10,0),rgb(0xd3c2b9),MATTE,up);
                for(float dy:{.44f,1.f})d.beam(a+V{7,dy,0},b+V{7,dy,0},.081f,rgb(0xb72d2a));
                d.box(a+V{7,.46f,0},{.24f,1.23f,.23f},rgb(0xfc4a2d));
            }
            if(i%2){
                V a=ground(flat(-14.6f,z));
                d.box(a+up*5.7f,{.25f,12,.25f},rgb(0x463848));
                d.box(a+up*11.1f,{3.4f,.19f,.17f},rgb(0x463848));
                for(int l=-1;l<=1;l++)for(int j=0;j<4;j++){
                    auto point=[&](float t){return ground(flat(a.x+1.3f*l,z+10.5f*t),11.2f-sinf(t*pi*.25f)*1.32f);};
                    d.beam(point(j),point(j+1),.04f,rgb(0x342c48));
                }
            }
        }
        for(float z:{630.f,894.f,978.f,1146.f}){
            V p=ground(flat(-11.7f,z));Mesh& d=chunk(p).detail;
            d.box(p+up*2.7f,{.102f,5.9f,.12f},rgb(0x28213f));
            d.box(p+V{.83f,3.75f,0},{1.55f,3.95f,.06f},rgb(0xf62048),LAMP);
            d.kanji(p+V{.83f,3.75f,.043f},{1,0,0},U"桜祭",1,white,true);
        }
        pagoda(flat(-63,895));pagoda(flat(-62,644));
        torii(flat(15,931),0,1.43f);
        torii(flat(-45,800),pi*.5f,3.6f);
        // Blue direction board suspended above the northbound carriageway.
        V p=ground(flat(0,875));Mesh& m=chunk(p).detail;
        m.box(p+V{-11.5f,4.36f,0},{.27f,9,.27f},rgb(0x56556a));
        m.box(p+V{-5.8f,8.35f,0},{12,.26f,.26f},rgb(0x56556a));
        m.box(p+V{-5.8f,7.44f,.13f},{10.4f,3.35f,.2f},white);
        m.box(p+V{-5.8f,7.44f,.17f},{10.2f,3.15f,.2f},rgb(0x1450ac),LAMP);
        m.kanji(p+V{-7.82f,8.04f,.305f},{1,0,0},U"港",1.14f,white);
        m.kanji(p+V{-3.8f,8.04f,.305f},{1,0,0},U"光市",1.03f,white);
        m.word(p+V{-7.8f,6.72f,.31f},{1,0,0},"KASUMI",.6f,white);
        m.word(p+V{-3.8f,6.72f,.31f},{1,0,0},"HIKARI",.6f,white);
        for(int k=0;k<15;k++){
            float x=rng.range(60,710),z=rng.range(545,1180);
            Mesh& b=chunk(flat(x,z)).base;
            b.box({x,-1.7f,z},{11,1.5f,3.45f},rgb(0xf6eeec));
            b.beam({x,-1,z},{x,11,z},.1f,white);
            b.tri({x,10,z},{x,.1f,z},{x+5,.1f,z},rgb(k%2?0xff7968:0xfff2d5));
        }
    }
    void countryside(){
        for(int i=0;i<7900;i++){
            V p=flat(rng.range(-1979,1979),rng.range(-1979,1979));
            if(water(p)||map.surface(p).edge<5)continue;
            bool inCity=false;for(auto& c:cities)inCity|=c.contains(p,40);
            for(auto& shop:workshops)inCity|=len2(p-shop.center())<sq(47);
            if(inCity||(fabsf(p.x)<48&&p.z>490&&p.z<1290))continue;
            if(i%83==0&&map.surface(p).edge>21){
                building(p,18,16,8,0,1,true);continue;
            }
            tree(p,rng.range(3.1f,7.3f),p.z<-700?0:p.x<-740?3:rng.pick(3));
        }
        for(float z:{-710.f,-775.f,-840.f,-905.f,-970.f,-1035.f})
            torii(flat(0,z),0,3.62f);
        for(int j=0;j<10;j++){
            V p=flat(820+j*72,-670);
            Mesh& d=chunk(p).base;
            d.tube(ground(p,-1),ground(p,46),2.2f,.81f,white,7);
            for(int k=0;k<3;k++){
                V a=ground(p,46)+flat(0,1.35f);
                d.tube(a,a+V{cosf(k*tau/3+j),sinf(k*tau/3+j),0}*19,1.4f,.17f,white,4);
            }
        }
    }
    void garages(){
        for(int i=0;i<workshopCount;i++){
            const auto& shop=workshops[i];
            V p=shop.center(),front=shop.outward();
            auto& ch=chunk(p);Mesh& m=ch.base;Mesh& d=ch.detail;
            m.m=d.m=at(ground(p,-.15f),shop.face);
            bool alongX=fabsf(front.x)>.5f;
            map.block(p,alongX?16:21,alongX?21:16);
            V navy=rgb(0x1c2442),mint=rgb(0x35efcc),rose=rgb(0xfa2358);
            m.box({0,3.8f,0},{21,9.3f,16},navy);
            m.box({0,8.48f,0},{21.7f,.44f,16.9f},mint,LAMP);
            m.box({0,6.12f,8.84f},{21.8f,.42f,2.1f},rose,LAMP);
            m.box({0,7.23f,8.1f},{21,2.05f,.3f},navy);
            m.word({-.1f,7.18f,8.3f},{1,0,0},"KAZE  /  GARAGE",1.3f,white);
            m.box({8.45f,9.71f,7.52f},{3.92f,4.73f,1.21f},mint,LAMP);
            m.word({8.46f,9.7f,8.16f},{1,0,0},"G",3.17f,navy,1,DECAL);
            for(float side:{-1.f,1.f}){
                m.box({4.3f*side,2.93f,8},{7.25f,5.83f,.34f},rgb(0x313d5b));
                for(int j=0;j<12;j++)d.box({4.3f*side,.5f*j,8.2f},{7.29f,.07f,.033f},navy);
                d.box({4.3f*side,3.51f,8.22f},{6.77f,.79f,.04f},mint,LAMP);
                d.word({4.3f*side,1.97f,8.22f},{1,0,0},side<0?"01":"02",1.32f,white);
                d.box({side*8.81f,2.8f,8.11f},{.16f,5.6f,.37f},mint,NEON);
                d.kanji({side*9.72f,3,8.22f},{1,0,0},U"車修理",1.13f,white,true);
            }
            m.m=d.m={};
            V sign=shop.apron()+right(shop.face)*9;
            m.box(ground(sign,4.2f),{.33f,8.9f,.33f},navy);
            m.box(ground(sign,8.7f),alongX?V{3.62f,3.62f,.35f}:V{.35f,3.62f,3.62f},mint,LAMP);
            for(float side:{-1.f,1.f}){
                V toward=right(shop.face)*side;
                m.word(ground(sign,8.7f)+toward*.195f,cross(up,toward),"G",2.5f,navy,1,DECAL);
            }
            Basis plane=at(p,shop.face);
            auto pad=[&](float x,float z,float dy){return ground(plane({x,0,z}),dy);};
            d.quad(pad(-10.6f,8,0),pad(-10.6f,20,0),pad(10.6f,20,0),pad(10.6f,8,0),rgb(0x424359),ROAD,up);
            for(float side:{-1.f,1.f})for(float z:{14.f,16.f,18.f})
                d.quad(pad(0,z,.08f),pad(side*2,z+1,.08f),pad(side*2,z+1.49f,.08f),pad(0,z+.49f,.08f),mint,LAMP,up);
        }
    }
    void build(){
        landscape();asphalt();quay();cityBlocks();countryside();garages();
        int tris=0;
        for(auto& c:chunks){c.finish();tris+=(c.local.size+c.distant.size)/3;}
        printf("Island: %d triangles in %d sectors\n",tris,chunkCount*chunkCount);
    }
};
