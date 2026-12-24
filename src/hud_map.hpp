#pragma once
// Shared cartography for the navigation display and interactive island atlas.
V markerColor(int id)const{
    if(id<0||id==waypointId)return white;
    if(id<stampFirst)return mint;
    if(id<parkFirst)return gold;
    if(id<stuntFirst)return parking[id-parkFirst].level>0?rgb(0x71c8ff):rgb(0xb69bff);
    return id<raceFirst?rgb(0xff924c):pink;
}
void symbol(V p,int id,float r,bool complete=false){
    V color=markerColor(id);
    circle(p,r+2.2f,ink,1,18);circle(p,r,color,1,18);
    float s=r/12;
    if(id>=raceFirst){
        for(int i:{-1,1}){
            V a=p+xy(i*3.2f-2,-5)*s;
            line(a,a+xy(4,5)*s,2.38f*s,white);line(a+xy(4,5)*s,a+xy(0,10)*s,2.38f*s,white);
        }
    }else if(id>=stuntFirst){
        m.tri(p+xy(-6,4)*s,p+xy(5,4)*s,p+xy(5,-4)*s,ink);
        line(p+xy(-6,1)*s,p+xy(5,-7)*s,1.66f*s,ink);
    }else if(id>=parkFirst){
        text(p.x-2*s,p.y-6*s,"P",12*s,ink,1,.5f);
        arrow(p+xy(5,0)*s,parking[id-parkFirst].level>0?0:pi,.34f*s,ink);
    }else if(id>=stampFirst){
        for(int i=0;i<5;i++){
            float a=i*tau/5;
            circle(p+xy(sinf(a),-cosf(a))*(4.4f*s),3.12f*s,ink,1,6);
        }
        circle(p,1.73f*s,color,1,7);
    }else text(p.x,p.y-6*s,"G",12*s,ink,1,.5f);
    if(complete){
        V a=p+xy(.74f,-.74f)*r;
        circle(a,6.6f,ink,1,10);
        line(a+xy(-3,0),a+xy(-1,2),1.7f,mint);line(a+xy(-1,2),a+xy(3,-2),1.7f,mint);
    }
}
// Keep the plan north-up like the island map. Each floor has different
// connections. In particular, both routes loop on the middle floor.
void parkingPlan(const Game& g,const Parking& lot){
    auto& car=g.car;
    int floor=car.deck;
    float bottom=g.user.car>=TAXI?719:768;
    float top=bottom-(floor==1?232:177);
    auto at=[&](float x,float z){return xy(140+1.18f*x,top+99+1.14f*z);};
    box(32,top,216,bottom-top,navy,.95f);
    box(32,top,216,3,amber);
    V a=at(-74,lot.back),b=at(74,lot.front);
    box(a.x,a.y,b.x-a.x,b.y-a.y,slate);
    for(float side:{-1.f,1.f}){
        for(float z:{-46.f,-4.f}){
            line(at(13*side,z),at(49*side,z),10,blue);
            for(int j=0;j<=6;j++){
                float x=(13+6*j)*side;
                line(at(x,z-4),at(x,z+4),1,faint,.6f);
            }
        }
        line(at(54*side,lot.farEnd),at(54*side,lot.nearEnd),2,ink);
    }
    auto path=[&](V color,std::initializer_list<V> points){
        for(auto b=points.begin()+1;b!=points.end();++b)line(*(b-1),*b,3.8f,color);
    };
    auto direction=[&](V p,float angle,V color){
        circle(p,7,ink);
        arrow(p,angle,.59f,color);
    };
    float east=lot.lane,west=lot.exitX;
    if(floor==1){
        for(float x:{0.f,west})line(at(x,lot.front),at(x,lot.gate),22,slate);
        path(mint,{at(0,lot.gate),at(0,27),at(8,19),at(55,19),at(east,10),at(east,lot.nearEnd)});
        path(gold,{at(west,lot.nearEnd),at(west,lot.gate)});
        for(int x=-56;x<-9;x+=10)line(at(x,19),at(x+5,19),3,gold,.82f);
        direction(at(-32,19),-pi/2,gold);
        direction(at(0,59),0,mint);
        direction(at(west,59),pi,gold);
    }else if(floor==2){
        path(mint,{at(east,lot.farEnd),at(56,-58),at(13,-58),at(6,-51),at(6,11),
                   at(14,19),at(55,19),at(east,10),at(east,lot.nearEnd)});
        path(gold,{at(west,lot.nearEnd),at(-54,19),at(-14,19),at(-6,11),
                   at(-6,-51),at(-13,-58),at(-56,-58),at(west,lot.farEnd)});
        direction(at(6,-35),pi,mint);
        direction(at(-6,-11),0,gold);
    }else{
        path(gold,{at(east,lot.farEnd),at(56,-58),at(-56,-58),at(west,lot.farEnd)});
    }
    if(floor<3)direction(at(34,19),pi/2,mint);
    if(floor>1)direction(at(-34,-58),-pi/2,gold);
    for(float x:{west,east}){
        V color=x<0||floor==3?gold:mint;
        line(at(x,lot.farEnd),at(x,lot.nearEnd),13,color,.24f);
        line(at(x,lot.farEnd),at(x,lot.nearEnd),3.8f,color);
        direction(at(x,-21),x<0?pi:0,color);
    }
    V local=car.p-lot.center,me=at(local.x,local.z);
    circle(me,10,ink);
    arrow(me,car.h,.99f,white);
    text(46,bottom-24,floor==1?"EXIT":"EXIT  "+lot.floorName(floor-1),12,gold,1);
    text(140,bottom-24,lot.floorName(floor),13,white,1,.5f);
    if(floor<3)text(234,bottom-24,"TO  "+lot.floorName(floor+1),12,mint,1,1);
}
Path previewRoute;
int previewId=-1;
V previewFrom{};
void mapDisplay(Game& g,bool big){
    if(!big&&g.activity==ROAM)if(auto lot=garageFloor(g.car.p)){
        parkingPlan(g,*lot);
        return;
    }
    auto& view=g.atlas;
    V center=big?view.origin:xy(141,653);
    float r=101,angle=big?0:g.lookH;
    auto proj=[&](V p){
        if(big)return view.screen(p);
        p-=g.car.p;
        return center+xy(dot(p,right(angle)),-dot(p,fwd(angle)))*.314f;
    };
    auto segment=[&](V a,V b,float w,V col,float alpha=1){
        if(big){
            // Clip each segment before expanding its stroke, including
            // streets whose endpoints are both outside the zoomed viewport.
            V diff=b-a;float start=0,end=1;
            auto cut=[&](float p,float v,float l,float h){
                if(fabsf(v)<.00001f)return p>=l&&p<=h;
                float lo=(l-p)/v,hi=(h-p)/v;
                start=std::max(start,std::min(lo,hi));end=std::min(end,std::max(lo,hi));
                return start<end;
            };
            if(!cut(a.x,diff.x,view.left,view.right)||!cut(a.y,diff.y,view.top,view.bottom))return;
            b=a+diff*end;a+=diff*start;
        }else{
            V d=norm(b-a);
            float mid=dot(center-a,d);
            float disc=sq(r)-len2(a+d*mid-center);if(disc<=0)return;
            float root=sqrtf(disc);
            float lo=std::max(0.f,mid-root),hi=std::min(len(b-a),mid+root);
            if(hi<=lo)return;
            b=a+d*hi;a+=d*lo;
        }
        line(a,b,w,col,alpha);
    };
    if(big){
        auto fill=[&](float x,float z,float x1,float z1,V c,float opacity=1){
            V a=proj(flat(x,z)),b=proj(flat(x1,z1));
            float l=std::max(view.left,a.x),t=std::max(view.top,a.y);
            float w=std::min(view.right,b.x)-l,h=std::min(view.bottom,b.y)-t;
            if(w>0&&h>0)box(l,t,w,h,c,opacity);
        };
        V sea=rgb(0x0c1a34),land=rgb(0x213b4d),coast=rgb(0x3c7589);
        box(view.left,view.top,view.right-view.left,view.bottom-view.top,sea);
        fill(-1980,-1980,1980,1980,land);
        // Contours describe the foothills while city blocks get a denser grid.
        for(int ring=0;ring<12;ring++){
            auto sample=[&](float x){
                float z=-750-104*ring+98*sinf(.0061f*x+ring*.21f)+40*sinf(x*.013f+ring*.39f);
                return proj(flat(x,std::max(-1978.f,z)));
            };
            for(int j=-1950;j<1950;j+=50)segment(sample(j),sample(j+50),1.08f,rgb(0x578477),.26f);
        }
        for(auto& c:cities){
            fill(c.x0-44,c.z0-44,c.x1()+44,c.z1()+44,rgb(0x304360));
            for(int i=c.x0;i<c.x1();i+=200)for(int j=c.z0;j<c.z1();j+=200){
                fill(i+29,j+29,i+171,j+171,rgb(0x465b76),.63f);
                fill(i+50,j+50,i+104,j+128,rgb(0x5a7190),.34f);
            }
        }
        fill(-1980,290,1980,490,sea);
        fill(21,490,815,1230,sea);
        fill(10,494,23,534,rgb(0x96665b));
        fill(22,405,268,540,rgb(0x96665b));
        fill(36,412,118,447,sun);
        fill(10,509,248,519,rgb(0xe4b382));
        fill(815,600,991,800,rgb(0x465b76));
        fill(772,634,806,779,rgb(0x9cb6c5));
        for(int i=0;i<6;i++)fill(776,644+17*i,802,658+17*i,i%2?amber:sun);
        auto shore=[&](float x,float z,float x1,float z1){
            segment(proj(flat(x,z)),proj(flat(x1,z1)),1.6f,coast,.68f);
        };
        shore(-1980,290,1980,290);shore(-1980,490,21,490);shore(815,490,1980,490);
        shore(21,490,21,1230);shore(815,490,815,1230);shore(21,1230,815,1230);
        for(int i=-2000;i<=2000;i+=250){
            if(view.zoom<2&&i%500)continue;
            segment(proj(flat(i,-2400)),proj(flat(i,2400)),.86f,white,.069f);
            segment(proj(flat(-2800,i)),proj(flat(2800,i)),.86f,white,.069f);
        }
        for(auto& s:g.map.segments)segment(proj(s.a),proj(s.b),5.2f+view.zoom*2,ink,.88f);
    }else{
        circle(center,r+6,navy,.93f,80);
        circle(center,r,rgb(0x1a5d77),.95f,80);
        // Clip the island and both river banks to the rotating instrument.
        auto land=[&](float x,float z,float x1,float z1){
            if(g.car.p.x<x-330||g.car.p.x>x1+330||g.car.p.z<z-330||g.car.p.z>z1+330)return;
            Line polygon;
            for(int i=0;i<80;i++)polygon.push_back(g.car.p+fwd(tau*i/80)*(r/.314f));
            auto clip=[&](V n,float k){
                Line result;
                if(polygon.empty())return;
                V a=polygon.back();
                for(V b:polygon){
                    float da=dot(a,n)-k,db=dot(b,n)-k;
                    if((da<0)!=(db<0))result.push_back(mix(a,b,da/(da-db)));
                    if(db>=0)result.push_back(b);
                    a=b;
                }
                polygon.swap(result);
            };
            clip(flat(1,0),x);clip(flat(-1,0),-x1);clip(flat(0,1),z);clip(flat(0,-1),-z1);
            m.alpha=1;
            for(size_t i=2;i<polygon.size();i++)m.tri(proj(polygon[0]),proj(polygon[i-1]),proj(polygon[i]),slate);
        };
        land(-1980,-1980,1980,290);land(-1980,490,21,1230);
        land(815,490,1980,1230);land(-1980,1230,1980,1980);
        land(10,494,23,534);land(22,405,268,540);
        for(auto& bank:banks)segment(proj(bank.a),proj(bank.b),1.6f,rgb(0x7dbccd));
        arc(center,r+1,1.6f,0,tau,paper,.51f);
    }
    if(!big)segment(proj(flat(789,624)),proj(flat(789,775)),6.2f,rgb(0xd7b084));
    for(auto& line:g.map.trails)for(size_t i=1;i<line.size();i++)
        segment(proj(line[i-1]),proj(line[i]),big?1.95f+view.zoom:3.76f,rgb(0xe4b382),big?.76f:.82f);
    for(auto& s:g.map.segments)
        segment(proj(s.a),proj(s.b),big?2.45f+view.zoom*1.6f:5.7f,big?rgb(0x93a7bd):faint,big?.87f:.75f);
    if(big){
        auto region=[&](V p,const char* caption){
            V a=proj(p);
            if(a.x<view.left+53||a.x>view.right-53||a.y<view.top+10||a.y>view.bottom-12)return;
            for(V b:view.pins)if(fabsf(b.y-a.y)<20&&fabsf(b.x-a.x)<62)return;
            text(a.x+1,a.y-4,caption,10,ink,0,.5f,1.35f);
            text(a.x,a.y-5,caption,10,rgb(0xc9d9ee),0,.5f,1.35f);
        };
        region(flat(-130,-1090),"SHIRO PASS");
        region(flat(-1290,-380),"MOMIJI");
        region(flat(501,-800),"HIKARI CITY");
        region(flat(-1334,660),"KASUMI");
        region(flat(1308,467),"AOBANE");
        region(flat(416,788),"BAY");
        region(flat(397,1820),"NAGISA");
    }
    if(big&&g.activity==ROAM&&view.selected>=raceFirst&&view.selected<pinCount){
        auto& course=g.map.races[view.selected-raceFirst].path;
        for(size_t i=1;i<course.points.size();i++)
            segment(proj(course.points[i-1]),proj(course.points[i]),4.5f,pink,.97f);
    }
    if(g.activity==RACING){
        auto& route=g.race().path;
        for(size_t i=1;i<route.points.size();i++)segment(proj(route.points[i-1]),proj(route.points[i]),6,mint);
    }else if(big||g.tracked>=0||g.activity==WORKING){
        const auto& route=big&&view.selected>=0&&g.activity==ROAM?previewRoute:g.guidance;
        if(!big||view.selected>=0||g.tracked>=0||g.activity==WORKING){
            for(size_t i=1;i<route.points.size();i++){
                if(!big&&route.dist[i]<g.routeProgress)continue;
                V a=route.points[i-1];
                if(!big&&route.dist[i-1]<g.routeProgress)a=route.atDistance(g.routeProgress);
                segment(proj(a),proj(route.points[i]),big?5.f:6.f,g.activity==WORKING?gold:mint);
            }
        }
    }
    if(big||g.activity==ROAM){
        V me=proj(g.car.p);
        for(int i=0;i<pinCount;i++){
            V actual=proj(targetPoint(g.map,i));
            V a=big?view.pins[i]:actual;
            bool complete=i>=raceFirst?g.user.won[i-raceFirst]>0:i>=stampFirst&&g.visited(i-stampFirst);
            if(big){
                if(!view.visible(a,11))continue;
                if(len2(a-actual)>sq(3)){
                    segment(a,actual,1.4f,markerColor(i));
                    if(view.visible(actual,3))circle(actual,2.4f,markerColor(i));
                }
            }else{
                if(len(a-center)>r-10||(complete&&i<raceFirst))continue;
                if(len(a-me)<20){
                    a=me+xy(i%2?-21:21,-15);
                    line(me,a,1.4f,markerColor(i),.84f);
                }
            }
            if(i==g.tracked)arc(a,big?16:11,2,0,tau,mint);
            symbol(a,i,big?12.4f:i>=stampFirst&&i<parkFirst?7:9,big&&complete);
        }
        if(g.tracked==waypointId){
            V p=proj(g.waypoint);
            if(big?view.visible(p,9):len(p-center)<r-7){circle(p,8,ink);circle(p,5,mint);}
        }
        if(big&&g.activity!=ROAM){
            V target=proj(g.destination());
            if(view.visible(target,10)){
                circle(target,10,ink);circle(target,7,gold);arc(target,16,2,0,tau,gold);
            }
        }
    }else if(g.mode!=RESULT){
        V dest=proj(g.guide()),delta=dest-center;
        if(len(delta)>r-8)dest=center+norm(delta)*(r-8);
        circle(dest,7,ink);circle(dest,5,gold);
    }
    V me=proj(g.car.p);
    if(!big||view.visible(me,12)){
        if(big){
            for(V pin:view.pins)if(len2(pin-me)<sq(19)){
                V offset=xy(pin.x>view.right-55?-26:26,pin.y>view.bottom-46?-17:17);
                line(me,pin+offset,1.8f,white,.78f);me=pin+offset;break;
            }
            circle(me,14,ink,.88f);
        }
        arrow(me,g.car.h-angle,big?1.27f:1.53f,ink);
        arrow(me,g.car.h-angle,big?.99f:1.2f,big?white:amber);
    }
    if(big){
        V point=view.cursor;
        if(view.selected>=0){
            V a=view.pins[view.selected];
            arc(a,17,1.8f,0,tau,white);
        }
        for(int i=0;i<4;i++){
            float t=i*pi*.5f;
            V dir=xy(cosf(t),sinf(t));
            line(point+dir*13,point+dir*25,4,ink);line(point+dir*14,point+dir*24,2,white);
        }
        if(view.selected<0){circle(point,4,ink);circle(point,2.2f,white);}
        text(1216,53,"N",13,white,0,.5f);arrow(xy(1216,83),0,.92f,mint);
        int metres=400>>view.zoom;
        box(455,687,65,2,white);box(455,683,2,6,white);box(518,683,2,6,white);
        text(487,665,fmt("%d M",metres),10,white,0,.5f);
        text(1219,680,fmt("%dX",1<<view.zoom),12,white,0,1);
    }else{
        V north=center+xy(-sinf(angle),-cosf(angle))*r;
        arc(center,r+1,3,-pi*.5f-.28f,-pi*.5f+.28f,sun);
        circle(north,12,amber);text(north.x,north.y-5,"N",11,ink,0,.5f);
    }
}
void eventMap(Game& g){
    auto& a=g.atlas;int id=a.selected;
    if(id>=0&&(previewId!=id||len2(previewFrom-g.car.p)>.001f)){
        previewId=id;previewFrom=g.car.p;
        previewRoute=g.map.directions(g.car.p,g.routeTarget(id));
    }
    V accent=markerColor(id);
    box(-1000,-1000,3300,2800,ink,.98f);
    menuMark(42,37,"ISLAND MAP",41);
    text(43,107,"KAZE   /   JAPAN",11,amber,0,0,1.48f);
    text(394,107,fmt("%d LOCATIONS",pinCount),11,faint,0,1,1);
    box(35,145,367,318,panel);box(35,145,367,4,accent);
    if(id>=0)symbol(xy(65,181),id,12);
    text(id>=0?91:54,175,targetType(id),12,accent,0,0,.8f);
    string name=id>=0?targetName(g.map,id):"ROAD WAYPOINT";
    title(53,209,name,std::min(32.f,317.f/textWidth(name,1,1)));
    text(55,257,district(id>=0?g.routeTarget(id):a.world(a.cursor)),11,faint,0,0,.6f);
    if(id>=0)text(380,257,fmt("%.2f KM",previewRoute.total/1000),12,white,0,1);
    box(53,286,330,1,blue,.56f);
    string line1,line2;
    if(id<0){
        line1="Set a pin on the nearest road.";
        line2="Move over a symbol to see its details.";
    }else if(id<stampFirst){
        line1="Buy, tune and paint your cars.";
        line2="All garages share your collection.";
    }else if(id<parkFirst){
        line1=stamps[id-stampFirst].sight;
        line2=g.visited(id-stampFirst)?"Stamp collected":"First visit   /   +700 JPY and Focus";
    }else if(id<stuntFirst){
        bool tower=parking[id-parkFirst].level>0;
        line1=tower?"P1 - P3   /   Open rooftop":"B1 - B3   /   Underground";
        line2="South gate. Right for levels, left for exit.";
    }else if(id<raceFirst){
        line1=stunts[id-stuntFirst].jump?"Line up and launch through the poster.":"Break the poster at road level.";
        line2=g.visited(id-stampFirst)?"Poster smashed":"First smash   /   +1,000 JPY and Focus";
    }else{
        int i=id-raceFirst;auto& race=g.map.races[i];
        line1=fmt("%s    /    %.2f KM    /    %s",events[race.type],race.path.total/1000,difficulties[g.user.difficulty]);
        line2=g.user.records[i]?"Personal best   "+elapsed(g.user.records[i]):"Drive to the start or join the grid now.";
    }
    text(55,306,line1,std::min(13.f,325.f/textWidth(line1,1)),white);
    text(55,335,line2,std::min(12.f,323.f/textWidth(line2,1)),faint);
    if(g.activity!=ROAM){
        keycap(55,382,pad?"A":"ENTER","RESUME",mint);
        text(55,426,g.activity==RACING?g.race().name:g.job.action(),12,gold);
    }else{
        keycap(55,382,pad?"A":"ENTER",id>=0&&id==g.tracked?"CLEAR ROUTE":id<0?"SET WAYPOINT":"SET ROUTE",mint);
        if(id>=raceFirst||(id>=0&&id<stampFirst))
        keycap(55,419,pad?"Y":"J",id>=raceFirst?"QUICK RACE":"FAST TRAVEL",gold);
        else if(g.tracked>=0)keycap(55,419,pad?"Y":"J","CLEAR ROUTE",gold);
        else text(55,426,pad?"D-PAD   /   JUMP TO NEXT PIN":"ARROWS   /   JUMP TO NEXT PIN",10,faint,0,0,.68f);
    }
    text(43,497,"MAP KEY",11,faint,0,0,1.7f);
    const int icons[]={raceFirst,0,parkFirst,parkFirst+1,stampFirst,stuntFirst};
    const char* labels[]={"RACE START","GARAGE","ROOFTOP","BASEMENT","LANDMARK","STUNT"};
    for(int i=0;i<6;i++){
        float x=57+(i%2)*182,y=543+(i/2)*45;
        symbol(xy(x,y),icons[i],11);
        text(x+23,y-6,labels[i],11,white,0,0,.48f);
    }
    box(42,671,349,1,blue,.6f);
    text(44,698,fmt("STAMPS  %d / %d",g.collected(),stampCount),11,gold);
    text(389,698,fmt("POSTERS  %d / %d",__builtin_popcount(g.user.posters),stuntCount),11,rgb(0xffa455),0,1);
    mapDisplay(g,true);
    keycap(41,751,pad?"L STICK":"WASD","MOVE");
    keycap(230,751,pad?"LB  RB":"Q  E","ZOOM");
    keycap(418,751,pad?"D-PAD":"ARROWS","SNAP");
    keycap(620,751,pad?"X":"G",g.directGarage?"CLOSE":"FIND PARKING",rgb(0x71c8ff));
    keycap(868,751,pad?"L3":"R","RECENTER");
    action(Menu::back,pad?"B":"ESC","BACK");
}
void eventEntry(Game& g){
    int i=g.event;
    auto& race=g.map.races[i];int diff=g.user.difficulty;
    modal();
    text(246,175,"ISLAND SERIES    /    "+string(events[race.type]),13,amber,0,0,1.23f);
    text(244,210,race.name,43,paper,1);
    text(246,281,fmt("%.2f KM     /     6 DRIVERS",race.path.total/1000),13,mist);
    text(1029,281,g.user.records[i]?"BEST  "+elapsed(g.user.records[i]):"NO TIME SET",13,mist,0,1);
    for(int k=0;k<3;k++){
        auto r=Menu::difficulty(k);
        fill(r,k==diff?amber:slate);
        text(r.mid(),r.cy()-10,difficulties[k],20,k==diff?ink:paper,1,.5f,.5f);
        if(k==diff){chevron(xy(r.x+22,r.cy()),-1,6,ink);chevron(xy(r.x+r.w-22,r.cy()),1,6,ink);}
        text(r.mid(),415,k==0?"1ST":k==1?"2ND":"3RD",12,mist,0,.5f,.75f);
        text(r.mid(),442,money(prize(k+1,diff)),24,k==0?amber:paper,1,.5f);
    }
    auto grid=g.raceGrid();
    int slow=999,fast=0;
    for(auto& bot:grid){
        int speed=int(roundf(bot.maxSpeed()*3.6f));
        slow=std::min(slow,speed);fast=std::max(fast,speed);
    }
    text(245,505,fmt("YOUR CAR   %d KM/H",int(roundf(topSpeed(g.car.build)))),13,paper);
    text(1029,505,fmt("RIVALS   %d-%d KM/H    /    NITROUS   %d",slow,fast,grid[0].car.build[NITRO]),13,mint,0,1);
    action(Menu::start,pad?"A":"ENTER","START RACE",true);
    action(Menu::leave,pad?"B":"ESC","BACK");
}
