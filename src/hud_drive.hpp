#pragma once
// The driving instruments share their palette, action buttons, icons and
// type with the pause menu. Keep the centre of the road clear at speed.
void drivePanel(float x,float y,float w,float h){
    box(x,y,w,h,navy,.92f);
    box(x,y,5,h,sun);
}
void speed(Game& g){
    auto& car=g.car;
    const bool kit=car.build[NITRO]>0;
    const float x=1000,y=kit?575:607;
    box(x,y,248,kit?193:161,navy,.93f);
    for(int i=0;i<22;i++){
        V accent=i<16?amber:sun;
        box(x+13+i*10,y+12,7.5f,12,accent,i<car.rpm*22?1:.22f,4);
    }
    int velocity=int(car.speed()*3.6f+.5f);
    text(x+160,y+34,fmt("%03d",velocity),68,paper,1,1,.4f);
    box(x+181,y+37,47,39,amber);
    text(x+204,y+44,car.gear<0?"R":fmt("%d",car.gear),25,ink,1,.5f);
    text(x+205,y+87,"KM/H",12,mist,0,.5f,1);
    box(x+14,y+113,218,1,paper,.24f);
    text(x+15,y+131,"FOCUS",12,g.focus?amber:paper,0,0,.7f);
    box(x+85,y+133,145,9,mist,.23f);
    box(x+85,y+133,145*g.charge,9,g.locked?sun:amber);
    for(int i=1;i<5;i++)box(x+85+29*i,y+133,2,9,navy);
    if(kit){
        V cyan=car.boosting?paper:rgb(0x54ecff);
        box(x+15,y+157,35,20,cyan);
        text(x+32,y+162,pad?"A":"CTRL",10,ink,0,.5f);
        text(x+57,y+161,"N2O",11,cyan);
        box(x+85,y+162,145,10,mist,.23f);
        box(x+85,y+162,145*car.tank,10,cyan);
        for(int i=1;i<=car.build[NITRO];i++)
            box(x+85+145.f*i/(car.build[NITRO]+1),y+162,2,10,navy);
    }
}
void location(Game& g){
    drivePanel(32,32,279,94);
    sunriseMark(73,78,24);
    jp(62,66,U"風",22,paper);
    text(115,45,"FREE ROAM",10,amber,0,0,1.9f);
    text(112,63,district(g.car.p),23,paper,1,0,.3f);
    text(115,99,money(g.user.wallet),12,paper,0,0,.5f);
    int near=g.nearbyRace();
    if(g.tracked>=0){
        box(32,131,279,59,navy,.92f);
        text(51,141,targetName(g.map,g.tracked),16,paper,1);
        float left=std::max(0.f,g.guidance.total-g.routeProgress);
        string label=g.tracked==waypointId?"PIN":g.tracked>=raceFirst?"START":g.visiting()?"PLACE":"GARAGE";
        text(52,169,fmt("%s   /   %.2f KM",label.c_str(),left/1000),11,amber,0,0,.6f);
        V p=g.guidance.atDistance(g.routeProgress+32);
        arrow(xy(282,161),yaw(p-g.car.p)-g.lookH,1.34f,amber);
    }else if(auto lot=garageFloor(g.car.p)){
        box(32,131,279,43,navy,.91f);
        text(49,144,lot->name,16,paper,1);
        text(291,145,lot->floorName(g.car.deck),14,amber,0,1);
    }else if(near>=0){
        box(32,131,279,43,navy,.93f);
        pictogram(xy(57,153),FLAG,amber);
        text(81,144,g.map.races[near].name,16,paper,1);
        text(291,147,"START",11,amber,0,1);
    }
}
void weather(Game& g){
    int h=int(g.timeOfDay);
    box(964,32,284,46,navy,.92f);
    V p=xy(989,55);
    if(g.weatherType()==4){
        for(int j=-1;j<=1;j++){
            float s=j==0?3:-2;
            line(p+xy(-11+s,j*6),p+xy(11+s,j*6),2.3f,j?paper:amber);
        }
    }else if(g.weatherType()==3){
        pictogram(p-xy(0,4),CLOUDICON,paper);
        line(p+xy(2,0),p+xy(-3,6),3,amber);line(p+xy(-3,6),p+xy(3,6),3,amber);
        line(p+xy(3,6),p+xy(-2,13),3,amber);
    }else if(g.weatherType()!=0){
        pictogram(p-xy(0,2),CLOUDICON,paper);
        if(g.rain>.1f)for(int j=-1;j<2;j++)line(p+xy(6*j,7),p+xy(6*j-2,11),1.9f,amber);
    }else if(h>=18||h<6){circle(p,10,paper);circle(p+xy(4,-3),8,navy);}
    else{
        circle(p,5.6f,amber);
        for(int j=0;j<8;j++){V d=xy(cosf(j*tau/8),sinf(j*tau/8));line(p+d*9,p+d*12,2,amber);}
    }
    text(1012,49,g.weatherName(),11,paper,0,0,.72f);
    text(1123,46,fmt("%02d:%02d",h,int((g.timeOfDay-h)*60)),18,paper,1,.5f,.5f);
    box(1171,43,60,24,paper);
    text(1201,49,pad?"MENU":"ESC",12,ink,0,.5f,.58f);
}
void eventStatus(Game& g){
    drivePanel(32,32,328,113);
    if(g.activity==RACING){
        box(49,46,89,51,amber);
        text(93,56,fmt("%d / %d",g.place,g.dueling()?2:6),30,ink,1,.5f);
        text(155,47,g.race().name,20,paper,1);
        text(157,82,difficulties[g.user.difficulty],11,amber,0,0,1.1f);
        box(50,108,291,1,paper,.22f);
        text(50,119,elapsed(g.timer),13,paper);
        text(342,120,fmt("GATE   %02d / %02d",g.checkpoint+1,int(g.race().gates.size())),12,paper,0,1,.36f);
        box(32,141,328*float(g.checkpoint)/g.race().gates.size(),4,amber);
    }else{
        auto& job=g.job;
        text(52,46,jobNames[job.kind-TAXI],11,amber,0,0,1.37f);
        text(342,45,fmt("%d / %d",job.index+1,int(job.stops.size())),13,paper,0,1);
        text(50,67,job.action(),23,paper,1);
        string label=job.kind==BUS?fmt("%d ABOARD    %d DELIVERED",job.load,job.delivered):
                     job.kind==TAXI?(job.index?"FARE   "+money(job.fare()):"STOP FOR THE PASSENGER"):fmt("%d / 6 BINS LOADED",job.load);
        text(52,99,label,12,paper);
        text(52,121,len(g.destination()-g.car.p)<35?"STOP INSIDE THE RING":fmt("ROUTE   %.2f KM",std::max(0.f,g.guidance.total-g.routeProgress)/1000),11,mist,0,0,.6f);
        if(job.hold>0)box(32,141,328*job.hold/1.25f,4,amber);
    }
}
void driveActions(Game& g){
    if(g.activity==ROAM){
        if(g.nearbyRace()>=0)action({523,719,234,49},pad?"D-UP":"G","ENTER RACE",true);
        else if(g.nearbyShop()>=0&&g.car.speed()>=4)action({523,719,234,49},pad?"D-UP":"G","ENTER GARAGE",true);
        else if(g.car.speed()<4){
            bool work=g.user.car>=TAXI;
            float x=work?310:376;
            for(int i=0;i<(work?5:4);i++){
                const char* keys[]={pad?"D-UP":"G",pad?"VIEW":"M",pad?"RB":"SHIFT",pad?"R3":"C",pad?"Y":"J"};
                const char* names[]={"GARAGE","MAP","FOCUS","CAMERA","WORK"};
                action({x+133*i,725,131,43},keys[i],names[i],i==0);
            }
        }
    }
    if(g.focus||g.driftLife>0){
        box(517,45,246,52,navy,.94f);
        text(640,57,g.focus?"FOCUS":fmt("DRIFT    %d",int(g.drift)),23,paper,1,.5f,.7f);
        box(517,93,246*(g.focus?g.charge:clamp(g.driftLife/1.35f)),4,g.focus?amber:sun);
        for(int i=0;i<3;i++)box(530+i*8,57,4,22,i?amber:sun,1,7);
    }
}
