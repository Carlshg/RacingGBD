#pragma once
#include "map.hpp"
#include "mesh.hpp"

constexpr int chunkCount=32;
struct Chunk {
    Mesh detail,base;
    Buffer local,distant;
    V pos,extent;
    void finish(){
        // A sector owns entire structures, including ramps, towers and floors
        // that extend well past the grid cell in which they were generated.
        V lo{1e6f,1e6f,1e6f},hi=-lo;
        if(base.v.empty()&&detail.v.empty())return;
        for(auto mesh:{&base,&detail})for(auto& pt:mesh->v){
            V v=pt.p;
            lo={std::min(v.x,lo.x),std::min(v.y,lo.y),std::min(v.z,lo.z)};
            hi={std::max(v.x,hi.x),std::max(v.y,hi.y),std::max(v.z,hi.z)};
        }
        pos=(lo+hi)*.5f;extent=(hi-lo)*.5f+V{2,2,2};
        local.upload(detail);distant.upload(base);detail=Mesh();base=Mesh();
    }
    float distance2(V eye)const{
        V d=eye-pos;
        return sq(std::max(0.f,fabsf(d.x)-extent.x))+sq(std::max(0.f,fabsf(d.y)-extent.y))
              +sq(std::max(0.f,fabsf(d.z)-extent.z));
    }
    // Test the most positive corner against each clip plane. This also
    // works for the orthographic shadow camera and wide monitor ratios.
    bool visible(const Mat& clip)const{
        if(!distant.size&&!local.size)return false;
        for(int i=0;i<3;i++)for(float s:{-1.f,1.f}){
            auto& m=clip.a;
            V n{m[3]+s*m[i],m[7]+s*m[4+i],m[11]+s*m[8+i]};
            float radius=dot(extent,{fabsf(n.x),fabsf(n.y),fabsf(n.z)});
            if(dot(pos,n)+radius+m[15]+s*m[12+i]<0)return false;
        }
        return true;
    }
};
struct World {
    Map& map;
    RNG rng;
    Chunk chunks[chunkCount*chunkCount];
    Buffer back,terrain;
    Mesh land,peaks;
    vector<V> blossoms,rotors;
    struct Emitter {V p,tint;float radius;};
    vector<Emitter> emitters;
    // Bake world-space light falloff once, after all procedural placement.
    // One texel covers two metres. Alpha contains contact occlusion.
    static constexpr int lightSize=2048;
    vector<u8> lighting=vector<u8>(lightSize*lightSize*4);
    void pool(V p,float r,V color,float opacity=0){
        int x0=int((p.x-r)*.5f)+1024,x1=int((p.x+r)*.5f)+1024;
        int z0=int((p.z-r)*.5f)+1024,z1=int((p.z+r)*.5f)+1024;
        for(int z=std::max(0,z0);z<=std::min(lightSize-1,z1);z++)
            for(int x=std::max(0,x0);x<=std::min(lightSize-1,x1);x++){
                float d=(sq(x*2-2047-p.x)+sq(z*2-2047-p.z))/sq(r);
                float w=sq(clamp(1-d))/(1+3*d);
                u8* a=&lighting[(z*lightSize+x)*4];
                float c[]={color.x,color.y,color.z,opacity};
                for(int i=0;i<4;i++)a[i]=byte(a[i]/255.f+c[i]*w);
            }
    }
    void uploadLight(){
        u32 tex;glGenTextures(1,&tex);glActiveTexture(0x84c2);
        glBindTexture(GL_TEXTURE_2D,tex);
        glTexImage2D(GL_TEXTURE_2D,0,0x8058,lightSize,lightSize,0,0x1908,0x1401,lighting.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D,0x2801,0x2703);glTexParameteri(GL_TEXTURE_2D,0x2800,0x2601);
        glActiveTexture(0x84c0);lighting={};
    }
    World(Map& map):map(map){}
    Chunk& chunk(V p){
        int x=std::clamp(int(p.x/128+16),0,31),z=std::clamp(int(p.z/128+16),0,31);
        return chunks[z*32+x];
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
        // A continuous sea plane would intersect below-grade parking.
        auto ocean=[&](float a,float b,float c,float d){
            land.quad({a,-2,b},{a,-2,d},{c,-2,d},{c,-2,b},rgb(0x18b6cb),SEA,up);
        };
        ocean(-6000,-6000,-1980,6000);ocean(1980,-6000,6000,6000);
        ocean(-1980,-6000,1980,-1980);ocean(-1980,1980,1980,6000);
        ocean(-1980,290,1980,490);ocean(21,490,815,1230);
        // Insert exact breaks where the terrain meets the harbour.
        vector<int> xs={21,815},zs={290,490,1230};
        for(int i=-1980;i<=1980;i+=12){xs.push_back(i);zs.push_back(i);}
        std::sort(xs.begin(),xs.end());std::sort(zs.begin(),zs.end());
        auto vert=[](int x,int z){return ground(flat(x,z),-.24f);};
        for(size_t i=1;i<xs.size();i++)for(size_t j=1;j<zs.size();j++){
            V a=vert(xs[i-1],zs[j-1]),b=vert(xs[i-1],zs[j]),c=vert(xs[i],zs[j]),d=vert(xs[i],zs[j-1]);
            if(water((a+c)*.5f))continue;
            bool excavated=false;
            for(auto& lot:parking)if(lot.level<0&&fabsf(a.x+6-lot.center.x)<21&&
                a.z-lot.center.z>=12&&a.z-lot.center.z<=86)excavated=true;
            if(excavated)continue;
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
        for(auto [p,i]:map.signals){
            Mesh& m=chunk(p).detail;
            m.m=at(ground(p),i*pi*.5f);
            // A zebra crossing at an event endpoint read like a permanent
            // finish line. Keep only the lane's stop bar at these junctions.
            bool eventJunction=false;
            for(auto& race:map.races)if(len2(p-race.path.points.front())<sq(48)||
                                        len2(p-race.path.points.back())<sq(48))eventJunction=true;
            if(!eventJunction)for(float a=-6.6;a<7;a+=1.2f)
                m.quad({a,.077f,-14},{a+.48f,.077f,-14},{a+.48f,.077f,-11},{a,.077f,-11},rgb(0xc3c2b9),STRIPE,up);
            m.box({8.2f,3.8f,-12},{.16f,7.6f,.16f},rgb(0x383c52));
            m.box({5,7.25f,-12},{6.4f,.12f,.13f},rgb(0x383c52));
            m.box({2.5f,6.85f,-12},{2.5f,.85f,.35f},rgb(0x1e2339));
            m.quad({.35f,.078f,-16},{7,.078f,-16},{7,.078f,-15.58f},{.35f,.078f,-15.58f},white,STRIPE,up);
            m.m={};
        }
    }
    void lamp(V p,float heading){
        pool(p-fwd(heading)*3.9f,16,rgb(0xffcca2)*.91f);
        Mesh& m=chunk(p).detail;m.m=at(ground(p,-.3f),heading);
        emitters.push_back({m.m({0,8.06f,2.8f}),rgb(0xffcb74),2.88f});
        V pole=rgb(0x444560);
        m.box({0,3.8f,0},{.18f,7.6f,.18f},pole);
        m.beam({0,7.5f,0},{0,8.35f,2.4f},.12f,pole);
        m.box({0,8.3f,2.8f},{.55f,.19f,1.45f},pole);
        m.box({0,8.18f,2.8f},{.48f,.075f,1.34f},rgb(0xffeaaa),LAMP);m.m={};
    }
    void tree(V p,float size,int kind){
        if(stuntLane(p,3)||map.trailGap(p)<6.6f)return;
        auto& ch=chunk(p);Mesh& m=ch.base;
        size_t first=m.v.size(),nearFirst=ch.detail.v.size();
        V b=ground(p,-.3f),h=b+up*size;
        V trunk=rgb(0x57393c);
        m.tube(b,h,.095f*size,.036f*size,trunk,5,MATTE,false);
        pool(p,size*1.52f,{},.55f);
        if(kind==0){
            for(int i=0;i<3;i++)m.tube(h+up*(size*(i*.45f-.42f)),h+up*(size*(.6f+.42f*i)),
                size*(.58f-.09f*i),0,rgb(i?0x258769:0x186458),6,MATTE,false);
        }else{
            bool sak=kind==2;
            if(sak){
                blossoms.push_back(h);
                // Limit the extra flowers to roadside trees.
                if(map.surface(p).edge<9)cherryCrown(b,size);
            }
            V tint=sak?rgb(0xff8eba):kind==3?rgb(0xff8132):rgb(0x72bc41);
            m.rock(h+up*(size*.42f),{size*.76f,size*.59f,size*.68f},tint*1.12f,sak?BLOSSOM:MATTE,6);
            for(int i=0;i<4;i++){
                V k=h+fwd(i*1.57f+.6f)*(size*.62f)+up*rng.range(-.42f,.35f);
                ch.detail.beam(h-up*(size*.55f),k,.055f*size,trunk);
                ch.detail.rock(k,{size*.54f,size*.38f,size*.6f},mix(tint,sak?rgb(0xffdfed):rgb(0xf4ef61),rng.range(.05f,.65f)),MATTE,6);
            }
        }
        bool sapling=size<3.86f;
        map.plant(p,sapling?.48f:clamp(size*.065f,.22f,.44f),sapling,
            kind==2?0xff94be:kind==3?0xff7c28:kind==0?0x35966c:0x9aca4b);
        m.foliage(first,b.y,sapling);
        ch.detail.foliage(nearFirst,b.y,sapling);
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
    void roof(Mesh& m,V p,float w,float d,float h,V slate=rgb(0x344263)){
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
        pool(m.m({0,0,z+4}),16,col*.86f+rgb(0xff8353)*.14f);
        emitters.push_back({m.m({0,3.8f,z+1.49f}),col,3.1f});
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
    // A lot has its own seed, so changing one facade does not reshuffle
    // the houses, trees or roads in other neighbourhoods.
    void home(Mesh& m,Mesh& d,float width,float depth,int style,RNG& r){
        V wood=rgb(0x573543),paper=rgb(0xffdead),frame=rgb(0x272d43);
        constexpr u32 walls[]={0xffe6c6,0xe7d2ca,0xd19a70,0xf5ebcf,0xaccabb,0xf7b686};
        constexpr u32 tiles[]={0x354262,0x52667b,0x365966,0x894944,0x343448};
        V tint=rgb(walls[r.pick(6)]),tile=rgb(tiles[r.pick(5)]);
        float z=depth*.5f,w=width*r.range(.78f,.98f);
        bool tall=style!=0,gable=style==1,flatTop=style==3;
        float h=tall?r.range(6.7f,8.25f):4.1f;
        float upper=style==2?.68f:1,shift=(w-w*upper)*.42f;
        m.box({0,1.4f,0},{w,5.2f,depth},tint);
        if(tall)m.box({shift,h*.5f+2,0},{w*upper,h-4,depth},style==2?wood:tint);
        if(flatTop){
            m.box({0,h,0},{w+.64f,.52f,depth+.72f},frame);
            d.box({-w*.31f,h+.7f,-3},{2.7f,1.35f,1.7f},rgb(0xb9c7d7));
        }else if(gable){
            V peak{0,h+4,0};
            for(float side:{-1.f,1.f}){
                V off={side*w*.58f,h-.29f,0},v=flat(0,z+1);
                m.quad(peak-v,peak+v,off+v,off-v,tile,MATTE,norm({side*.54f,1,0}));
                m.tri(peak+flat(0,z*side),V{-.55f*w,h-.21f,z*side},V{.55f*w,h-.21f,z*side},tint,MATTE,flat(0,side));
                m.beam(peak+v,off+v,.2f,wood);
            }
            d.box({0,h+1.5f,z+.06f},{2.1f,.77f,.18f},wood);
        }else roof(m,{shift,h,0},w*.57f*upper,z+.9f,r.range(1.7f,3.8f),tile);
        if(style==2)roof(m,{-w*.36f,4,0},w*.19f,z+.5f,1.45f,tile);
        // Asymmetric entry, sliding screens and an overhanging second floor.
        d.box({-w*.29f,1.78f,z+.1f},{2.3f,3.55f,.34f},wood);
        d.box({-w*.29f,2.1f,z+.27f},{1.57f,1.52f,.06f},paper,LAMP);
        d.box({-w*.29f,.22f,z+.68f},{3.47f,.49f,1.54f},frame);
        d.box({0,3.88f,z+.51f},{w+.3f,.28f,2.43f},tile);
        for(int i=0;i<=(tall?1:0);i++){
            float y=i?h-1.6f:2.26f,span=w*(i?.76f*upper:.48f),cx=i?shift:w*.18f;
            V a={cx,y,z+.13f};
            d.box(a,{span,1.98f,.38f},frame);
            for(int j=0;j<4;j++)d.box(a+V{(j-1.5f)*span*.238f,0,.202f},{span*.21f,1.67f,.06f},
                    r.pick(3)?rgb(0x425674):paper,LAMP);
            if(i&&style!=1){
                d.box({cx,y-.84f,z+.87f},{span+.5f,.19f,1.62f},frame);
                d.box({cx,y-.19f,z+1.61f},{span+.5f,.95f,.19f},style==2?wood:tint);
                d.box({cx,y+.37f,z+1.61f},{span+.5f,.1f,.13f},frame);
            }
        }
        for(float side:{-1.f,1.f}){
            d.box({w*.49f*side,h*.25f,z+.18f},{.29f,h*.5f,.22f},wood);
            d.box({w*.48f*side,2.1f,0},{w*.055f,1.49f,depth*.53f},frame);
        }
        d.box({w*.165f,.6f,z+1.82f},{w*.61f,1.6f,.63f},rgb(0x867b73));
        d.box({w*.165f,1.57f,z+1.82f},{w*.62f,.72f,.96f},rgb(r.pick(2)?0x508245:0x337262));
        if(style==0||style==1)d.tube({-w*.12f,2.27f,z+.8f},{-w*.12f,3.41f,z+.8f},.39f,.39f,rgb(0xff5132),7,LAMP);
        pool(m.m({0,0,z}),11,rgb(0xffaf68)*.58f,.24f);
    }
    void building(V p,float w,float depth,float h,float rot,int city,bool old=false){
        if(stuntLane(p,16)||map.trailGap(p)<21)return;
        auto& ch=chunk(p);Mesh& m=ch.base;Mesh& d=ch.detail;
        p=ground(p,-.36f);d.m=m.m=at(p,rot);
        if(fabsf(sinf(rot))>.7f)map.block(p,depth,w);else map.block(p,w,depth);
        static const u32 colors[]={0x90b4ce,0xbec9da,0xe2dacb,0x7297be,0xffb3a5,0xcac1df,0xe6e1d4,0x8cacc7};
        RNG lot{u32(180001+int(p.x*137+p.z*61))|1u};
        int id=lot.pick(12),style=lot.pick(5);
        V color=rgb(colors[(lot.pick(6)+city)%8]);
        if(old&&style!=4){
            home(m,d,w,depth,style,lot);
            m.m=d.m={};return;
        }
        m.box({0,h*.5f-1,0},{w,h+2,depth},old?rgb(0xffe6c6):color,old?MATTE:OFFICES);
        if(old){
            roof(m,{0,h,0},w*.57f,depth*.56f,2.4f);
            for(int i=-2;i<=2;i++)d.box({i*w*.187f,6.1f,depth*.5f},{w*.16f,1.78f,.24f},rgb(0x443446));
        }else{
            m.box({0,h-.3f,0},{w+.5f,1.35f,depth+.5f},color*.91f);
            V trim=rgb(city==2?0x355781:0x30345a);
            float z=depth*.5f;
            if(style==0){
                // Apartment balconies with alternating light and dark parapets.
                for(float y=5;y<h-2;y+=3.8f){
                    d.box({0,y,z+.62f},{w+.27f,.26f,1.7f},trim);
                    d.box({0,y+.61f,z+1.41f},{w+.24f,.94f,.16f},color*1.12f);
                }
                m.box({w*.39f,h*.5f,z+.34f},{w*.13f,h,2.53f},trim);
            }else if(style==1){
                // Setback roof terraces, flank glazing and a bright cornice.
                float tier=h*.14f;
                m.box({-w*.09f,h+tier*.5f,0},{w*.74f,tier,depth*.76f},color*.81f,OFFICES);
                m.box({-w*.17f,h+tier*1.4f,0},{w*.54f,tier*.81f,depth*.48f},color*.84f,OFFICES);
                m.box({0,h-.3f,0},{w+.65f,.4f,depth+.66f},rgb(city==0?0xff648e:0x65eceb),LAMP);
            }else if(style==2){
                for(int j=-2;j<=2;j++)m.box({j*w*.23f,h*.5f,z+.19f},{.63f,h,.74f},color*1.15f);
                m.box({w*.32f,h*.5f,z+.18f},{w*.11f,h+3,.97f},trim);
            }else if(style==3){
                for(float y=7;y<h-2;y+=7)m.box({0,y,0},{w+.62f,1,depth+.67f},trim);
                m.tube({0,h,0},{0,h+4,0},3,3,rgb(0xafc8d8),8);
            }else{
                m.box({-w*.31f,h*.52f,z},{w*.28f,h*1.12f,1.34f},trim);
                m.box({-w*.22f,h*.54f,z+.73f},{.26f,h*1.06f,.19f},rgb(0x00dae2),NEON);
            }
            d.box({0,h+1.6f,0},{w*.44f,3.2f,depth*.57f},color*.75f);
            if(h>32&&style!=1){
                m.box({0,h+4,0},{.22f,8,.22f},rgb(0x49577b));
                m.box({0,h+8,0},{.5f,.6f,.5f},rgb(0xff1829),NEON);
            }
            if(h>23&&id%3==0){
                m.box({0,h-4,depth*.5f},{w*.94f,5,.9f},rgb(id%2?0x285ae3:0xf72d56),LAMP);
                m.word({0,h-4,depth*.5f+.5f},{1,0,0},id%2?"SORA":"KAIDO",2.4f,white);
            }
        }
        if(w<32){
            if(old||style%2==0)shopfront(d,w,h,depth*.5f,id,old);
            else{
                d.box({0,2.03f,depth*.5f},{w*.97f,4.24f,.77f},rgb(0x252948));
                d.box({0,2,depth*.5f+.42f},{w*.47f,3.95f,.2f},rgb(0x80b1c7),LAMP);
                d.box({0,4.32f,depth*.5f+.77f},{w*.8f,.42f,2.96f},color);
                for(float s:{-1.f,1.f})d.box({s*w*.34f,1.91f,depth*.5f+1.87f},{.55f,4.65f,.62f},color);
            }
        }
        m.m=d.m={};
    }
    void cityBlocks(){
        for(int k=0;k<3;k++){
            auto& c=cities[k];
            for(int x=c.x0;x<c.x1();x+=200)for(int z=c.z0;z<c.z1();z+=200){
                V mid=flat(x+100,z+100);
                bool parkingSite=false;
                for(auto& lot:parking)if(len2(mid-lot.center)<1){parkingBlock(lot);parkingSite=true;}
                if(parkingSite)continue;
                V base=ground(mid,-.28f);
                Mesh& pavement=chunk(mid).base;
                pavement.box(base,{177,.38f,177},rgb(0xa6a7ad));
                if((x==0&&z==-200)||(x==-1400&&z==1000)||(x==1000&&z==600))continue;
                bool park=rng.pick(11)==0;
                for(int s=0;s<4;s++){
                    float a=pi*.5f*s;
                    V along=right(a),out=-fwd(a);
                    for(int i=0;i<5;i++){
                        V p=mid+along*(-56+28*i)+out*69;
                        if(park||rng.pick(8)==0){tree(p,5,rng.pick(2)+1);continue;}
                        float h=k==0?rng.range(14,79):rng.range(10,36);
                        if(k==0&&fabsf(p.x)<125)h*=.66f;
                        bool old=k==1?rng.pick(6)<5:k==2&&z>=1000&&rng.pick(3)!=0;
                        building(p,old?19:rng.range(19,26),old?18:22,old?8.3f:h,a,k,old);
                    }
                    for(int i=-1;i<=1;i++){
                        V p=mid+along*(i*56)+out*86;
                        lamp(p,a);tree(p+along*14,3.65f,k==1?2:1);
                    }
                }
                if(park){
                    for(int i=0;i<12;i++)tree(mid+fwd(i*tau/12)*34,5.6f,i%3);
                    if(k==1)pagoda(mid);
                    else chunk(mid).base.tube(base,base+up*.68f,21,21,rgb(0x43bcd4),20);
                    continue;
                }
                for(float a:{-1.f,1.f})for(float b:{-1.f,1.f})
                    building(mid+flat(27*a,27*b),39,41,k==1?9:rng.range(32,k==0?130:60),0,k,k==1);
            }
        }
    }
    void bridge(float x){
        for(float s:{-1.f,1.f}){
            V red=rgb(0xf34630);float side=x+s*(x==0?11.2f:10.4f);
            Mesh& m=chunk(flat(x,390)).base;
            for(float z:{325.f,455.f}){
                pool(flat(side,z),17,red);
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
            if(inCity||reserved(p)||(fabsf(p.x)<48&&p.z>490&&p.z<1290))continue;
            if(i%83==0&&map.surface(p).edge>21){
                building(p,18,16,8,0,1,true);continue;
            }
            tree(p,rng.range(3.1f,7.3f),p.z<-700?0:p.x<-740?3:rng.pick(3));
        }
        for(float z:{-710.f,-775.f,-840.f,-905.f,-970.f,-1035.f})
            torii(flat(0,z),0,3.62f);
        for(int j=0;j<10;j++){
            V p=flat(820+j*72,-670);
            if(map.trailGap(p)<12)p.x+=24;
            Mesh& d=chunk(p).base;
            d.tube(ground(p,-1),ground(p,46),2.2f,.81f,white,7);
            d.box(ground(p,46),{2.8f,2.1f,4.7f},white);
            rotors.push_back(ground(p,46)+flat(0,2.6f));
            map.block(p,4,4);
        }
    }
    // Small cherry clusters are separate from the far silhouette and only
    // enter the close-detail pass. Branches fork out over the pavement.
    void cherryCrown(V b,float scale){
        Mesh& m=chunk(b).detail;
        RNG r{unsigned(100001+int(b.x*29+b.z*17))};
        V branch=rgb(0x542639);
        for(int i=0;i<6;i++){
            V side=fwd(tau*i/6+.19f);
            V mid=b+(side*.38f+up*.76f)*scale;
            V tip=b+(side*1.04f+up*r.range(.87f,1.34f))*scale;
            m.beam(b+up*(scale*.42f),mid,scale*.048f,branch);
            m.beam(mid,tip,scale*.031f,branch);
            for(int j=0;j<3;j++){
                V a=tip+right(yaw(side))*(scale*(j-1)*.26f)+up*r.range(-.46f,.58f);
                V tint=rgb(j==1?0xff94b5:0xffbfd8)*r.range(.94f,1.08f);
                m.rock(a,V{.39f,.269f,.34f}*scale,tint,BLOSSOM,5);
                // Faceted blossom sprays on the underside of the crown.
                for(int k=0;k<4;k++){
                    V p=a+fwd(k*pi*.5f)*(.23f*scale)-up*r.range(.55f,1.23f);
                    V x=right(k)*r.range(.13f,.32f);
                    m.tri(p-x,p+x,p+up*.39f,rgb(k%2?0xffecf3:0xffb7db),BLOSSOM,up);
                }
            }
        }
        pool(b,8,rgb(0xff5078)*.45f);
    }
    void lanterns(V a,V b,int number){
        auto atLine=[&](float t){return ground(mix(a,b,t),9.35f-sinf(pi*t)*1.76f);};
        for(int j=0;j<number;j++){
            float t=(j+.5f)/number;V p=atLine(t);
            Mesh& m=chunk(p).detail;
            m.beam(atLine(float(j)/number),atLine(float(j+1)/number),.051f,rgb(0x372334));
            m.tube(p-up*1.08f,p-up*.19f,.324f,.327f,rgb(j%4==0?0xffdf9e:0xff4228),8,LAMP);
            m.tube(p-up*.22f,p,.21f,.134f,rgb(0x232035),6);
            m.tube(p-up*1.18f,p-up*1.06f,.19f,.23f,rgb(0x232035),6);
            pool(p,10,rgb(0xff6a38)*.31f);
            emitters.push_back({p-up*.54f,rgb(j%4==0?0xffbe55:0xff4324),1.85f});
        }
    }
    void vending(V p,float heading){
        Mesh& m=chunk(p).detail;
        m.m=at(ground(p),heading);
        m.box({0,1.02f,0},{1.36f,2.14f,.85f},rgb(0xe22836));
        m.box({0,1.48f,.439f},{1.19f,.98f,.055f},rgb(0xfaf0cd),LAMP);
        for(int i=0;i<6;i++)for(int k=0;k<3;k++){
            V c=rgb((i+2*k)%3==0?0xff3d52:i%2?0x2b84f6:0x42c7a1);
            m.box({(i-2.5f)*.18f,1.18f+k*.31f,.49f},{.121f,.217f,.055f},c,LAMP);
        }
        m.box({0,.34f,.45f},{.85f,.28f,.1f},rgb(0x202033));
        m.box({.44f,.79f,.46f},{.23f,.16f,.08f},rgb(0x1b2b46));
        m.word({-.18f,.76f,.47f},{1,0,0},"SODA",.152f,white);
        pool(p,8,rgb(0x65efff)*.68f);
        map.block(p,1.1f,1.1f);
        m.m={};
    }
    // Smaller streets follow the farm roads rather than the city grid.
    // Leave occasional gaps for views into the fields and hills.
    void hamlet(V start,float heading,int lots){
        V along=right(heading),back=fwd(heading);
        RNG local{u32(140012+int(start.x*71+start.z*41))};
        int lastPole=-1;
        V previous{};
        for(int i=0;i<lots;i++){
            V site=start+along*(i*31);
            V pad=site+back*local.range(23,31);
            if(stuntLane(pad,19)||map.trailGap(pad)<24||map.surface(pad,true).edge<13||water(pad))continue;
            bool blocked=false;
            for(auto& obj:map.solid[key(pad)])
                if(fabsf(pad.x-obj.center.x)<12+obj.w&&fabsf(pad.z-obj.center.z)<11+obj.d){blocked=true;break;}
            if(blocked)continue;
            if(i%5==1)tree(pad,6.23f,i%2?3:2);
            else building(pad,local.range(14.5f,19.f),14,8,heading,1,true);
            V base=site+back*12.7f;
            V a=ground(base-along*12,.54f),b=ground(base+along*6,.54f);
            Mesh& m=chunk(base).detail;
            m.beam(a,b,.46f,rgb(0x9a8f89));
            for(int j=0;j<4;j++)m.rock(mix(a,b,(j+.5f)*.25f)+up*.63f,{2.7f,1.23f,1.09f},
                                       rgb(i%3?0x4b8f51:0xa5bc44),MATTE,5);
            if(i%2==0){
                V pole=base+along*14.1f;
                V tip=ground(pole,9.3f);
                m.beam(ground(pole,-.2f),tip,.19f,rgb(0x48424d));
                m.beam(tip-back*1.7f,tip+back*1.7f,.092f,rgb(0x48424d));
                if(lastPole>=0&&i-lastPole==2){
                    for(int cable=-1;cable<=1;cable++){
                        auto wire=[&](float t){return mix(previous,tip,t)+back*(cable*1.19f)-up*(1.15f*sinf(t*pi));};
                        for(int j=0;j<6;j++)m.beam(wire(j/6.f),wire((j+1)/6.f),.035f,rgb(0x363347));
                    }
                }
                lastPole=i;previous=tip;
                if(i==2)vending(pole-along*1.3f,heading);
            }
        }
    }
    void visitors(V p,float heading,int count){
        Mesh& m=chunk(p).detail;
        RNG r{unsigned(480000+int(21*p.x+103*p.z))};
        constexpr u32 coats[]={0xf35362,0x307bb3,0xff9f22,0x46c6af,0xf5ebca,0x75579f};
        for(int i=0;i<count;i++){
            V site=p+right(heading)*(i*.92f)+fwd(heading)*r.range(-.45f,.45f);
            m.m=at(ground(site,-.12f),heading+r.range(-.64f,.64f));
            V coat=rgb(coats[r.pick(6)]),skin=rgb(0xffc399)*r.range(.73f,1.04f),hair=rgb(r.pick(2)?0x452736:0x19223c);
            float h=r.range(.84f,1.07f);
            m.box({0,1.11f*h,0},{.46f,.68f*h,.33f},coat);
            m.box({0,1.64f*h,0},{.36f,.42f*h,.36f},skin);
            m.box({0,1.82f*h,-.04f},{.4f,.19f*h,.43f},hair);
            m.box({0,1.62f*h,-.15f},{.39f,.39f*h,.14f},hair);
            bool wave=r.pick(3)==0;
            for(float q:{-1.f,1.f}){
                V foot={q*.131f,.09f,q*.071f};
                m.beam({q*.1f,.88f*h,0},foot,.124f,rgb(0x263552));
                m.box(foot,{.18f,.18f,.29f},hair);
                V hand={q*.34f,(wave&&q>0?1.88f:.85f)*h,.18f};
                m.beam({q*.23f,1.35f*h,0},hand,.109f,coat);
                m.box(hand,{.14f,.17f,.14f},skin);
            }
        }
        m.m={};
    }
    void villages(){
        hamlet(flat(-1310,-200),0,11);
        hamlet(flat(-700,-200),pi,8);
        hamlet(flat(720,-400),0,12);
        hamlet(flat(870,1400),pi,9);
        hamlet(flat(-820,1400),0,7);
        hamlet(flat(-600,997),-pi/2,5);
        // Hanging lanterns line the approach to the quay festival and the old town.
        for(int z:{959,914,719,676,634})lanterns(flat(-13,z),flat(14,z),14);
        for(int z:{830,1190,1380})lanterns(flat(-1412,z),flat(-1388,z),12);
        for(int z:{1035,972,935,880,845,761,704,661,615,566}){
            tree(flat(-12.2f,z),4.8f,2);
            if(z!=935&&z!=1035)tree(flat(13,z+6),5.12f,2);
        }
        for(int z:{1027,954,872,711,584})vending(flat(-13,z),-pi/2);
        for(int z:{605,659,708,834,904,954,994,1050,1144})visitors(flat(16,z),pi/2,2+z%3);
        for(int j=0;j<5;j++)for(float side:{-1.f,1.f})
            visitors(flat(-1222-11*j,1100+side*12),side>0?0:pi,2+j%2);
        for(auto& c:cities)for(int z=c.z0;z<c.z1();z+=200)
            for(int x=c.x0;x<c.x1();x+=200)visitors(flat(x+17,z+65),pi/2,2+(x+1600)/200%3);
        // Long, recognisable avenues instead of scattering isolated trees.
        for(int s:{-1,1}){
            for(int x=-985;x<-31;x+=22)if(abs(x+600)>27)
                tree(flat(x,800+s*13),5.12f,2);
            for(int x=-1530;x<-670;x+=30)if(abs(x+1400)>19)
                tree(flat(x,-600+s*14),4.9f,2);
            for(int z=-575;z<187;z+=26)if(abs(int(std::remainder(float(z),200.f)))>22)
                tree(flat(200+12*s,z),4.02f,2);
            for(int z=613;z<1380;z+=35)if(abs(int(std::remainder(float(z),200.f)))>24)
                tree(flat(1400+13*s,z),4.15f,2);
        }
        for(auto& c:cities)for(int x=c.x0;x<=c.x1();x+=200)
            for(int z=c.z0;z<c.z1();z+=200){
                V site=flat(x+12,z+49);
                if(len2(site-workshops[6].apron())>sq(18))vending(site,pi/2);
                // Cloth street banners with two-sided lettering.
                Mesh& m=chunk(site).detail;
                V a=ground(flat(x-12,z+36));
                m.box(a+up*2.85f,{.108f,5.8f,.108f},rgb(0x26223e));
                V cloth=a+V{.836f,3.8f,0};
                m.box(cloth,{1.55f,3.74f,.067f},rgb(x%400?0xda2654:0x2755aa),LAMP);
                for(float s:{-1.f,1.f})m.kanji(cloth+flat(0,s*.044f),{s,0,0},z%400?U"東京":U"車祭",1.14f,white,true);
            }
        // Stepped rice plots and ridges in the valley between the city grids.
        for(int x=-974;x<-85;x+=76)for(int z=564;z<1350;z+=62){
            V p=flat(x,z);
            if(stuntLane(p,36)||map.surface(p).edge<53)continue;
            Mesh& m=chunk(p).base;
            auto atPlot=[&](float dx,float dz){return ground(p+flat(dx,dz),-.132f);};
            V field=rgb((x+z)%3?0xa9d933:0x52bf94);
            for(int i=0;i<6;i++){
                float a=i*9-27;
                m.quad(atPlot(-35,a),atPlot(-35,a+8.7f),atPlot(35,a+8.7f),atPlot(35,a),field*(i%2?.91f:1),GRASS,up);
            }
            for(float q:{-35.f,35.f})m.beam(atPlot(q,-28),atPlot(q,28),.41f,rgb(0x597c32));
        }
        for(int x:{-885,-735,-500,-312,-135}){
            V p=flat(x,843);building(p,16,14,7.59f,pi,1,true);
            if(x==-312){pagoda(flat(-318,892));torii(flat(-312,819),0,1.85f);}
        }
    }
    void garages(){
        for(int i=0;i<workshopCount;i++){
            const auto& shop=workshops[i];
            V p=shop.center(),front=shop.outward();
            pool(shop.apron(),18,rgb(0x3decd3)*.87f);
            pool(p+front*10,12,rgb(0xff3262)*.83f);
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
    bool reserved(V p)const;
    void landmarks();
    void parkingBlock(const Parking& lot);
    void jumpSites();
    void wilds();
    void movingLandmarks(Mesh& m,V eye,float time,float viewRange);
    void build(){
        landscape();asphalt();quay();cityBlocks();countryside();garages();villages();landmarks();jumpSites();wilds();uploadLight();
        int tris=0;
        for(auto& c:chunks){c.finish();tris+=(c.local.size+c.distant.size)/3;}
        printf("Island: %d triangles in %d sectors\n",tris,chunkCount*chunkCount);
    }
};

#include "landmarks.hpp"
#include "parking.hpp"
#include "wilds.hpp"
