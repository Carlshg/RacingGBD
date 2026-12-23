#pragma once
#include "fleet.hpp"
void World::parkingBlock(const Parking& lot){
    auto& ch=chunk(lot.center);
    Mesh& m=ch.base;Mesh& d=ch.detail;
    m.m=d.m=at(lot.center);
    float h=lot.level;
    bool cellar=h<0;
    bool inn=lot.site==Parking::INN,port=lot.site==Parking::PORT,mall=lot.site==Parking::MALL;
    V ink=rgb(inn?0x503131:port?0x23405a:0x273651);
    V trim=rgb(inn?0xff9358:port?0xff762e:mall?0xea6095:0x2dc7cb);
    V concrete=rgb(inn?0xb6a48e:port?0x99a9b5:0xb5bcc4);
    V paint=rgb(0xffbf32),warm=rgb(inn?0xffcc88:0xfff6df),blue=rgb(0x1465c4);
    V nextLevel=rgb(0x49f1cf),exitRoute=rgb(0xffbc28);
    V pillar=rgb(inn?0x93624c:port?0x47657d:0x8c99a8);
    V screen=rgb(inn?0xeed4a6:port?0xb2c9d2:mall?0xf9eae0:0xc2dcdf);
    auto floorColor=[&](int i){return i==1?trim:i==2?rgb(inn?0xeabcd0:0xf6bb45):
                                           rgb(port?0x46c9bd:inn?0x86cd96:0x739ff0);};
    auto block=[&](float x,float z,float w,float depth,int deck=0){
        map.block(lot.center+flat(x,z),w,depth,deck);
    };
    auto slab=[&](float x,float y,float z,float w,float depth,V c,int kind=CONCRETE){
        m.box({x,y-.22f,z},{w,.44f,depth},c,kind);
    };
    auto arrow=[&](V p,V dir,V color,float size){
        V side=cross(dir,up);
        for(float s:{-1.f,1.f})
            m.quad(p+dir*size,p+side*(s*size),p+side*(s*size)-dir*(size*.42f),p+dir*(size*.58f),color,LAMP,up);
    };
    // Build six closed faces with vertical ends. Horizontal floor rails
    // are split at the same stations as the ramp, including in basements.
    auto wall=[&](V a,V b,float w,float y0,float y1,V color,int mat=MATTE){
        V side=flat(w*.5f,0),u=a+up*y0,v=b+up*y1;
        m.quad(a-side,b-side,v-side,u-side,color,mat,flat(-1,0));
        m.quad(a+side,u+side,v+side,b+side,color,mat,flat(1,0));
        m.quad(u-side,v-side,v+side,u+side,color,mat,up);
        m.quad(a-side,a+side,b+side,b-side,color,mat,-up);
        m.quad(a-side,u-side,u+side,a+side,color,mat);
        m.quad(b-side,b+side,v+side,v-side,color,mat);
    };
    auto guard=[&](V a,V b,V color){
        wall(a-up*.32f,b-up*.32f,.64f,1.72f,1.72f,ink);
        wall(a+up*.91f,b+up*.91f,.72f,.28f,.28f,color,LAMP);
        wall(a+up*1.4f,b+up*1.4f,.73f,.12f,.12f,concrete);
        for(int i=1;i<10;i++){
            V pt=mix(a,b,i*.1f);
            m.box(pt+up*.47f,{.69f,.64f,.18f},concrete);
            m.box(pt+up*.69f,{.71f,.16f,.19f},warm,LAMP);
        }
    };
    // Two separate openings through the apron and the basement ceiling.
    // The west driveway continues in a straight line from the exit ramps.
    constexpr float out=Parking::exitX;
    slab(0,0,-28,177,120,concrete);
    slab(49.25f,0,60,78.5f,56,concrete);
    slab(-32,0,60,44,56,concrete);
    slab(-81.25f,0,60,14.5f,56,concrete);
    auto ramp=[&](float x,float z,float off=0){
        return V{x,lot.rise(lot.center+flat(x,z))+off,z};
    };
    for(float x:{0.f,out}){
        bool leaving=x==out;
        V color=leaving?exitRoute:nextLevel;
        slab(x,0,89,20,6,concrete);
        m.quad(ramp(x-10,86),ramp(x+10,86),ramp(x+10,32),ramp(x-10,32),
               rgb(0x45495e),CONCRETE,norm({0,1,h/54}));
        for(float s:{-1.f,1.f}){
            block(x+10.3f*s,59,.6f,54);
            V a=ramp(x+10.27f*s,32),b=ramp(x+10.27f*s,86);
            if(cellar){
                wall(a-up*.47f,b-up*.47f,.6f,.68f-h,.68f,concrete);
                m.box({x+10.68f*s,-4,59},{.36f,8,54},concrete);
            }else wall({a.x,-.4f,a.z},{b.x,-.4f,b.z},.6f,h+.4f,.4f,concrete);
            guard(a,b,color);
            m.beam(ramp(x+9*s,32,.065f),ramp(x+9*s,86,.065f),.11f,paint);
            for(int j=0;j<6;j++){
                float z=37+j*8;
                m.beam(ramp(x+s*2.7f,z,.08f),ramp(x,z+(leaving?2:-2),.08f),.24f,color,LAMP);
            }
            // Keep the posts and lamps out of both driving lanes.
            float post=x+s*10.5f;
            m.box({post,3.56f,82},{.76f,7.13f,.89f},ink);block(post,82,.76f,.89f);
            for(int i=0;i<5;i++)d.box({post,.56f+i*.55f,82.48f},{.79f,.24f,.08f},paint);
            pool(lot.center+flat(x+7*s,82),15,warm*.6f);
            m.box({x+s*5,5.84f,82},{2.1f,.14f,.38f},warm,NEON);
            emitters.push_back({m.m({x+s*5,5.73f,82}),warm,1.76f});
        }
        m.box({x,6.84f,82},{22,1.84f,1.22f},ink);
        m.box({x,7.82f,82},{22.4f,.19f,1.52f},color,LAMP);
        arrow({x,.11f,88},flat(0,leaving?1:-1),color,2);
    }
    m.word({out,6.84f,81.35f},{-1,0,0},"EXIT    /    SLOW",1.14f,exitRoute);
    m.word({out,6.84f,82.65f},{1,0,0},"EXIT ONLY    /    IN    >>",1.12f,white);
    for(float s:{-1.f,1.f}){
        // No-entry roundels on the street face of the return gate.
        V a={out+s*9.36f,6.84f,82.65f};
        m.tube(a,a+flat(0,.1f),.82f,.82f,rgb(0xf02148),16,LAMP);
        m.box(a+flat(0,.13f),{1.14f,.28f,.05f},white,LAMP);
        // A street-scale parking sign, visible from both approaches.
        V post={s*13.4f,0,81};
        m.box(post+up*4.3f,{.46f,8.6f,.46f},ink);block(post.x,post.z,.46f,.46f);
        m.box(post+up*7.9f,{.81f,4.78f,4.1f},screen);
        m.box(post+up*7.9f,{.89f,4.51f,3.87f},blue,LAMP);
        for(float q:{-1.f,1.f}){
            m.word(post+V{q*.46f,8.46f,0},{0,0,-q},"P",2.4f,white);
            m.word(post+V{q*.46f,6.32f,0},{0,0,-q},cellar?"B1 - B3":"P1 - P3",.6f,white);
        }
        for(int j=0;j<3;j++){
            float z=43+14*j;
            m.box({s*14,.58f,z},{6,1.18f,9},concrete);block(s*14,z,6,9);
            for(float q:{-1.f,1.f})d.rock({s*14,1.43f,z+q*1.6f},{2.7f,1.42f,2.4f},rgb(0x409466),MATTE,6);
        }
    }
    m.box({-8.99f,6.84f,82.65f},{1.68f,1.68f,.13f},blue,LAMP);
    m.word({-8.99f,6.84f,82.75f},{1,0,0},"P",1.24f,white);
    m.word({-.14f,6.84f,82.65f},{1,0,0},lot.name,1.04f,warm);
    m.kanji({8.55f,6.84f,82.65f},{1,0,0},U"入口",.84f,rgb(0xb9ffd1));
    m.word({0,6.84f,81.35f},{-1,0,0},"ENTRY ONLY    /    EXIT   >>",1.05f,nextLevel);
    if(inn)roof(m,{0,7.85f,82},11.93f,2.2f,1.15f);
    if(port)for(int k=0;k<8;k++)
        m.beam({k*2.7f-10.8f,7.94f,82},{k*2.7f-8.1f,9.24f,82},.14f,trim);
    if(port)m.box({0,9.26f,82},{22.f,.22f,.33f},trim);
    d.box({47,.035f,86.8f},{68,.05f,1.65f},screen,CONCRETE);
    d.box({-32,.035f,86.8f},{38,.05f,1.65f},screen,CONCRETE);
    // Street facades above the basements and open-sided structures above ground.
    if(cellar){
        float tower=inn?23:57;
        V wall=rgb(inn?0xb8764e:0x5473a6);
        m.box({0,tower*.5f,-20},{127,tower,89},wall,inn?MATTE:OFFICES);
        if(inn){
            // Warm shoji screens and tiled eaves above the bath house.
            for(int j=0;j<3;j++)for(int k=-8;k<=8;k++){
                float x=k*7.32f,y=9.4f+j*5.4f;
                d.box({x,y,24.6f},{6.58f,2.75f,.39f},ink);
                d.box({x,y,24.85f},{6.12f,2.44f,.14f},k%3?warm:screen,LAMP);
                for(int l=-2;l<=2;l++)d.box({x+l*1.04f,y,24.97f},{.105f,2.47f,.15f},ink);
            }
            roof(m,{0,23.1f,-20},69,49,6.3f);
        }
        for(int k=0;k<(inn?4:9);k++){
            float y=6.2f+k*5.4f;
            m.box({0,y,-20},{130,.62f,92},ink);
            if(inn)roof(m,{0,y,-20},68,49,2.4f);
            else m.box({0,y+.42f,26},{130,.32f,.42f},k%2?white:trim,LAMP);
        }
        for(int k=-5;k<=5;k++){
            m.box({k*11.f,3,24.7f},{10.4f,5.6f,.35f},rgb(0x1b435e),GLASS);
            m.box({k*11.f,3,25.1f},{.18f,5.6f,.3f},trim,LAMP);
        }
        if(!inn){
            m.box({0,69,-25},{82,26,67},rgb(0x375681),OFFICES);
            m.box({0,82,-25},{83,1.7f,68},trim,LAMP);
        }
        m.box({0,12,29},{34,5.4f,1.1f},ink);
        m.kanji({0,12.76f,29.62f},{1,0,0},inn?U"松風温泉旅館":U"光百貨店",2.24f,warm);
        m.word({0,10.38f,29.62f},{1,0,0},inn?"KASUMI    /    RYOKAN":"HIKARI    /    DEPARTMENT STORE",.92f,white);
        for(float s:{-1.f,1.f}){
            m.box({s*50,inn?11.f:21.f,29},{4.8f,inn?19.f:40.f,1.33f},inn?ink:trim,LAMP);
            m.kanji({s*50,inn?11.f:21.f,29.74f},{1,0,0},inn?U"温泉旅館":U"光百貨店",3.17f,white,true);
        }
        // The shop frontage only blocks street-level access.
        block(0,-20,127,89,-1);
    }else{
        m.box({0,3.84f,-21},{148,7.67f,106},pillar);
        m.box({0,20.56f,32.36f},{21.67f,6.36f,.56f},ink);
        m.kanji({0,21.31f,32.73f},{1,0,0},port?U"青葉港":U"光中央区",2.32f,screen);
        m.word({0,18.76f,32.73f},{1,0,0},port?"EAST   PIER":"CENTRAL   DISTRICT",.87f,trim);
        for(float s:{-1.f,1.f}){
            // Glazed street floor and ventilated screens around the decks.
            for(int j=-4;j<=4;j++){
                float z=-21+j*11.58f;
                m.box({s*74.2f,3.9f,z},{.5f,6.3f,10.9f},ink,GLASS);
                d.box({s*74.49f,3.35f,z},{.14f,4.9f,.24f},concrete);
            }
            for(int j=0;j<5;j++){
                float x=(17+j*12)*s;
                m.box({x,3.63f,32.22f},{11.5f,6.54f,.56f},ink,GLASS);
                d.box({x,3.47f,32.55f},{.21f,6.3f,.21f},concrete);
            }
            for(int j=0;j<2;j++){
                float y=12.9f+j*8;
                for(int k=0;k<9;k++){
                    float x=s*(14.7f+7*k);
                    if(!j&&x<-50)continue; // open the first deck onto the exit
                    if(port){
                        d.beam({x-3.54f,y-3.4f,32.7f},{x+3.54f,y+2.86f,32.7f},.23f,trim);
                        d.beam({x+3.54f,y-3.4f,32.7f},{x-3.54f,y+2.86f,32.7f},.23f,trim);
                    }else for(int r=-2;r<=2;r++)
                        d.box({x+r*1.37f,y-.33f,32.7f},{.49f,6.59f,1.13f},r?screen:pillar);
                }
                for(int k=0;k<9;k++){
                    float z=-69+k*12;
                    m.box({s*74.3f,y-.56f,z},{.85f,7.08f,1.25f},pillar);
                    if(port)d.beam({s*74.7f,y-3.5f,z},{s*74.7f,y+2.6f,z+9},.21f,trim);
                }
            }
            // Stair cores rise beside the car park, outside the ramp volume.
            V core={s*78.f,0,-48};
            m.box(core+up*14.75f,{7,29.5f,15},pillar,OFFICES);
            m.box(core+up*29.57f,{7.6f,.52f,15.54f},trim,LAMP);
            block(core.x,core.z,7,15);
            for(int j=0;j<6;j++)d.box(core+up*(3+j*4.23f),{7.3f,.27f,15.3f},screen);
        }
    }
    // A smaller parade of shops fits between the south gate and the exit.
    for(float side:{-1.f,1.f}){
        bool small=side<0;
        float x=small?-35.f:47.f,w=small?30.f:46.f;
        V wall=inn?rgb(0xffdbac):port?rgb(0x87a9bd):screen;
        float high=inn?7.2f:port?8.f:mall?11.7f:9.6f;
        m.box({x,high*.5f,55},{w,high,31},wall,inn||port?MATTE:OFFICES);
        block(x,55,w,31);
        if(inn){
            roof(m,{x,high,55},w*.5f+1.65f,17.1f,3.54f);
            for(int i=small?-3:-5;i<=(small?3:5);i++)d.box({x+i*4.13f,5.86f,70.6f},{3.74f,1.1f,.26f},ink);
        }else{
            m.box({x,high,55},{w+.8f,.55f,31.61f},pillar);
            m.box({x,high+1.12f,51},{24,2.1f,15},wall);
            for(int j=0;j<(small?3:4);j++)m.box({x+(small?-9:-14)+j*9,high+.48f,64},{4,1.4f,2.56f},concrete);
            if(port)for(int j=small?-4:-7;j<=(small?4:7);j++)
                d.box({x+j*2.99f,high*.48f,70.61f},{.35f,high,.36f},pillar);
            else for(int j=0;j<3;j++)
                m.box({x,high-j*.7f,70.94f},{w+.7f,.28f,.61f},j==2?trim:pillar,j==2?LAMP:MATTE);
        }
        // Shop canopies shelter the forecourt without crossing a driving lane.
        for(int i=small?0:-1;i<=1;i++){
            int id=inn?(i<0?0:i?11:2):port?(i<0?4:i?2:3):mall?(i<0?5:i?9:6):(i<0?8:i?4:7);
            float front=x+15*i-(small?7.5f:0);
            Basis saved=d.m;
            d.m=at(lot.center+flat(front,55));
            shopfront(d,14.6f,high,15.54f,id,inn);
            d.m=saved;
        }
        if(port){
            m.box({x,6.43f,71.45f},{small?29.f:32.f,2.28f,.64f},ink);
            m.word({x,6.46f,71.83f},{1,0,0},side<0?"AOBANE   /   FRESH FISH":"EAST PIER   /   MOTORS",1.24f,warm);
        }
        int bays=small?2:3;
        for(int j=-bays;j<=bays;j++){
            float xx=x+j*6.6f;
            d.box({xx,.061f,78.6f},{.115f,.047f,7.77f},warm,STRIPE);
            if(j<bays)d.box({xx+3.3f,.103f,75.2f},{2.64f,.21f,.31f},concrete);
        }
        if(inn)for(int k=small?-3:-5;k<=(small?3:5);k++){
            V a={x+k*4.04f,4.12f,72.3f};
            m.tube(a-up*.77f,a+up*.35f,.48f,.47f,k%2?trim:warm,8,LAMP);
            d.box(a-up*.81f,{.6f,.14f,.6f},ink);
            d.box(a+up*.39f,{.58f,.16f,.58f},ink);
        }
    }
    // Preserve the rest of the island's deterministic vegetation sequence.
    RNG outside=rng;
    rng.s=94111+lot.site;
    m.m=d.m={};
    for(float s:{-1.f,1.f}){
        for(int k=0;k<4;k++){
            V p=lot.center+flat(s>0?23+17*k:k==3?-82:-22-12*k,84.4f);
            tree(p,4.3f+.3f*(k%3),inn?3:port?0:1);
        }
        for(int k=0;k<3;k++)tree(lot.center+flat(s*14,43+14*k),4.8f,inn?0:port?1:3);
        vending(lot.center+flat(s>0?71.8f:-78.f,71),0);
    }
    rng=outside;
    m.m=d.m=at(lot.center);
    // Shared walls prevent entry through the sides at street level.
    block(0,-74,149,1);
    block(42,32,64,1);
    block(-32,32,44,1);
    for(float side:{-1.f,1.f}){
        block(74*side,-21,1,106);
        block(54*side,-21,.64f,58);
        bool returning=side<0;
        float x=side*Parking::lane;
        V color=returning?exitRoute:nextLevel;
        // On each side, stack both sloping roadways with a full storey
        // of clearance. Their arrows face in opposite directions.
        for(int link=1;link<3;link++){
            auto atRamp=[&](float dx,float t,float off=0){
                V p=flat(x+dx,Parking::nearEnd-Parking::run*t);
                p.y=lot.rise(lot.center+p,link,link)+off;
                return p;
            };
            V normal=norm({0,1,h/Parking::run});
            m.quad(atRamp(-10,0),atRamp(10,0),atRamp(10,1),atRamp(-10,1),rgb(0x434a61),CONCRETE,normal);
            m.quad(atRamp(-10,1,-.28f),atRamp(10,1,-.28f),atRamp(10,0,-.28f),atRamp(-10,0,-.28f),pillar,CONCRETE,-normal);
            for(float q:{-1.f,1.f}){
                guard(atRamp(q*9.78f,0),atRamp(q*9.78f,1),color);
                m.beam(atRamp(9*q,0,.1f),atRamp(9*q,1,.1f),.21f,paint,LAMP);
                for(int j=1;j<=7;j++){
                    float t=j/8.f;
                    m.beam(atRamp(2.9f*q,t,.08f),atRamp(0,t+side*.035f,.08f),.28f,color,LAMP);
                }
            }
        }
        // Only the two blind ends get a physical stop. Either slope can
        // still be reversed on without changing floors or snapping the car.
        for(int floor=1;floor<=3;floor++)for(float face:{-1.f,1.f}){
            float z=face>0?Parking::nearEnd:Parking::farEnd;
            bool open=face>0?floor<3:floor>1;
            bool approach=face==side;
            V sign={x,h*floor+5.88f,z};
            if(!open){
                m.box({x,h*floor+.94f,z},{19.9f,1.88f,.59f},ink);
                m.box({x,h*floor+1.66f,z},{20,.34f,.68f},rgb(0xff3458),LAMP);
                m.word({x,h*floor+.79f,z+face*.34f},{face,0,0},"NO ENTRY",.91f,white);
                block(x,z,20,.59f,floor);
                continue;
            }
            // Carry each sign on the ramp walls, including on the open roof.
            for(float edge:{54.f,73.18f}){
                float post=side*edge;
                m.box({post,h*floor+3.46f,z},{.7f,6.92f,.65f},ink);
                m.box({post,h*floor+4.62f,z},{.76f,.42f,.72f},color,LAMP);
            }
            m.box(sign,{19.9f,1.86f,.45f},ink);
            m.box(sign+up*1.03f,{20,.19f,.5f},color,LAMP);
            string label="NO ENTRY";
            if(approach)
                label=(returning?"EXIT   /   ":"RAMP   /   ")+lot.floorName(floor+(returning?-1:1));
            m.word(sign+flat(0,face*.27f),{face,0,0},label,1.11f,approach?color:rgb(0xff6376));
            if(!approach){
                string turn=returning?(floor==1?"STREET":"<<   EXIT"):(floor==3?"<<   EXIT":"<<   NEXT");
                m.word(sign-flat(0,face*.27f),{-face,0,0},lot.floorName(floor)+"   /   "+turn,
                       1.11f,returning||floor==3?exitRoute:nextLevel);
            }
        }
    }
    for(int floor=1;floor<=3;floor++){
        float y=h*floor;
        bool roofDeck=!cellar&&floor==3;
        V hue=floorColor(floor);
        V pavement=rgb(roofDeck?0x757b89:inn?0x766663:port?0x536670:0x505973);
        string name=lot.floorName(floor);
        slab(0,y,-21,108,106,pavement,CONCRETE);
        // Only the lowest physical floor has a slab under the ramps.
        bool lowest=cellar?floor==3:floor==1;
        for(float x:{out,Parking::lane}){
            slab(x,y,20,20,24,pavement,CONCRETE);
            slab(x,y,-62,20,24,pavement,CONCRETE);
            if(lowest)slab(x,y,-21,20,Parking::run,pavement,CONCRETE);
        }
        auto rail=[&](V p,float w,float depth){
            float tall=cellar?8:1.55f;
            m.box(p+up*(tall*.5f),{w,tall,depth},cellar?pillar:concrete);
            m.box(p+up*1.21f,{w+.1f,.42f,depth+.1f},hue,LAMP);
        };
        rail({0,y,-74},149,1);
        if(floor>1){
            rail({0,y,32},147,1);
            for(float x:{0.f,out})block(x,32,20,1,floor);
        }else{
            rail({41.75f,y,32},63.5f,1);
            rail({-32,y,32},44,1);
        }
        for(float s:{-1.f,1.f}){
            if(!lowest){
                rail({74*s,y,-62},1,24);
                rail({74*s,y,20},1,24);
                if(cellar)m.box({74.3f*s,y+4,-21},{.56f,8,58},rgb(0x596987));
            }else rail({74*s,y,-21},1,106);
            if(!roofDeck)m.box({54*s,y+3.83f,-21},{.64f,7.66f,58},ink);
            m.box({54*s,y+1,-21},{.77f,2,58},ink);
            m.box({54*s,y+1.48f,-21},{.87f,.49f,58},hue,LAMP);
            for(float z:{-72.f,-50.f,-22.f,8.f,30.f}){
                float post=roofDeck?1.66f:8.02f;
                m.box({s*73.18f,y+post*.5f,z},{1.09f,post,1.16f},ink);
                m.box({s*73.18f,y+(roofDeck?1.5f:3.6f),z},{1.18f,roofDeck?.32f:2.4f,1.27f},hue,LAMP);
                block(s*73.18f,z,1.09f,1.16f,floor);
            }
        }
        // Cut the long retaining walls into distinct sections. The local
        // district name and architectural palette continue inside each deck.
        for(float side:{-1.f,1.f}){
            float x=side*53.47f;
            if(!roofDeck){
                for(int j=-3;j<=3;j++){
                    float z=-21+j*8;
                    d.box({x,y+3.73f,z},{.22f,7.4f,.42f},pillar);
                    if(port)d.beam({x-side*.11f,y+.72f,z-3.6f},{x-side*.11f,y+7.13f,z+3.6f},.12f,trim);
                    if(inn)for(int i=-2;i<=2;i++)
                        d.box({x,y+3.75f,z+1.23f*i},{.31f,6.6f,.17f},rgb(0xba8667));
                }
                V sign={x-side*.31f,y+4.4f,-21};
                d.box(sign,{.31f,3.1f,24},ink);
                d.kanji(sign-flat(.18f*side,0),flat(0,side),
                        inn?U"松風温泉旅館":port?U"青葉港":mall?U"光百貨店":U"光中央区",1.9f,hue);
            }
            // A district mural above the bays also gives the driver a
            // landmark to recognise when returning down a ramp.
            if(cellar&&floor>1){
                V sign={side*31,y+4.62f,31.29f};
                d.box(sign,{31,4.87f,.27f},ink);
                auto face=[&](float x,float v,float off=0.f){return sign+V{x,v,-.18f-off};};
                if(inn){
                    d.tube(face(-6.9f,.26f),face(-6.9f,.26f,.052f),1.6f,1.6f,trim,16,LAMP);
                    for(int i=-1;i<=1;i++){
                        float x=i*7.f,top=i?.08f:1.9f,off=i?.09f:.15f;
                        d.tri(face(x-7.9f,-2.16f,off),face(x,top,off),
                              face(x+7.9f,-2.16f,off),i?pillar:concrete,MATTE,flat(0,-1));
                    }
                    d.tri(face(-2.04f,.86f,.18f),face(0,1.91f,.18f),face(2.04f,.86f,.18f),warm,LAMP);
                }else{
                    for(int j=-2;j<=2;j++){
                        V bud=face(j*5.6f,sinf(j*3.4f)*.7f);
                        for(int k=0;k<5;k++){
                            float a=tau*k/5;
                            V tip=bud+V{cosf(a),sinf(a),0}*.98f;
                            V leaf={-sinf(a)*.59f,cosf(a)*.59f,0};
                            d.quad(bud,tip+leaf,tip+(tip-bud)*.58f,tip-leaf,k%2?trim:screen,LAMP);
                        }
                    }
                }
            }
            // Pedestrian route toward the lift and number stencils along the bays.
            for(int j=0;j<11;j++)d.box({side*9.3f,y+.052f,-60+j*5.4f},{.27f,.044f,3.65f},hue,STRIPE);
            for(int j=0;j<7;j++)d.box({side*(12.4f+1.36f*j),y+.061f,-56.f},{.64f,.05f,2.9f},warm,STRIPE);
        }
        // Keep the central spine and two turning aisles clear all the way across.
        for(float side:{-1.f,1.f}){
            for(float z:{-42.f,0.f}){
                for(int k=0;k<4;k++){
                    float x=side*(13+12*k);
                    m.box({x,y+3.77f,z},{1.4f,7.55f,1.4f},pillar);
                    block(x,z,1.4f,1.4f,floor);
                    for(int j=0;j<4;j++)d.box({x,y+.39f+.42f*j,z},{1.46f,.18f,1.46f},paint);
                    m.box({x,y+3.21f,z},{1.49f,1.54f,1.49f},hue,LAMP);
                    for(float q:{-1.f,1.f})d.word({x,y+3.21f,z+q*.785f},{q,0,0},name,.69f,ink);
                    if(k<3){
                        V top={x+side*6,y+7.25f,z};
                        m.box(top,{12.1f,.54f,.97f},ink);
                        m.box(top-up*.33f,{9,.14f,.56f},warm,NEON);
                        emitters.push_back({m.m(top-up*.64f),warm,1.88f});
                        if(floor==1)pool(lot.center+flat(top.x,z),12,warm*.72f,.22f);
                    }
                }
                // Only the markings and chargers are static. Game owns the cars.
                for(int j=0;j<=9;j++){
                    float x=(13+j*4)*side;
                    d.box({x,y+.047f,z-4.1f},{.13f,.043f,7.88f},warm,STRIPE);
                    if(j==9)continue;
                    x+=side*2;
                    if(!roofDeck){
                        V a={x,y+6.46f,z+.73f};
                        d.box(a,{2.27f,.78f,.15f},ink);
                        d.word(a+flat(0,.1f),{1,0,0},fmt("%c%02d",side<0?'A':'B',j+1+(z==0?0:9)),.46f,warm);
                        d.box(a+up*.43f,{2.2f,.11f,.17f},hue,LAMP);
                        for(float q:{-.83f,.83f})d.box(a+V{q,.84f,0},{.057f,.9f,.057f},concrete);
                    }
                    if(j<2&&z==0){
                        d.box({x,y+.041f,z-4.1f},{3.74f,.042f,7.66f},rgb(0x218d82),STRIPE);
                        d.word({x,y+1.44f,z+.47f},{1,0,0},"EV",.45f,white);
                        m.box({x,y+1.16f,z},{1.1f,2.34f,.81f},ink);
                        d.box({x,y+1.98f,z+.43f},{.83f,.32f,.09f},hue,NEON);
                        block(x,z,1.1f,.81f,floor);
                    }
                }
                if(roofDeck){
                    V canopy={side*31,y+7.66f,z-2.4f};
                    m.box(canopy,{40,.28f,11.67f},port?pillar:rgb(0x284474));
                    m.box(canopy+flat(0,5.87f),{40.25f,.46f,.29f},trim);
                    for(int k=-4;k<=4;k++){
                        d.box(canopy+V{k*4.33f,.175f,0},{4.24f,.06f,11.4f},rgb(0x253d64),GLASS);
                        d.box(canopy+V{k*4.33f,-.27f,0},{.31f,.29f,11.4f},ink);
                    }
                }
            }
            // Recess the lifts and vending machines so a bus swinging
            // wide off the ramp has room to straighten in the rear aisle.
            float x=side*34;
            V a={x,y,-68};
            m.box(a+V{0,3.73f,-2.75f},{23,7.46f,5.5f},ink);
            block(x,a.z-2.75f,23,5.5f,floor);
            m.box(a+V{0,6.51f,.1f},{23.2f,.42f,.31f},hue,LAMP);
            m.word(a+V{0,5.21f,.06f},{1,0,0},side<0?"LIFTS    /    "+name:"PAY HERE    /    "+name,1.1f,white);
            for(float q:{-1.f,1.f}){
                d.box(a+V{q*2.7f,1.94f,.18f},{4.39f,3.83f,.21f},concrete);
                d.box(a+V{q*2.7f,1.94f,.31f},{.065f,3.86f,.1f},ink);
                d.box(a+V{q*6.37f,1.65f,.27f},{.27f,.56f,.31f},trim,NEON);
            }
            if(side>0)for(int j=0;j<3;j++){
                V machine=a+flat(6.6f+j*1.86f,.8f);
                d.box(machine+up*1.47f,{1.68f,3,1.4f},j==1?blue:rgb(0xd23442));
                d.box(machine+V{0,2.03f,.74f},{1.36f,1.19f,.11f},warm,LAMP);
                d.box(machine+V{0,.6f,.74f},{1.06f,.31f,.11f},ink);
                block(machine.x,machine.z,1.68f,1.4f,floor);
            }
            for(int j=0;j<7;j++){
                float xx=side*(11+j*1.16f);
                d.beam({xx,y+.08f,-72},{xx+side*2.2f,y+.08f,-66},.16f,paint,STRIPE);
            }
        }
        // Large route boards, visible from the entrance and both turning aprons.
        auto board=[&](float x,float z,float face,string label,V color){
            V a={x,y+5.88f,z};
            m.box(a,{22,2.1f,.42f},ink);
            for(float q:{-1.f,1.f}){
                m.box(a+flat(q*10.91f,0)-up*2.93f,{.24f,6,.25f},ink);
                block(x+q*10.91f,z,.24f,.25f,floor);
            }
            m.word(a+flat(0,face*.25f),{face,0,0},label,1.22f,color);
        };
        string next=floor<3?"RAMP   "+lot.floorName(floor+1):"";
        board(0,6,1,floor==1?name+"    /    "+next+"    >>":"EXIT   /   FAR AISLE",floor==1?nextLevel:exitRoute);
        string frontSign=floor==1?"<<    "+next+"    /    EXIT    >>":
                         floor==2?"<<    "+next:"EXIT   /   FAR AISLE";
        m.word({0,y+5.88f,5.75f},{-1,0,0},frontSign,1.14f,floor==2?nextLevel:exitRoute);
        board(0,-71,1,floor>1?"<<    EXIT    /    "+lot.floorName(floor-1):string(lot.name)+"   /   "+name,
              floor>1?exitRoute:hue);
        if(floor==1){
            for(float q:{-1.f,1.f})m.box({out+q*7,y+7.41f,31},{.23f,.92f,.23f},ink);
            m.box({out,y+5.88f,31},{19.9f,2.1f,.42f},ink);
            m.box({out,y+7,31},{20,.2f,.5f},exitRoute,LAMP);
            m.word({out,y+5.88f,30.75f},{-1,0,0},"EXIT    /    STREET",1.24f,exitRoute);
            arrow({out,y+.09f,22},flat(0,1),exitRoute,2);
        }
        // On the middle floor, turn left into the central aisle to
        // continue the same route. A straight crossing switches routes.
        if(floor==2){
            for(float side:{-1.f,1.f}){
                V a={side*11,y+5.88f,side>0?-58.f:20.f};
                V color=side>0?nextLevel:exitRoute;
                m.box(a,{.42f,2.1f,13},ink);
                for(float s:{-1.f,1.f})m.box(a+V{0,1.55f,s*5.5f},{.16f,1.1f,.16f},ink);
                m.word(a+flat(side*.26f,0),flat(0,-side),side>0?"<<   "+next:"<<   EXIT   "+lot.floorName(1),1.01f,color);
                for(float z:{-43.f,-26.f,-9.f,4.f})
                    arrow({4*side,y+.09f,z},flat(0,side),color,1.7f);
            }
            for(float x:{-50.f,-34.f,-18.f})arrow({x,y+.09f,20},flat(1,0),exitRoute,1.8f);
            arrow({-7,y+.09f,16},norm(flat(1,-1)),exitRoute,1.7f);
            arrow({7,y+.09f,-55},norm(flat(-1,1)),nextLevel,1.7f);
        }
        if(floor<3){
            for(float x:{15.f,32.f,49.f})arrow({x,y+.09f,19},flat(1,0),nextLevel,1.8f);
            arrow({61,y+.09f,15},norm(flat(1,-1)),nextLevel,1.85f);
            arrow({7,y+.09f,floor==1?21.f:15.f},norm(flat(1,floor==1?-1:1)),nextLevel,1.7f);
        }
        if(floor>1){
            for(float x:{-50.f,-32.f,-8.f,8.f,32.f,50.f}){
                if(floor==2&&x==8)continue;
                arrow({x,y+.106f,-58},flat(-1,0),floor==2&&x>0?nextLevel:exitRoute,1.8f);
            }
            arrow({61,y+.09f,-55},norm(flat(-1,-1)),floor==2?nextLevel:exitRoute,1.85f);
            arrow({-61,y+.09f,-55},norm(flat(-1,1)),exitRoute,1.85f);
        }else for(float x:{-16.f,-32.f,-48.f})
            arrow({x,y+.09f,19},flat(-1,0),exitRoute,1.8f);
        if(!roofDeck)for(int j=-3;j<=3;j++){
            float x=15*j;
            m.box({x,y+7.26f,-22},{14,.58f,.89f},ink);
            m.box({x,y+6.91f,-22},{12,.15f,.84f},warm,NEON);
            if(floor==1)pool(lot.center+flat(x,-22),16,rgb(0x86d8e7));
            emitters.push_back({m.m({x,y+6.7f,-22}),warm,2.3f});
        }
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
            m.quad(pt(-7,z,-.05f),pt(7,z,-.05f),pt(7,z1,-.05f),pt(-7,z1,-.05f),rgb(j%2?0xa48973:0xb09679),GRAVEL,up);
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
