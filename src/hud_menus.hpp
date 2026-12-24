#pragma once
// The same type, road signs and sunrise mark carry through all menus.
const V paper=rgb(0xfff4da),sun=rgb(0xff4b37),amber=rgb(0xffc530),
        navy=rgb(0x101729),slate=rgb(0x252f47),mist=rgb(0xb9c6db);
void fill(Menu::Rect r,V c,float alpha=1){box(r.x,r.y,r.w,r.h,c,alpha);}
void jp(float x,float y,const std::u32string& s,float h,V c){
    m.alpha=1;
    for(auto ch:s){
        auto it=glyphs.find(131072+ch);
        if(it!=glyphs.end())m.glyph(xy(x,y),xy(h,0),xy(0,h),it->second,c);
        x+=h*1.17f;
    }
}
void chevron(V p,int side,float size,V c){
    V dx=xy(side*size,0),dy=xy(0,size);
    line(p-dx*.48f-dy,p+dx*.53f+dy*.08f,2.7f,c);
    line(p-dx*.48f+dy,p+dx*.53f-dy*.08f,2.7f,c);
}
void sunriseMark(float x,float y,float r){
    // Leave the stripes transparent so the live scene still comes through.
    for(int i=0;i<80;i++){
        float a=i*.025f-1,b=a+.025f;
        if(i>44&&(i%8)<(i-32)/10)continue;
        float u=sqrtf(clamp(1-a*a))*r,v=sqrtf(clamp(1-b*b))*r;
        m.alpha=1;
        m.quad(xy(x-u,y+a*r),xy(x+u,y+a*r),xy(x+v,y+b*r),xy(x-v,y+b*r),
               mix(rgb(0xff773f),rgb(0xff2355),i/80.f));
    }
}
void menuMark(float x,float y,string heading,float h){
    sunriseMark(x+23,y+h*.5f,24);
    jp(x+12,y+h*.5f-12,U"風",22,paper);
    text(x+65,y,heading,h,paper,1,0,.2f);
}
void shadeLeft(float edge,bool solid=false){
    box(-2500,-800,2500+edge,2400,ink,solid?.96f:.83f);
    if(solid){
        box(edge,-800,2,2400,paper,.15f);
        return;
    }
    for(int i=0;i<96;i++){
        float a=i/96.f;
        box(edge+i*3,-800,3.04f,2400,ink,.83f*(1-smooth(0,1,a)));
    }
}
enum Icon {PLAY,DAWNICON,DOOR,PLAN,WHEEL,COG,POWER,DISK,CLOCKICON,CLOUDICON,HOUSE,FLAG};
void pictogram(V p,Icon what,V c){
    auto l=[&](float x,float y,float a,float b,float w=2){line(p+xy(x,y),p+xy(a,b),w,c);};
    auto ring=[&](float r,float w=2){arc(p,r-w*.5f,w,0,tau,c);};
    switch(what){
    case PLAY:
        m.alpha=1;m.tri(p+xy(-6,-10),p+xy(10,0),p+xy(-6,10),c);break;
    case DAWNICON:
        arc(p+xy(0,4),5,2,pi,tau,c);
        for(int i=0;i<5;i++){
            V d=xy(cosf(i*pi/4),-sinf(i*pi/4));
            line(p+xy(0,4)+d*9,p+xy(0,4)+d*12,2,c);
        }
        l(-12,5,12,5);l(-7,9,7,9);break;
    case DOOR:case HOUSE:
        l(-12,-2,0,-10);l(0,-10,12,-2);l(-9,-3,-9,10);l(9,-3,9,10);l(-10,9,10,9);
        if(what==DOOR)for(int i=0;i<3;i++)l(-6,3*i,6,3*i);
        else{l(-3,9,-3,1);l(-3,1,3,1);l(3,1,3,9);}
        break;
    case PLAN:
        l(-11,-7,-4,-10);l(-4,-10,4,-7);l(4,-7,11,-10);
        l(-11,10,-4,7);l(-4,7,4,10);l(4,10,11,7);
        for(int x:{-11,-4,4,11}){float y=x==-4||x==11?-10:-7;l(x,y-1,x,y+18);}
        break;
    case WHEEL:
        ring(10);circle(p,3,c);l(-9,-3,0,0,3);l(9,-3,0,0,3);l(0,0,0,9,3);break;
    case COG:
        ring(8,3);ring(3);
        for(int i=0;i<8;i++){V d=xy(cosf(i*pi/4),sinf(i*pi/4));line(p+d*8,p+d*12,4,c);}
        break;
    case POWER:arc(p,8.5f,2.6f,-.95f,4.09f,c);l(0,-11,0,0,3);break;
    case DISK:
        l(-9,-9,5,-9);l(5,-9,9,-5);l(9,-5,9,10);l(10,9,-9,9);l(-9,10,-9,-10);
        l(-4,-9,-4,-3);l(-4,-3,4,-3);l(4,-3,4,-9);l(-5,9,-5,2);l(-5,2,5,2);l(5,2,5,9);break;
    case CLOCKICON:ring(10);l(0,-7,0,0);l(0,0,5,3);break;
    case CLOUDICON:
        arc(p+xy(-6,1),4.6f,2,pi*.5f,pi*1.55f,c);arc(p+xy(1,-2),5.9f,2,pi*.99f,tau,c);
        arc(p+xy(7,2),3.6f,2,-pi*.5f,pi*.5f,c);l(-6,6,7,6);break;
    case FLAG:l(-8,11,-8,-10);l(-7,-6,9,-6,8);break;
    }
}
void nav(Menu::Rect r,bool on,Icon icon,string label,string value="",bool adjust=false){
    V c=on?ink:paper;
    if(on){
        fill(r,amber);box(r.x-7,r.y,4,r.h,sun);
        for(int i=0;i<3;i++)box(r.x+r.w-66+i*15,r.y,7,r.h,white,.16f,18);
    }else box(r.x,r.y+r.h,r.w,1,white,.15f);
    pictogram(xy(r.x+30,r.cy()),icon,on?ink:mist);
    text(r.x+60,r.cy()-10,label,20,c,1,0,.68f);
    if(adjust){
        text(r.x+r.w-110,r.cy()-7,value,14,c,0,.5f);
        chevron(xy(r.x+r.w-192,r.cy()),-1,6,c);
    }else if(!value.empty())text(r.x+r.w-48,r.cy()-6,value,12,on?ink:amber,0,1,.65f);
    if(on||adjust||icon==COG)chevron(xy(r.x+r.w-23,r.cy()),1,7,c);
}
void action(Menu::Rect r,string key,string label,bool primary=false){
    if(key.empty())return;
    fill(r,primary?amber:slate);
    V c=primary?ink:paper;
    float w=std::max(26.f,12+textWidth(key,11));
    float off=r.mid()-(w+14+textWidth(label,15,1,.6f))*.5f;
    box(off,r.cy()-12,w,24,c);
    text(off+w*.5f,r.cy()-5.5f,key,11,primary?amber:slate,0,.5f);
    text(off+w+14,r.cy()-7.5f,label,15,c,1,0,.6f);
}
void foot(string label="",string back="BACK"){
    box(-2000,723,5400,1200,ink,.98f);
    box(-2000,723,5400,1,white,.21f);
    if(!label.empty())action(Menu::accept,pad?"A":"ENTER",label,true);
    if(!back.empty())action(Menu::back,pad?"B":"ESC",back);
}
void choice(Menu::Rect r,bool selected,string label,string value,bool link=false){
    V c=selected?ink:paper;
    fill(r,selected?amber:slate,selected?1:.73f);
    if(selected)box(r.x-6,r.y,4,r.h,sun);
    text(r.x+18,r.cy()-7,label,r.w<400?12.f:14.f,c,0,0,.22f);
    float right=r.x+r.w;
    if(!link)chevron(xy(right-208,r.cy()),-1,6,selected?ink:mist);
    chevron(xy(right-23,r.cy()),1,6,selected?ink:mist);
    text(right-115,r.cy()-9,value,18,selected?ink:paper,1,.5f,.5f);
}
void wordmark(){
    // Wordmark and sunrise are vector shapes, including at 4K.
    sunriseMark(337,132,89);

    text(49,62,"KAZE",87,ink,1,0,1);
    text(46,57,"KAZE",87,paper,1,0,1);
    text(89,160,"DRIVE",74,ink,1,0,1);
    text(86,155,"DRIVE",74,paper,1,0,1);
    for(int i=0;i<3;i++)box(50+i*11,157,7,70,amber,1,11);
    jp(330,93,U"風",43,paper);
}
void mainMenu(Game& g){
    shadeLeft(356);
    wordmark();
    text(55,29,"SAKURA QUAY     /     JAPAN",11,paper,0,0,2.15f);
    const char* names[]={g.hasProgress?"CONTINUE":"START DRIVING","SUNRISE DRIVE","GARAGE","ISLAND MAP","CONTROLS","SETTINGS","QUIT"};
    constexpr Icon icons[]={PLAY,DAWNICON,DOOR,PLAN,WHEEL,COG,POWER};
    for(int i=0;i<7;i++)nav(Menu::title(i),g.titleRow==i,icons[i],names[i]);
    foot("SELECT","");
    keycap(316,751,pad?"D-PAD":"ARROWS","NAVIGATE",paper);
    jp(621,751,U"カゼドライブ",18,mist);
    text(828,756,g.car.model().name,15,paper,1,0,.5f);
    box(1010,749,1,26,mist,.44f);
    text(1224,754,money(g.user.wallet),17,amber,0,1);
}
void pause(Game& g){
    box(-1800,-800,5000,2400,ink,.17f);
    shadeLeft(430);
    menuMark(52,52,"PAUSED",49);
    text(55,121,g.activity==ROAM?"FREE ROAM":g.activity==RACING?"RACE IN PROGRESS":"ON SHIFT",12,amber,0,0,2);
    const char* labels[]={"RESUME","SETTINGS","CONTROLS","SAVE GAME","TIME","WEATHER","SUNRISE HERE","ABANDON EVENT","MAIN MENU","SAVE & QUIT"};
    constexpr Icon icon[]={PLAY,COG,WHEEL,DISK,CLOCKICON,CLOUDICON,DAWNICON,FLAG,HOUSE,POWER};
    for(int i=0;i<Menu::rows(g);i++){
        auto item=Menu::item(g,i);
        string value;
        if(item==Menu::OPTIONS)value=pad?"Y":"F2";
        if(item==Menu::SAVE)value=pad?"L3":"F5";
        if(item==Menu::CLOCK)value=fmt("%02d:%02d",int(g.timeOfDay),int(modulo(g.timeOfDay,1)*60));
        if(item==Menu::WEATHER)value=g.weatherName();
        nav(Menu::pause(i),g.menu==i,icon[item],labels[item],value,item==Menu::CLOCK||item==Menu::WEATHER);
    }
    box(851,51,376,160,ink,.93f);box(851,51,6,160,sun);
    text(878,74,g.activity==RACING?g.race().name:district(g.car.p),14,amber,1,0,1);
    text(877,101,g.car.model().name,25,paper,1);
    text(1206,107,money(g.user.wallet),14,paper,0,1);
    box(878,145,325,1,white,.19f);
    text(878,167,fmt("STAMPS   %d/%d",g.collected(),stampCount),11,mist);
    text(1205,167,fmt("BEST DRIFT   %d",g.user.resume.driftBest),11,mist,0,1);
    foot("SELECT","RESUME");
    keycap(311,751,pad?"D-PAD":"ARROWS","NAVIGATE");
    action(Menu::shortcut,pad?"Y":"F2","SETTINGS");
}
void garage(Game& g){
    auto& user=g.user;
    Build b=g.preview;int id=b[MODEL],price=user.quote(b);
    shadeLeft(462,true);
    menuMark(37,34,"GARAGE",39);
    text(42,98,workshops[g.bay].name,12,amber,0,0,1.3f);
    text(426,98,fmt("%02d   /   %02d",id+1,carCount),12,mist,0,1);
    for(int i=0;i<PARTS;i++){
        auto r=Menu::part(i);
        bool sel=g.row==i;
        choice(r,sel,labels[i],partName(b,i));
        if(i==PRIMARY||i==SECONDARY||(i==GLOW&&b[i])||i==TRIM){
            V color=rgb(i==TRIM?trims[b[i]]:paints[b[i]-(i==GLOW)]);
            circle(xy(r.x+152,r.cy()),11,sel?ink:paper);
            circle(xy(r.x+152,r.cy()),9,color);
        }
        if(b[i]!=user.builds[id][i])circle(xy(r.x+7,r.cy()),3,sel?sun:amber);
    }
    text(45,631,"BALANCE",13,mist);text(424,628,money(user.wallet),16,paper,0,1);
    text(45,668,"TOTAL",13,mist);text(424,661,money(price),24,price<=user.wallet?amber:sun,1,1);
    box(496,37,731,87,ink,.94f);box(496,37,6,87,sun);
    text(525,50,cars[id].name,33,paper,1);
    text(526,96,cars[id].kind,11,mist,0,0,1.2f);
    text(1204,57,user.owned[id]?"OWNED":money(cars[id].price),17,amber,1,1,.35f);
    if(id>=TAXI&&!g.hint(Bind::Work).empty())text(1204,96,string(jobNames[id-TAXI])+"   /   "+g.hint(Bind::Work)+" TO WORK",11,mist,0,1);
    if(g.row==ART){
        const char* description[]={"Twin ribbons of jade and red ink","Petals on a pink wake","Blue and white electric arcs",
            "Orange sparks and fire trails","Tire marks only"};
        const u32 swatch[]={0x25ffcf,0xff85bf,0x41ecff,0xffac20,0xaabbd0};
        V tint=rgb(swatch[b[ART]]);
        box(496,549,731,50,ink,.95f);box(496,549,6,50,tint);
        text(520,566,driftNames[b[ART]],16,tint,1);
        text(1203,567,description[b[ART]],14,paper,0,1);
    }
    if(g.row==NITRO){
        box(496,549,731,50,ink,.95f);
        V cyan=rgb(0x54ecff);
        box(496,549,6,50,cyan);
        int stage=b[NITRO];
        text(520,566,stage?fmt("NITROUS   /   %.1f SEC",boostSeconds(stage)):"NITROUS   /   SELECT A STAGE",16,cyan,1,0,.6f);
        if(!g.hint(Bind::Boost).empty())text(1203,567,(user.controls.toggleNitro?"TOGGLE  ":"HOLD  ")+g.hint(Bind::Boost)+"   /   DRIFT TO REFILL FASTER",12,paper,0,1);
    }
    box(496,604,731,93,ink,.95f);
    const char* names[]={"TOP SPEED","ACCEL","HANDLING","BRAKES"};
    float stats[]={topSpeed(b)/400,acceleration(b)/19,handling(b)/1.44f,braking(b)/24};
    for(int i=0;i<4;i++){
        float x=519+i*178;
        text(x,625,i?names[i]:fmt("%d KM/H",int(topSpeed(b))),13,paper);
        for(int j=0;j<12;j++)box(x+j*12,656,9,16,j+.5f<stats[i]*12?amber:slate,1,3);
    }
    foot(price?"BUY & DRIVE":"DRIVE","CANCEL");
    keycap(320,751,pad?"D-PAD":"ARROWS","SELECT / CHANGE");
    keycap(640,751,pad?"R STICK":"Q   E","ROTATE CAR");
}
