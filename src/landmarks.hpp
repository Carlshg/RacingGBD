#pragma once

// Keep the procedural forest out of the clearings and sightlines.
static const V wheelHub={77,55,428},beacon=flat(140,1908),inn=flat(-1747,552);
static const V ridgeTurbines[]={flat(1250,-1254),flat(1198,-1208),flat(1155,-1164),
                               flat(1370,-1220),flat(1411,-1291),flat(1464,-1371)};
bool World::reserved(V p)const{
    for(auto q:{beacon,inn,flat(-880,-1851),flat(66,-927),flat(-547,624)})
        if(len2(p-q)<sq(69))return true;
    for(V q:ridgeTurbines)if(len2(p-q)<sq(21))return true;
    return false;
}
void World::landmarks(){
    const V red=rgb(0xf1422d),cream=rgb(0xffefcf),gold=rgb(0xffac37),slate=rgb(0x263957);
    const V teal=rgb(0x138788),wood=rgb(0x692e29);
    // Asahi riverfront. The rim is static, the cabins rotate on level pivots.
    {
        Mesh& m=chunk(wheelHub).base;
        m.box({77,-.7f,428},{113,2.1f,47},slate);
        for(float s:{-1.f,1.f}){
            for(float q:{-1.f,1.f})m.beam({77+28*s,0,428+q*14},wheelHub+flat(0,q*5),1.79f,cream);
            V center=wheelHub+flat(0,s*2.7f);
            for(int i=0;i<48;i++){
                auto point=[&](int j,float r){return center+V{cosf(j*tau/48),sinf(j*tau/48),0}*r;};
                V color=rgb(i/8%3==0?0xff2856:i/8%3==1?0x49f3ff:0xffae24);
                m.beam(point(i,47),point(i+1,47),.61f,color,NEON);
                m.beam(point(i,43),point(i+1,43),.27f,cream);
                m.beam(point(i,i%2?47:43),point(i+1,i%2?43:47),.24f,color,LAMP);
                if(i%2==0)m.beam(center,point(i,43),.15f,cream);
            }
        }
        m.tube(wheelHub-flat(0,7),wheelHub+flat(0,7),5,5,red,16,LAMP);
        m.word(wheelHub+flat(0,7.1f),{1,0,0},"ASAHI",2.3f,white);
        pool(flat(16,417),43,rgb(0xff357d)*.65f);
    }

    // Hikari's lattice observation tower replaces a complete city block.
    {
        V p=flat(100,-100);Mesh& m=chunk(p).base;m.m=at(p);
        for(float x:{-1.f,1.f})for(float z:{-1.f,1.f}){
            V leg=flat(x,z);
            auto joint=[&](int n){return leg*(3.25f+31*sq(1-n/11.f))+up*(12*n);};
            map.block(p+leg*34,9,9);
            for(int i=0;i<11;i++){
                V a=joint(i),b=joint(i+1),c=b;c.x*=-1;
                V d=a;d.z*=-1;
                V color=i==4||i==8||i==10?cream:red;
                m.beam(a,b,1.67f-i*.11f,color,LAMP);
                m.beam(a,c,.45f,color,LAMP);m.beam(b,d,.45f,color,LAMP);
                m.beam(a,d,.71f,color);
            }
            pool(p+leg*34,39,rgb(0xff5735));
            for(int k=0;k<6;k++)tree(p+flat(x*(21+11*k),z*71),5,k%2?1:2);
        }
        for(int i=0;i<2;i++){
            float y=i?120:63,w=i?20:42;
            m.box({0,y,0},{w,10,w},slate);
            m.box({0,y,0},{w+.5f,5,w+.5f},rgb(0xffc767),LAMP);
            for(float s:{-1.f,1.f})m.box({0,y+4.9f*s,0},{w+2,.88f,w+2},cream,NEON);
        }
        for(int i=0;i<6;i++)m.tube({0,131.f+i*8,0},{0,139.f+i*8,0},3.6f-i*.55f,3.05f-i*.55f,i%2?red:cream,8,LAMP);
        m.rock({0,180,0},{1,1,1},red,NEON);
        m.m={};
        for(int i=0;i<4;i++)torii(p+fwd(i*pi/2)*62,i*pi/2,1.71f);
    }
    // Mountain shrine and the cedar-lined approach.
    {
        V p=flat(66,-927);
        Mesh& m=chunk(p).base;m.m=at(ground(p),pi/2);
        map.block(p,21,32);
        m.box({0,0,0},{35,5,21},slate);
        m.box({0,7,0},{29,9,16},wood);
        for(int j=-4;j<=4;j++){
            m.box({j*3.2f,6,8.3f},{2.81f,6,.5f},cream,LAMP);
            m.box({j*3.2f,7,10},{.8f,10,.88f},red);
        }
        for(int i=0;i<6;i++)m.box({0,2.4f-.45f*i,12.f+i},{14,.53f,2},rgb(0xaa999a));
        roof(m,{0,11,0},19,13,6);roof(m,{0,16,0},15,10,5);
        m.m={};
        for(int i=0;i<3;i++)torii(flat(20+i*10,-927),pi/2,1.6f);
        for(float s:{-1.f,1.f})for(int i=0;i<6;i++){
            V a=flat(15+i*8,-927+s*10);tree(a,6.8f,0);pool(a,13,red*.6f);
        }
    }
    // White clamshell telescope on a stone drum, above the switchbacks.
    {
        V p=flat(-880,-1851),a=ground(p);Mesh& m=chunk(p).base;map.block(p,37,37);
        m.tube(a-up*10,a+up*12,22,18,slate,16);
        m.tube(a+up*11,a+up*16,18.3f,18.3f,rgb(0x5bcfe8),16,LAMP);
        m.tube(a+up*16,a+up*18,19.5f,19.5f,cream,16);
        for(int i=0;i<6;i++){
            float t=pi*i/12,u=pi*(i+1)/12;
            m.tube(a+up*(18+sinf(t)*19),a+up*(18+sinf(u)*19),19*cosf(t),19*cosf(u),white,20,MATTE,false);
        }
        V axis=norm({.83f,.64f,.57f}),end=a+up*19+axis*37;
        m.tube(a+up*19,end,6.3f,5.3f,slate,12);
        m.tube(end-axis*5,end,6,6,cream,12);
        m.tube(end,end+axis*.35f,4.7f,4.7f,rgb(0x24b8e4),12,LAMP);
        pool(p+flat(0,22),28,rgb(0x45bafe));
    }
    for(V p:ridgeTurbines){
        if(map.surface(p,true).edge<10)continue;
        Mesh& m=chunk(p).base;
        m.tube(ground(p,-2),ground(p,62),2.6f,1.11f,cream,9);
        m.box(ground(p,62),{3.8f,3.71f,7},white);map.block(p,4,4);
        m.box(ground(p,64),{.6f,.63f,.6f},red,NEON);
        rotors.push_back(ground(p,62)+flat(0,3.91f));
    }

    // Working port at the eastern edge of the bay.
    for(int k=0;k<2;k++){
        V p=flat(1090,656+k*87);
        Mesh& m=chunk(p).base;m.m=at(p);
        for(float s:{-1.f,1.f}){
            float z=s*13;
            for(float t:{-1.f,1.f}){
                m.beam({42*t,0,z},{28*t,39,z},2.1f,red);
                m.box({42*t,2,z},{14,4,5},slate);
                map.block(p+flat(42*t,z),14,5);
            }
            m.box({0,39,z},{153,4,3.8f},red);
            m.box({0,41,z},{152,.41f,4},cream,LAMP);
            m.beam({-21,39,z},{-21,68,z},1.4f,red);
            m.beam({-21,68,z},{-77,39,z},.38f,slate);
            m.beam({-21,68,z},{72,39,z},.38f,slate);
            m.box({-21,68,z},{1.6f,1,1.6f},gold,NEON);
        }
        m.box({11,34,0},{9,7,25},gold);
        for(float z:{-5.f,5.f})m.beam({11,34,z},{11,17,z},.22f,slate);
        m.box({11,16,0},{6,5,14},teal);
        static const u32 paints[]={0xe85537,0x405bc1,0xe5a92a,0x108591,0x6a6774};
        for(int row=0;row<3;row++)for(int col=0;col<6;col++){
            V a=flat(col*24-54,row*7-35);
            map.block(p+a,22,6);
            for(int level=0;level<1+(col*2+row+k)%3;level++){
                V b=a+up*(level*5.2f+2.55f);
                m.box(b,{22,5.1f,6},rgb(paints[(col+2*row+level+k)%5]));
                if(row==2)m.word(b+flat(0,3.08f),{1,0,0},"AOBANE",1.33f,cream);
            }
        }
        m.m={};pool(p+flat(44,0),35,gold);
    }

    // Nagisa lighthouse and round keeper's gallery.
    {
        V a=ground(beacon);Mesh& m=chunk(beacon).base;map.block(beacon,18,18);
        for(int i=0;i<6;i++)m.tube(a+up*(i*8),a+up*(i*8+8),10-i*.85f,9.15f-i*.85f,i%2?red:cream,14);
        m.tube(a+up*48,a+up*50,7,7,slate,14);
        m.tube(a+up*50,a+up*56,4.8f,4.8f,cream,LAMP,12);
        m.tube(a+up*56,a+up*60,6,.42f,red,12);
        for(int j=0;j<12;j++){
            V b=a+fwd(j*tau/12)*4.8f;
            m.beam(b+up*50,b+up*56,.28f,slate);
            V c=a+fwd(j*tau/12)*14;
            m.rock(c,{7,5.2f,7},rgb(0x6e7184));
        }
        pool(beacon,34,gold);
    }
    // Kasumi market winds between the east gate and the castle.
    {
        V p=flat(-1325,1100);map.block(p,66,61);
        Mesh& m=chunk(p).base;m.m=at(p);
        m.box({0,4,0},{66,10,61},rgb(0x70667b));
        for(int i=0;i<4;i++){
            float w=29-i*4,y=9+i*9;
            m.box({0,y+4,0},{w*1.77f,9,w*1.77f},cream);
            for(float s:{-1.f,1.f})for(int j=-3;j<=3;j++){
                m.box({s*w*.89f,y+4,j*w*.229f},{.4f,3,w*.14f},slate);
                m.box({j*w*.229f,y+4,s*w*.89f},{w*.14f,3,.4f},slate);
            }
            roof(m,{0,y+8,0},w,w,7,slate);
            if(i%2==0)for(float s:{-1.f,1.f}){
                m.tri({s*w,y+8,-10},{s*w,y+8,10},{s*w,y+15,0},cream,MATTE,flat(s,0));
                for(float q:{-1.f,1.f})m.beam({s*w,y+8,11*q},{s*w,y+15,0},.6f,slate);
            }
        }
        m.m={};torii(flat(-1229,1100),-pi/2,2.86f);
        for(float s:{-1.f,1.f}){
            for(int i=0;i<6;i++){
                V site=flat(-1220-i*11,1100+s*(17+i%2));
                Mesh& stall=chunk(site).detail;stall.m=at(site,s>0?pi:0);
                map.block(site,8,5);
                V color=i%3==0?red:i%3==1?teal:gold;
                stall.box({0,.91f,0},{8,2,5},wood);
                stall.box({0,4.1f,0},{9,1,6},color,LAMP);
                stall.box({0,3.11f,2.1f},{8.5f,1.42f,.41f},color,LAMP);
                stall.kanji({0,3.08f,2.36f},{1,0,0},i%3==0?U"寿司":i%3==1?U"焼肉":U"ラーメン",1,cream);
                for(float q:{-1.f,1.f})stall.box({q*3.6f,2,2},{.27f,4,.28f},slate);
                stall.m={};pool(site,13,color);
            }
            for(int j=0;j<6;j++)tree(flat(-1224-j*10,1100+s*37),6,2);
        }
        for(int i=0;i<5;i++){
            float x=-1235-i*11;lanterns(flat(x,1084),flat(x,1116),10);
        }
    }
    // Ferry, wheelhouse, funnels and the striped life rings facing the bridge.
    {
        V p=flat(-1463,410);
        Mesh& m=chunk(p).base;m.m=at(p,pi/2);
        m.box({0,-1,0},{82,5,25},slate);
        m.box({0,1.3f,0},{81,1.1f,25.4f},red);
        m.box({0,3.5f,0},{73,3.85f,23},cream);
        m.box({-2,7,0},{48,4,21},cream);
        m.box({-2,9,0},{54,.8f,23},teal);
        for(int i=-5;i<=5;i++)m.box({i*4.f-2,7,10.6f},{3.1f,1.6f,.3f},slate);
        for(float s:{-1.f,1.f}){
            m.tube({s*9,8,0},{s*9,17,0},3.1f,3.1f,red,10);
            m.tube({s*9,16,0},{s*9,18,0},3.23f,3.23f,slate,10);
            m.beam({s*32,5,0},{s*32,15,0},.24f,cream);
            m.beam({s*32,15,0},{0,11,0},.08f,slate);
        }
        m.word({0,3.6f,11.67f},{1,0,0},"ASAHI  FERRY",2.55f,teal);
        m.m={};
    }
    // Tea garden following the contours of the valley.
    for(int i=0;i<16;i++){
        float z=554+i*10;
        if(fabsf(z-624)<18)continue;
        V a=ground(flat(-585,z)),b=ground(flat(-490,z));
        Mesh& m=chunk(a).base;
        m.beam(a,b,2.58f,rgb(i%2?0x518a39:0x74a938));
        m.beam(a+up*1.7f,b+up*1.7f,.78f,rgb(0x95c539));
    }
    building(flat(-542,624),20,19,8,pi/2,1,true);
    torii(flat(-578,624),pi/2,1.7f);
    // Hillside hot spring inn. The steam is drawn only when approaching.
    {
        Mesh& m=chunk(inn).base;m.m=at(ground(inn),pi/2);map.block(inn,31,64);
        for(int i=0;i<3;i++){
            float y=i*6;
            m.box({0,y+2,0},{56,8,29},wood);
            for(int j=-6;j<=6;j++)m.box({j*4.f,y+3,14.6f},{3.6f,3.91f,.38f},cream,LAMP);
            roof(m,{0,y+6,0},32,18,4,slate);
        }
        m.box({20,12,16},{4,20,2},red,LAMP);
        m.kanji({20,12,17.1f},{1,0,0},U"温泉旅館",3.17f,cream,true);
        m.m={};
        for(int i=0;i<3;i++){
            V p=inn+flat(-31,18*i-18);
            m.tube(p-up*.47f,p+up*.84f,9,9,slate,11);
            m.tube(p+up*.85f,p+up*.88f,8,8,teal,11);
            map.block(p,16,16);pool(p,16,teal);
        }
    }
}

void World::movingLandmarks(Mesh& m,V eye,float time,float viewRange){
    if(len2(eye-wheelHub)<sq(viewRange+70))for(int j=0;j<24;j++){
        float a=j*tau/24+time*.082f;
        V p=wheelHub+V{cosf(a),sinf(a),0}*47;
        m.box(p-up*2,{4.48f,3.89f,6},rgb(j%3==0?0xff3564:j%3==1?0x22b4d7:0xff9f2d),LAMP);
        m.box(p-up*1.56f,{4.6f,1.76f,6.11f},rgb(0x333c62));
    }
    for(V a:rotors)if(len2(a-eye)<sq(viewRange+80)){
        m.tube(a,a+flat(0,2.3f),2.34f,.65f,white,8);
        for(int j=0;j<3;j++){
            float angle=j*tau/3+time*.79f+a.x;
            V axis={cosf(angle),sinf(angle),0};
            m.tube(a,a+axis*29,1.65f,.24f,white,4);
            m.tube(a+axis*26,a+axis*29,.51f,.24f,rgb(0xff4345),4);
        }
    }
    if(len2(eye-ground(beacon))<sq(viewRange)){
        V a=ground(beacon,53),dir=fwd(time*1.18f);
        m.tube(a+dir*4.6f,a+dir*5.82f,2.7f,1.87f,rgb(0xffffa4),8,NEON);
    }
}
