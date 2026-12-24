#pragma once
void World::terminal(){
    const V ink=rgb(0x26374d),gold=rgb(0xffaf26),ivory=rgb(0xffebcc),blue=rgb(0x0d788f);
    const V glass=rgb(0x255070),red=rgb(0xe54931);
    // Bonded freight shed. Four recessed roller doors face the apron.
    V shed=flat(959,641);
    map.block(shed,39,49);
    Mesh& m=chunk(shed).base;
    m.m=at(shed,pi*.5f);
    m.box({0,6,0},{49,12,39},rgb(0xb9c9d1),CONCRETE);
    for(float side:{-1.f,1.f}){
        m.quad({-26,15,0},{26,15,0},{26,12,21*side},{-26,12,21*side},blue,MATTE,norm({0,7,side}));
        m.tri({24.5f*side,15,0},{24.5f*side,12,20},{24.5f*side,12,-20},ivory,MATTE,flat(side,0));
        m.box({24.6f*side,2.1f,0},{.4f,4.2f,39},blue);
        for(int i=-3;i<=3;i++)
            m.box({24.6f*side,8.5f,5.f*i},{.5f,2.6f,4.5f},glass,GLASS);
        for(int j=0;j<3;j++)
            m.tube({14*side,13,6.f*j-6},{14*side,17,6.f*j-6},1.7f,1.35f,ink,8);
    }
    m.box({0,8.6f,21.5f},{51,.66f,5},ink);
    m.box({0,10.56f,19.65f},{49,2.96f,.53f},blue);
    m.word({0,10.55f,19.96f},flat(1,0),"AOBANE   /   FREIGHT  02",1.94f,ivory);
    for(int i=0;i<4;i++){
        float x=-17.4f+11.6f*i;
        m.box({x,3.8f,19.51f},{9.7f,7.6f,.37f},ink);
        for(int j=0;j<10;j++)m.box({x,.35f+j*.7f,19.76f},{8.5f,.64f,.13f},rgb(0x64748b));
        m.box({x,8.25f,22},{3.6f,.21f,.54f},ivory,NEON);
        for(float s:{-1.f,1.f}){
            m.box({x+s*4.68f,1.47f,19.89f},{.4f,3,.44f},gold);
            m.box({x+s*4.68f,.03f,25},{.21f,.03f,11},ivory,STRIPE);
        }
        m.word({x,4.06f,19.95f},flat(1,0),fmt("0%d",i+1),2.1f,ivory);
        pool(m.m({x,0,24}),14,rgb(0xffdba6));
    }
    m.m={};
    // Stack rows with truck aisles in between. Keep the centre line clear
    // from the weighbridge to the ship. Ribs and hardware are local detail.
    const V paints[]={red,blue,ivory,gold,rgb(0x313d70),rgb(0x1f9686)};
    int serial=0;
    for(float z:{622.f,639.f,671.f,721.f,748.f,779.f})for(int i=0;i<3;i++){
        if((z==671&&i==0)||(z==721&&i==2)||(z==779&&i==0))continue;
        V p=flat(855+i*17,z);
        auto& ch=chunk(p);
        map.block(p,15.75f,5.25f);
        int n=1+(i*3+int(z))%4;
        for(int k=0;k<n;k++){
            V col=paints[(++serial+int(z))%6];
            V q=p+up*(1.93f+k*3.86f);
            ch.base.box(q,{15.75f,3.81f,5.25f},col);
            for(float s:{-1.f,1.f}){
                if(serial%3==0)
                    ch.base.word(q+flat(0,s*2.7f),flat(s,0),"AOI  LINE",1.36f,white);
                else for(int j=-7;j<=7;j++)
                    ch.detail.box(q+flat(j,s*2.64f),{.21f,3.46f,.09f},col*.72f);
                for(float a:{-1.6f,-.41f,.41f,1.6f})
                    ch.detail.box(q+flat(7.91f*s,a),{.12f,3.48f,.093f},ink);
                ch.detail.box(q+V{7.92f*s,.92f,s*.83f},{.1f,.42f,.66f},ivory);
            }
        }
        for(float s:{-1.f,1.f})ch.detail.box(p+flat(0,s*3.23f),{16,.04f,.16f},ivory,STRIPE);
    }
    // A parked reach stacker with a telescoping boom, cab and lifting beam.
    for(V p:{flat(858,672),flat(908,778),flat(959,735)}){
        auto& b=chunk(p).base;
        map.block(p,5.7f,11.8f);
        b.m=at(p);
        b.box({0,2.12f,0},{4.66f,2.5f,9.3f},gold);
        b.box({0,3.53f,3.24f},{4.98f,1.6f,3.8f},ink);
        b.box({0,5.31f,-.5f},{3.36f,3.66f,3.54f},glass,GLASS);
        b.box({0,7.23f,-.5f},{3.87f,.3f,4},gold);
        b.box({0,7.67f,-.5f},{.72f,.55f,.5f},gold,NEON);
        for(float s:{-1.f,1.f}){
            for(float z:{-3.19f,3.19f}){
                V a={s*1.71f,1.4f,z},c=a+flat(s*1.2f,0);
                b.tube(a,c,1.49f,1.49f,ink,12);
                b.tube(c,c+flat(s*.15f,0),.78f,.78f,gold,9);
            }
            b.beam({s*2,3,3},{s*2,7,-5},.6f,gold);
            b.beam({s*2,3,-2},{s*2,6,-3.3f},.23f,ivory);
            b.box({s*1.46f,3.25f,5.2f},{.73f,.45f,.13f},red,LAMP);
        }
        b.box({0,6.6f,-5.27f},{8.2f,1.17f,1.52f},ink);
        b.m={};
    }
    // A double-width entry with a gatehouse beside the driving line.
    Mesh& gate=chunk(flat(975,695)).base;
    gate.box({969,3,678},{13,6,10},blue);
    map.block(flat(969,678),13,10);
    gate.box({969,4.41f,678},{13.19f,2.42f,10.2f},glass,GLASS);
    gate.box({969,6.08f,678},{15,.49f,12},ivory);
    for(float s:{-1.f,1.f}){
        V p=flat(978,695+s*11);
        gate.box(p+up*5,{1.27f,10,1.27f},gold);
        map.block(p,1.27f,1.27f);
        for(int i=0;i<4;i++)gate.box(p+up*(.63f+i*1.22f),{1.31f,.62f,1.31f},ink);
        gate.box({978,8.62f,695+5*s},{.83f,.4f,4},white,NEON);
        for(int i=0;i<11;i++)gate.box({949+3.f*i,0,695+s*9},{1.6f,.054f,2.63f},gold,STRIPE);
    }
    gate.box({978,10.18f,695},{1.17f,3.76f,24},ink);
    gate.box({978,12.12f,695},{1.28f,.42f,24.3f},gold,LAMP);
    for(float s:{-1.f,1.f})gate.word({978+s*.63f,10.2f,695},flat(0,-s),"AOBANE  PORT",1.98f,ivory);
    pool(flat(978,695),19,rgb(0xffda94));
}

inline void cargoTrolleys(Mesh& m,V eye,float time,float viewRange){
    for(int i=0;i<2;i++){
        float z=657+i*70;
        if(len2(eye-flat(829,z))>sq(viewRange+65))continue;
        // Decelerate into the stops. Hoist clear of the cargo before
        // traversing the ship's rail. Keep the lane underneath passable.
        float t=time*.21f+pi*i;
        float phase=.5f-.5f*cosf(t);
        float x=792+91*smooth(.1f,.91f,phase);
        float h=30-19*smooth(.88f,1,phase)-3*smooth(.12f,0,phase);
        V gold=rgb(0xffae22),iron=rgb(0x20324c);
        m.box({x,36,z},{9,4,25},gold);
        for(float s:{-1.f,1.f})for(float q:{-1.f,1.f}){
            float a=x+s*2,b=z+q*5;
            m.beam({a,36,b},{a,h+2,b},.14f,iron);
            m.box({a,h+2.6f,b},{.75f,.5f,.79f},gold,NEON);
        }
        m.box({x,h+2,z},{5.1f,.72f,13.4f},iron);
        m.box({x,h,z},{4.8f,3.9f,13},rgb(i?0xe45135:0x1a9291));
        for(float s:{-1.f,1.f})m.word({x+s*2.43f,h,z},flat(0,-s),"AOI",1.68f,white);
    }
}
