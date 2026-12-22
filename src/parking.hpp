#pragma once
// Each block connects directly to the south street. The two parking
// layouts share a footprint, with opposite ramp slopes and light colors.
void World::parkingBlock(const Parking& lot){
    auto& ch=chunk(lot.center);
    Mesh& m=ch.base;Mesh& d=ch.detail;
    m.m=d.m=at(lot.center);
    float h=lot.level;
    bool cellar=h<0;
    V ink=rgb(0x192139),trim=rgb(cellar?0x28ebd8:0xff4b42),concrete=rgb(0x959eb3);
    V paint=rgb(0xffcc37),warm=rgb(0xfff6d4);
    auto block=[&](float x,float z,float w,float depth){map.block(lot.center+flat(x,z),w,depth);};
    auto slab=[&](float x,float y,float z,float w,float depth,V c,int kind=MATTE){
        m.box({x,y-.22f,z},{w,.44f,depth},c,kind);
    };
    // The opening is left clear all the way from street level to the landing.
    slab(0,0,-32,177,112,concrete);
    for(float side:{-1.f,1.f})slab(49.25f*side,0,56,78.5f,64,concrete);
    slab(0,0,89,20,6,concrete);
    slab(0,h,-21,136,90,rgb(cellar?0x545e75:0x696e80),ROAD);
    float wallHeight=cellar?8:9.55f;
    float mid=cellar?-4:4.675f;
    auto wall=[&](float x,float z,float w,float depth){
        m.box({x,mid,z},{w,wallHeight,depth},cellar?rgb(0x6a7289):ink);
        m.box({x,h+1.06f,z},{w+.08f,.42f,depth+.08f},trim,LAMP);
        if(!cellar)for(int j=0;j<2;j++)
            m.box({x,2.7f+3*j,z},{w+.14f,.54f,depth+.14f},concrete);
        block(x,z,w,depth);
    };
    wall(0,-66,137,1);
    for(float s:{-1.f,1.f}){
        wall(68*s,-21,1,90);
        wall(39*s,24,58,1);
        block(10.25f*s,55,.52f,62);
    }
    auto ramp=[&](float x,float z,float dy=0){return V{x,h*clamp((86-z)/62)+dy,z};};
    m.quad(ramp(-10,86),ramp(10,86),ramp(10,24),ramp(-10,24),rgb(0x494e65),ROAD,norm({0,1,h/62}));
    for(float s:{-1.f,1.f}){
        float x=10*s;
        m.quad({x,0,24},{x,0,86},ramp(x,86,1),ramp(x,24,1),concrete);
        m.beam(ramp(x,24,1.05f),ramp(x,86,1.05f),.19f,trim,LAMP);
        m.beam(ramp(9*s,24,.065f),ramp(9*s,86,.065f),.11f,paint);
        for(int j=0;j<7;j++){
            float z=33+j*8;
            m.beam(ramp(s*2.7f,z,.08f),ramp(0,z-2,.08f),.18f,trim,LAMP);
        }
        m.box({s*10.4f,3.8f,85},{.54f,7.8f,.55f},ink);
        m.box({s*10.4f,3.4f,85.3f},{.21f,6.6f,.12f},trim,NEON);
        pool(lot.center+flat(7*s,85),17,trim*.76f);
    }
    m.box({0,7.16f,85},{21.7f,2.34f,.78f},ink);
    m.box({0,8.42f,85},{21.8f,.29f,1},trim,LAMP);
    m.word({0,7.22f,85.45f},{1,0,0},cellar?"P   /   B1    UNDERGROUND":"P   /   01    ROOFTOP",1.01f,white);
    m.word({0,7.22f,84.55f},{-1,0,0},"EXIT    /    SLOW",1.05f,paint);
    for(float s:{-1.f,1.f}){
        m.box({s*14.5f,5.2f,80},{.62f,10.4f,.62f},ink);
        m.box({s*14.5f,10,80},{1.6f,5,5},trim,LAMP);
        m.word({s*15.37f,10,80},{0,0,-s},"P",3.41f,ink,1,DECAL);
    }
    // Fluorescent beams, parking bays, columns with hazard tape, and parked cars.
    if(cellar){
        m.word({0,h+4.4f,-65.45f},{1,0,0},lot.center.x>0?"B1    /    HIKARI":"B1    /    KASUMI",2.84f,trim);
        m.box({0,h+5.73f,23.4f},{9,2.4f,.42f},ink);
        for(float s:{-1.f,1.f})m.box({s*3,h+7.28f,23.4f},{.16f,1,.16f},ink);
        m.word({0,h+5.73f,23.15f},{-1,0,0},"EXIT",1.24f,paint);
        m.word({0,h+5.73f,23.65f},{1,0,0},"B1",1.25f,trim);
    }
    for(float side:{-1.f,1.f})for(float z:{-47.f,3.f}){
        for(int k=0;k<4;k++){
            float x=side*(15+15*k);
            m.box({x,h+3.45f,z},{1.34f,6.9f,1.34f},ink);
            block(x,z,1.34f,1.34f);
            for(int j=0;j<4;j++)d.box({x,h+.35f+.48f*j,z},{1.39f,.26f,1.39f},paint);
            m.box({x,h+4.88f,z},{1.48f,1.7f,1.48f},trim,LAMP);
            if(k<3){
                V top={x+side*7.5f,h+6.84f,z};
                m.box(top,{15.1f,.53f,.97f},ink);
                m.box(top-up*.32f,{9,.14f,.56f},warm,NEON);
                emitters.push_back({m.m(top-up*.72f),warm,2.1f});
                pool(lot.center+flat(top.x,z),14,cellar?rgb(0x62e6ff):warm,.26f);
            }
        }
        for(int j=0;j<13;j++){
            float x=(14+j*4)*side;
            d.box({x,h+.045f,z-4.1f},{.121f,.04f,7.87f},warm,STRIPE);
            if(j==12||j%4==0||j%5==1)continue;
            x+=side*2;
            V a={x,h,z-4.53f};
            V col=rgb(j%3==0?0xd03852:j%3==1?0x5987c1:0xefdecf);
            m.box(a+up*.6f,{1.9f,.77f,4.59f},col,PAINT);
            m.box(a+up*1.14f,{1.79f,.58f,2.77f},ink,GLASS);
            m.box(a+up*1.47f,{1.82f,.16f,2.68f},col);
            for(float q:{-1.f,1.f})for(float r:{-1.f,1.f})
                d.box(a+V{q*.77f,.31f,r*1.51f},{.4f,.59f,.61f},ink);
            block(x,z-4.53f,1.9f,4.59f);
        }
        if(!cellar)m.box({side*37.5f,h+7.26f,z-2.4f},{49,.28f,11.67f},rgb(0x334570));
    }
    if(cellar)for(int j=-3;j<=3;j++){
        float x=18*j;
        m.box({x,h+6.85f,-22},{14,.68f,.89f},ink);
        m.box({x,h+6.46f,-22},{12,.15f,.84f},warm,NEON);
        pool(lot.center+flat(x,-22),16,rgb(0x86d8e7));
        emitters.push_back({m.m({x,h+6.27f,-22}),warm,2.3f});
    }
    m.m=d.m={};
}
void World::jumpSites(){
    for(auto& site:stunts){
        Mesh& m=chunk(site.at(86)).base;
        V r=right(site.heading),ink=rgb(0x242338),sun=rgb(0xffad23),hot=rgb(0xff2456);
        auto pt=[&](float x,float s,float off=0){
            float y=site.jump?Stunt::rise*clamp((s-Stunt::toe)/(Stunt::lip-Stunt::toe)):0;
            return ground(site.at(s)+r*x,off+y);
        };
        // Gravel run-up, painted shoulder lines and a beveled launch face.
        for(int j=0;j<19;j++){
            float z=12+j*4,z1=std::min(83.f,z+4);
            if(z>=83)break;
            m.quad(pt(-7,z,-.05f),pt(7,z,-.05f),pt(7,z1,-.05f),pt(-7,z1,-.05f),rgb(j%2?0xa48973:0xb09679),MATTE,up);
        }
        for(float side:{-1.f,1.f}){
            for(int j=0;j<5;j++){
                V a=pt(side*7.4f,18+14*j);
                m.box(a+up*1.29f,{.25f,3.2f,.25f},ink);
                m.box(a+up*2.26f,{.36f,.98f,.38f},j%2?hot:sun,NEON);
            }
            V a=ground(site.at(site.poster)+r*(7.58f*side));
            m.box(a+up*(site.jump?5:3),{.36f,site.jump?11.f:7.f,.36f},ink);
            m.box(a+up*(site.jump?10.6f:6.6f),{.54f,.56f,.54f},hot,NEON);
            map.block(a,.36f,.36f);
            pool(a,13,hot*.55f);
        }
        if(!site.jump)continue;
        float a=site.toe,b=site.lip;
        m.quad(pt(-6.3f,a),pt(6.3f,a),pt(6.3f,b),pt(-6.3f,b),ink,MATTE,norm(up-site.axis()*.25f));
        for(float s:{-1.f,1.f}){
            float x=6.3f*s;
            m.tri(pt(x,a),pt(x,b),pt(x,b,-site.rise),hot);
            m.beam(pt(x,a,.09f),pt(x,b,.09f),.165f,sun,NEON);
            for(int j=0;j<4;j++){
                float d=86+j*5;
                m.quad(pt(x*.7f,d,.06f),pt(0,d+2,.06f),pt(0,d+3.85f,.06f),pt(x*.7f,d+1.85f,.06f),j%2?sun:hot,LAMP,up);
            }
        }
        m.quad(pt(-6.3f,b),pt(6.3f,b),pt(6.3f,b,-site.rise),pt(-6.3f,b,-site.rise),ink);
    }
}
