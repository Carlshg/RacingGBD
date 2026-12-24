#pragma once
// Closed, banked track. Tabulate arc length for the axle spacing and
// travel time for the gravity run. The train slows over each crest.
struct Coaster {
    static constexpr int count=160;
    Basis track[count+1];
    float distance[count+1]{},seconds[count+1]{};
    Coaster(){
        auto point=[](int i){
            float a=i*tau/count;
            return V{194+56*cosf(a),9+26*sq(.5f+.5f*cosf(3*a+.65f))+
                7*sq(.5f+.5f*sinf(2*a)),465+49*sinf(a)};
        };
        for(int i=0;i<count;i++){
            V p=point(i),dir=norm(point(i+1)-point(i-1));
            V side=norm(cross(dir,up));
            side=norm(side-up*(.16f+.28f*smooth(38,10,p.y)));
            track[i]={p,side,cross(side,dir),-dir};
        }
        track[count]=track[0];
        for(int i=1;i<=count;i++){
            V a=track[i-1].o,b=track[i].o;
            float ds=len(b-a);
            distance[i]=distance[i-1]+ds;
            seconds[i]=seconds[i-1]+ds/sqrtf(64+9.81f*(84-a.y-b.y));
        }
    }
    void train(Mesh& m,float time)const{
        auto locate=[](const float* list,float x){
            return int(std::upper_bound(list,list+count,x)-list)-1;
        };
        float t=modulo(time,seconds[count]);
        int j=locate(seconds,t);
        float front=mix(distance[j],distance[j+1],(t-seconds[j])/(seconds[j+1]-seconds[j]));
        for(int k=0;k<7;k++){
            float s=modulo(front-k*2.85f,distance[count]);
            int i=locate(distance,s);
            float a=(s-distance[i])/(distance[i+1]-distance[i]);
            Basis b=track[i],c=track[i+1];
            V z=norm(mix(b.z,c.z,a)),x=norm(mix(b.x,c.x,a));
            V y=norm(cross(z,x));
            m.m={mix(b.o,c.o,a),cross(y,z),y,z};
            m.box({0,.17f,0},{2.5f,.39f,2.4f},rgb(0x362842));
            m.box({0,.75f,0},{2.63f,.99f,2.6f},rgb(k%2?0xff443b:0xffba24),LAMP);
            m.box({0,1.36f,.61f},{2.2f,.81f,.42f},rgb(0x312c59));
            m.box({0,.73f,0},{2.71f,.18f,2.64f},white,NEON);
            if(!k)for(float side:{-1.f,1.f})m.box({side*.8f,1,-1.34f},{.48f,.23f,.15f},white,NEON);
        }
        m.m={};
    }
};
inline const Coaster& coaster(){static const Coaster ride;return ride;}

void World::pier(){
    const V pink=rgb(0xff3162),amber=rgb(0xffae26),mint=rgb(0x04dfdc),ink=rgb(0x263158);
    const V cream=rgb(0xffebc6),steel=rgb(0x236187),oak=rgb(0x8e4533);
    Mesh& base=chunk(flat(87,470)).base;
    base.box({16,-.55f,514},{12,1,40},oak);
    // Stagger the deck boards. The edges stand on piles, with water
    // visible underneath from both the quay and the far bank.
    for(int i=0;i<123;i++){
        float x=23+i*2;
        for(int j=0;j<5;j++){
            float z=418.5f+27*j;
            Mesh& m=chunk(flat(x,z)).base;
            m.box({x,-.54f,z},{2,1.04f,27},rgb(0xc78258)*(.9f+.025f*((i*3+j*5)%7)));
        }
    }
    auto rail=[&](V a,V b){
        V d=b-a;
        int n=int(ceilf(len(d)/6));
        for(int i=0;i<n;i++){
            V u=a+d*(float(i)/n),v=a+d*(float(i+1)/n),p=(u+v)*.5f;
            Mesh& m=chunk(p).base;
            m.box(u-up*.83f,{.59f,5.3f,.59f},ink);
            m.box(u+up*1.93f,{.65f,.35f,.65f},i%3?cream:amber,LAMP);
            m.beam(u+up*1.38f,v+up*1.38f,.135f,cream);
            m.beam(u+up*.62f,v+up*.62f,.095f,steel);
            m.beam(u-up*.84f,v-up*.84f,.47f,ink);
        }
        map.block((a+b)*.5f,fabsf(d.x)+.54f,fabsf(d.z)+.54f);
    };
    rail(flat(12,494),flat(22,494));rail(flat(22,494),flat(22,405));
    rail(flat(22,405),flat(268,405));rail(flat(268,405),flat(268,540));
    rail(flat(268,540),flat(22,540));rail(flat(22,540),flat(22,534));rail(flat(22,534),flat(12,534));
    for(float side:{-1.f,1.f}){
        float z=514+12*side;
        base.box({30,5,z},{1.4f,10,1.4f},ink);map.block(flat(30,z),1.4f,1.4f);
        base.box({30,11,z},{1.7f,4,1.7f},mint,NEON);
        base.tube({30,13,z},{30,15,z},1.7f,.08f,pink,6,LAMP);
        for(int j=0;j<22;j++)base.box({34+9.f*j,.007f,514+side*7},{8,.025f,.24f},cream,STRIPE);
    }
    base.box({30,9,514},{1.28f,4.6f,28},pink);
    base.box({30,9,514},{1.39f,3.98f,27},ink);
    for(float side:{-1.f,1.f})base.word({30-.75f*side,9,514},flat(0,side),"ASAHI  PIER",2.57f,cream);
    for(int i=-10;i<=10;i++)base.box({30,11.38f,514+i*1.25f},{1.4f,.35f,.35f},amber,NEON);
    pool(flat(30,514),18,pink);
    // Midway stalls with tiled gables, striped awnings and paper lanterns.
    const char* names[]={"TAKOYAKI","RING TOSS","SODA","ARCADE","TAIYAKI","GOLD FISH"};
    for(int i=0;i<6;i++){
        V p=flat(45+i*16.5f,471);
        auto& ch=chunk(p);Mesh& m=ch.base;Mesh& d=ch.detail;
        V color=i%3==0?pink:i%3==1?mint:amber;
        m.m=d.m=at(p);
        m.box({0,2.51f,0},{13,5.1f,9},oak);
        m.box({0,2.92f,4.52f},{11.7f,3.48f,.2f},ink);
        m.box({0,1.21f,5},{12,.35f,1.82f},cream);
        for(float s:{-1.f,1.f}){
            m.quad({-7,7,0},{7,7,0},{7,5,s*6},{-7,5,s*6},color,MATTE,norm({0,3,s}));
            m.tri({s*6.5f,7,0},{s*6.5f,5,5},{s*6.5f,5,-5},cream,MATTE,flat(s,0));
            d.tube({5*s,2.94f,6},{5*s,4.49f,6},.51f,.51f,pink,8,LAMP);
        }
        for(int j=-5;j<=5;j++){
            d.box({j*1.25f,4.72f,6},{1.25f,.76f,.19f},j%2?cream:color);
            d.box({j*.72f,1.81f,5.14f},{.54f,.75f,.6f},j%2?amber:mint,LAMP);
        }
        m.box({0,6.35f,4.6f},{11.2f,2.11f,.68f},ink);
        m.word({0,6.35f,4.98f},flat(1,0),names[i],1.22f,cream);
        m.m=d.m={};map.block(p+flat(0,.65f),13,10.3f);pool(p+flat(0,8),14,color);
    }
    // Festoon bulbs and flags above the drive, leaving full bus clearance.
    for(int i=0;i<5;i++){
        float x=54+36*i;
        auto& ch=chunk(flat(x,514));
        for(float z:{497.f,531.f}){
            ch.base.box({x,5,z},{.4f,10,.4f},steel);
            map.block(flat(x,z),.4f,.4f);pool(flat(x,z),12,i%2?pink:mint);
        }
        auto bulb=[&](int j){return V{x,7.6f+sq(j/8.5f)*2.25f,514+2.f*j};};
        for(int j=-8;j<=8;j++){
            V p=bulb(j);
            ch.detail.beam(p,bulb(j+1),.048f,ink);
            ch.detail.box(p-up*.31f,{.46f,.64f,.46f},j%3==0?mint:j%2?pink:amber,NEON);
            ch.detail.tri(p+flat(0,.46f),p+flat(0,1.55f),p+V{0,-1.38f,1},j%2?pink:cream);
        }
    }
    // Swing carousel in the centre of the coaster, away from the road.
    V hub=flat(194,461);
    auto& ride=coaster();
    Mesh& plaza=chunk(hub).base;
    plaza.tube(hub,hub+up*.86f,16,16,ink,24);
    plaza.tube(hub+up*.86f,hub+up*1.1f,16,15.7f,amber,24,LAMP);
    plaza.tube(hub+up*1.1f,hub+up*13,1.87f,1.18f,pink,12);
    plaza.tube(hub+up*13,hub+up*14,10.2f,10.2f,mint,24,LAMP);
    plaza.tube(hub+up*19,hub+up*23,.35f,.2f,amber,6);
    plaza.tri(hub+up*23,hub+V{4,22,0},hub+up*21,pink,LAMP);
    for(int i=0;i<24;i++){
        V dir=fwd(i*tau/24),next=fwd((i+1)*tau/24);
        plaza.tri(hub+up*19,hub+dir*10.2f+up*14,hub+next*10.2f+up*14,i%2?pink:cream,MATTE,norm(dir+up*2));
        plaza.box(hub+dir*10.15f+up*13.4f,{.6f,.63f,.6f},i%2?amber:cream,NEON);
        map.block(hub+dir*15,4,4);
    }
    pool(hub,29,mint);
    for(int i=0;i<ride.count;i++){
        Basis a=ride.track[i],b=ride.track[i+1];
        auto& ch=chunk(a.o);Mesh& m=ch.base;
        for(float s:{-1.f,1.f}){
            V rail={1.17f*s,0,0};
            m.beam(a(rail),b(rail),.19f,pink,LAMP);
            ch.detail.beam(a(rail),a({0,-1.12f,0}),.115f,cream);
        }
        m.beam(a({0,-1.12f,0}),b({0,-1.12f,0}),.28f,amber);
        m.beam(a({-1.42f,0,0}),a({1.42f,0,0}),.13f,cream);
        if(i%5)continue;
        if(a.o.z>497){
            // Forked supports span the access road, including tall buses.
            for(float z:{497.f,531.f}){
                V p=flat(a.o.x,z);
                m.tube(p,p+up*6.6f,.55f,.52f,steel,6);
                m.beam(p+up*6.6f,a({0,-1,0}),.52f,steel);
                map.block(p,1.15f,1.15f);
            }
            continue;
        }
        V foot=ground(a.o);
        m.tube(foot,a({0,-1,0}),.72f,.55f,steel,7);
        m.box(foot+up*.64f,{2.25f,1.3f,2.25f},ink);
        map.block(foot,2.25f,2.25f);
        for(float s:{-1.f,1.f})m.beam(foot+up*(a.o.y-5),a({s,0,0}),.17f,steel);
        if(i%10==0)pool(foot,16,mint);
    }
}

inline void swings(Mesh& m,float time){
    V center=flat(194,461);
    for(int i=0;i<12;i++){
        float a=time*.63f+tau*i/12;
        V chair=center+fwd(a)*12.4f+up*4.74f;
        V top=center+fwd(a)*8.25f+up*13;
        for(float s:{-1.f,1.f}){
            V offset=right(a)*(.72f*s);
            m.beam(top+offset,chair+offset,.058f,white);
        }
        m.m=at(chair,a+pi*.5f);
        V color=rgb(i%2?0xff3e61:0xffae24);
        m.box({0,0,0},{1.78f,.51f,1.21f},color,LAMP);
        m.box({0,.51f,.61f},{1.78f,1,.36f},color);
        m.m={};
    }
}
