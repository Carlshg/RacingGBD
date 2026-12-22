#pragma once
#include "render.hpp"
const char* uiVS=R"(#version 330 core
layout(location=0) in vec3 p;
layout(location=1) in vec4 normalMat;
layout(location=2) in vec4 rgba;
layout(location=3) in vec2 st;
out vec2 uv;
out vec4 color;
flat out int kind;
uniform vec3 scale;
void main(){
    gl_Position=vec4((p.x-640.)*scale.x,(400.-p.y)*scale.y,0,1);
    color=rgba;uv=st;kind=int(normalMat.w);
})";
const char* uiFS=R"(#version 330 core
in vec2 uv;
in vec4 color;
flat in int kind;
out vec4 outputColor;
uniform sampler2D type;
void main(){
    float opacity=kind==8?texture(type,uv).r:1.;
    outputColor=vec4(color.rgb,color.a*opacity);
})";
string elapsed(float time){
    int cs=int(time*100);
    return fmt("%02d:%02d.%02d",cs/6000,cs/100%60,cs%100);
}
string money(int n){
    string s=std::to_string(n);
    for(int i=int(s.size())-3;i>0;i-=3)s.insert(i,",");
    return "JPY "+s;
}
struct Hud {
    u32 prog;
    Mesh m;
    Buffer shapes;
    const V ink=rgb(0x090d20),panel=rgb(0x171e37),mint=rgb(0x45ffcf),gold=rgb(0xffc72b),
            pink=rgb(0xff315f),faint=rgb(0x9eaeca),blue=rgb(0x576581);
    bool pad=false;
    Hud(){prog=shaderProgram(uiVS,uiFS);}
    void box(float x,float y,float w,float h,V c,float alpha=1,float slant=0){
        m.alpha=alpha;
        m.quad(xy(x+slant,y),xy(x+w+slant,y),xy(x+w,y+h),xy(x,y+h),c);
    }
    void line(V a,V b,float w,V c,float alpha=1){
        V d=norm(b-a)*(.5f*w),e={-d.y,d.x,0};m.alpha=alpha;m.quad(a-e,b-e,b+e,a+e,c);
    }
    void circle(V center,float r,V c,float alpha=1,int n=42){
        m.alpha=alpha;
        for(int i=0;i<n;i++){
            float a=tau*i/n,b=tau*(i+1)/n;
            m.tri(center,center+xy(cosf(a),sinf(a))*r,center+xy(cosf(b),sinf(b))*r,c);
        }
    }
    void arc(V p,float r,float w,float a,float b,V color,float alpha=1){
        int n=std::max(3,int(fabsf(b-a)*r/6));m.alpha=alpha;
        for(int i=0;i<n;i++){
            float t=mix(a,b,float(i)/n),s=mix(a,b,float(i+1)/n);
            V l=xy(cosf(t),sinf(t)),d=xy(cosf(s),sinf(s));
            m.quad(p+l*r,p+d*r,p+d*(r+w),p+l*(r+w),color);
        }
    }
    float textWidth(const string& s,float h,int font=0,float track=0){
        float w=0;
        for(char ch:s)w+=h*glyphs.at(ch+65536*font).width()+track;
        return std::max(w-track,0.f);
    }
    void text(float x,float y,const string& s,float h,V c=white,int font=0,float align=0,float track=0,float opacity=1){
        float start=x-textWidth(s,h,font,track)*align;
        m.alpha=opacity;
        for(char ch:s){
            auto& g=glyphs.at(ch+65536*font);
            if(ch!=' ')m.glyph(xy(start+(font?.14f:0)*h,y),xy(h,0),xy(font?-.14f*h:0,h),g,c);
            start+=g.width()*h+track;
        }
    }
    void title(float x,float y,const string& s,float h,V c=white,float align=0){
        text(x+2,y+3,s,h,ink,1,align,.4f,.42f);
        text(x,y,s,h,c,1,align,.4f);
    }
    float keycap(float x,float y,const string& key,const string& desc,V col=white){
        float w=std::max(25.f,textWidth(key,11)+13);
        box(x,y,w,24,col,1,3);
        text(x+w*.5f+1.5f,y+6.5f,key,11,ink,0,.5f);
        text(x+w+11,y+6.5f,desc,11,white,0,0,.35f);
        return x+w+30+textWidth(desc,11,0,.35f);
    }
    void logo(float x,float y,float s){
        for(int i=0;i<3;i++)box(x+(i*10)*s,y,7*s,24*s,i==2?mint:pink,1,11*s);
    }
    void arrow(V p,float angle,float scale,V col){
        V f=xy(sinf(angle),-cosf(angle))*scale,r=xy(cosf(angle),sinf(angle))*scale;
        m.alpha=1;
        m.tri(p+f*10,p-r*8-f*8,p-f*4,col);
        m.tri(p+f*10,p-f*4,p+r*8-f*8,col);
    }
    #include "hud_map.hpp"
    void speed(Game& g){
        auto& c=g.car;
        float x=1106,y=642;
        box(x-104,y-36,223,113,ink,.79f,19);
        box(x-105,y+79,214,31,ink,.9f,5);
        for(int i=0;i<21;i++){
            V col=i<16?mint:pink;
            box(x-75+i*9.85f,y-28,7.6f,13,col,i<c.rpm*21?1:.2f,3.8f);
        }
        string velocity=fmt("%03d",int(c.speed()*3.6f+.5f));
        title(x+40,y-5,velocity,69,white,1);
        text(x+77,y+48,"KM/H",12,white,0,.5f,.7f);
        box(x+55,y,40,38,white,1,5);
        text(x+76,y+7,c.gear<0?"R":fmt("%d",c.gear),24,ink,1,.5f);
        text(x-92,y+89,"FOCUS",11,mint,0,0,.4f);
        for(int i=0;i<12;i++)
            box(x-24+i*10.1f,y+88,8.35f,12,mint,i<g.charge*12?1:.16f,2);
    }
    void location(Game& g){
        box(27,31,274,66,ink,.86f,11);
        box(28,31,6,66,pink,1,11);
        logo(51,48,1.25f);
        text(113,44,"FREE ROAM",10,mint,0,0,1.9f);
        title(109,62,district(g.car.p),22);
        box(32,101,183,28,ink,.8f,5);
        text(47,109,money(g.user.wallet),12,gold,0,0,.7f);
    }
    void weather(Game& g){
        int h=int(g.timeOfDay);
        box(1028,31,208,43,ink,.84f,8);
        V p=xy(1056,52);
        if(g.mist>.43f){
            for(int j=0;j<3;j++)circle(p+xy(j*6-6,j%2?-4:0),6,white);
            if(g.rain>.1f)for(int j=-1;j<2;j++)line(p+xy(6*j,7),p+xy(6*j-2,11),1.6f,mint);
        }else if(h>=18||h<6){circle(p,10,white);circle(p+xy(4,-3),8,ink);}
        else{
            circle(p,6,gold);for(int j=0;j<8;j++){V d=xy(cosf(j*tau/8),sinf(j*tau/8));line(p+d*9,p+d*12,2,gold);}
        }
        text(1081,45,fmt("%02d:%02d",h,int((g.timeOfDay-h)*60)),14);
        box(1155,40,1.6f,24,white,.32f);
        text(1197,46,pad?"MENU":"ESC",12,white,0,.5f,.7f);
    }
    void navigation(Game& g,Renderer& renderer){
        bool race=g.activity==RACING;
        box(30,31,322,95,ink,.9f,14);box(30,31,6,95,race?mint:gold,1,14);
        if(race){
            title(58,45,fmt("%d / %d",g.place,g.dueling()?2:6),33,mint);
            text(172,46,g.race().name,12);
            text(172,70,difficulties[g.user.difficulty],10,faint,0,0,1);
            text(54,99,elapsed(g.timer),13);
            text(188,99,fmt("GATE  %02d / %02d",g.checkpoint+1,int(g.race().gates.size())),12);
        }else{
            auto& job=g.job;
            title(56,44,job.action(),25,gold);
            text(317,49,fmt("%d / %d",job.index+1,int(job.stops.size())),13,white,0,1);
            string label=job.kind==BUS?fmt("%d ABOARD    %d DELIVERED",job.load,job.delivered):
                         job.kind==TAXI?(job.index?"FARE   "+money(job.fare()):"STOP FOR THE PASSENGER"):fmt("%d / 6 BINS LOADED",job.load);
            text(54,82,label,12);text(52,104,len(g.destination()-g.car.p)<35?"STOP INSIDE THE RING":fmt("ROUTE   %.2f KM",std::max(0.f,g.guidance.total-g.routeProgress)/1000),10,faint,0,0,1.1f);
            if(job.hold>0)box(31,122,312*job.hold/1.25f,5,mint);
        }
        V dest=g.guide();float distance=len(dest-g.car.p);
        V loc=renderer.vp.project(ground(dest,g.finishGate()?10.7f:6.f));
        float bearing=wrap(yaw(dest-g.car.p)-g.lookH);
        if(g.finishGate()&&distance<85&&loc.z>0&&fabsf(loc.x)<.72f)return;
        float x=clamp((loc.x+1)*640,392,888),y=clamp((1-loc.y)*400-35,123,338);
        if(loc.z<0)x=bearing>0?888:392;
        box(x-48,y-14,96,28,ink,.93f,5);
        text(x+1,y-6,fmt("%d M",int(distance)),12,white,0,.5f);
        arrow(xy(x,y+30),fabsf(bearing)>1?bearing:pi,1.14f,race?mint:gold);
        if(!race&&g.job.via){
            float turn=g.job.changeHeading;
            box(x-48,y-43,96,27,gold,1,5);
            text(x+2,y-36,turn>0?"RIGHT":"LEFT",12,ink,0,.5f);
        }
        if(race&&g.checkpoint+1<int(g.race().gates.size())){
            auto& path=g.race().path;
            float d=g.race().gates[g.checkpoint];
            float turn=wrap(yaw(path.dir(d+15))-yaw(path.dir(d-15)));
            if(fabsf(turn)>.45f){
                box(x-48,y-43,96,27,pink,1,5);text(x+2,y-36,turn>0?"RIGHT":"LEFT",12,white,0,.5f);
            }
        }
        if(g.countdown>0)title(640,265,fmt("%d",std::min(3,int(ceilf(g.countdown)))),103,white,.5f);
    }
    void garage(Game& g){
        auto& user=g.user;
        Build b=g.preview; int id=b[MODEL],price=user.quote(b);
        box(0,0,391,800,ink,.96f,79);
        box(0,0,414,103,panel,.97f,16);
        logo(44,31,1.58f);title(119,28,"GARAGE",46);
        text(44,125,string(workshops[g.bay].name)+"  /  GARAGE",11,mint,0,0,1.2f);
        text(400,125,fmt("%02d / %02d",id+1,carCount),11,white,0,1);
        for(int i=0;i<PARTS;i++){
            int y=156+i*45;
            bool sel=g.row==i;
            box(32,y,361,40,sel?mint:panel,sel?1:.84f,6);
            text(48,y+14,labels[i],11,sel?ink:faint,0,0,.24f);
            if(i==PRIMARY||i==SECONDARY||(i==GLOW&&b[i])){
                box(182,y+10,19,19,ink,.99f,3);
                box(184,y+12,15,15,rgb(paints[b[i]-(i==GLOW)]),1,3);
            }
            text(278,y+12,partName(b,i),15,sel?ink:white,1,.5f);
            if(sel){text(164,y+13,"<",13,ink);text(373,y+13,">",13,ink);}
            else if(b[i]!=user.builds[id][i])circle(xy(378,y+20),3.7f,gold);
        }
        text(43,634,"BALANCE",11,faint);text(370,631,money(user.wallet),15,gold,0,1);
        text(43,667,"TOTAL",11,faint);text(370,664,money(price),15,price<=user.wallet?white:pink,0,1);
        keycap(43,711,pad?"A":"ENTER",price?"BUY & DRIVE":"DRIVE",mint);
        keycap(244,711,pad?"B":"ESC","CANCEL");
        text(43,761,pad?"D-PAD   SELECT  /  CHANGE":"ARROWS   SELECT  /  CHANGE",10,faint,0,0,.8f);
        box(512,39,415,91,ink,.91f,15);
        title(547,54,cars[id].name,37);
        text(546,104,cars[id].kind,11,mint,0,0,1.2f);
        text(899,104,user.owned[id]?"OWNED":money(cars[id].price),11,gold,0,1);
        if(id>=TAXI){
            box(978,39,251,61,ink,.91f,10);
            text(1111,51,jobNames[id-TAXI],13,gold,0,.5f);
            text(1111,76,pad?"Y  ON THE ROAD TO WORK":"J  ON THE ROAD TO WORK",10,white,0,.5f);
        }
        box(503,670,721,82,ink,.9f,12);
        const char* names[]={"TOP SPEED","ACCEL","HANDLING","BRAKES"};
        float stats[]={topSpeed(b)/400,acceleration(b)/19,handling(b)/1.44f,braking(b)/24};
        for(int i=0;i<4;i++){
            float x=533+i*171;
            text(x,690,i?names[i]:fmt("%d KM/H",int(topSpeed(b))),12);
            box(x-3,718,141,10,blue,.72f,2);
            box(x-3,718,141*clamp(stats[i]),10,mint,1,2);
        }
    }
    void mainMenu(Game& g){
        // Keep the live sunrise and car visible to the right of the navigation.
        box(-182,0,594,800,ink,.88f,121);
        box(414,0,4,800,pink,.97f,121);
        box(425,0,1.5f,800,white,.49f,121);
        logo(65,49,1.22f);
        text(126,58,"SAKURA QUAY    /    JAPAN",11,mint,0,0,1.42f);
        title(57,110,"KAZE",99,white);
        title(93,220,"DRIVE",74,pink);
        for(int i=0;i<3;i++)box(63+i*6,229,4,59,pink,.6f+.13f*i,9);
        const char* names[]={g.hasProgress?"CONTINUE":"START DRIVING","SUNRISE DRIVE","GARAGE","ISLAND MAP","CONTROLS","SETTINGS","QUIT"};
        for(int i=0;i<7;i++){
            int y=336+i*48;bool selected=i==g.titleRow;
            if(selected){
                box(48,y,337,43,mint,1,7);
                text(345,y+12,">",17,ink,1);
            }
            text(72,y+12,names[i],19,selected?ink:white,1,0,.81f);
        }
        keycap(57,706,pad?"A":"ENTER","SELECT",mint);
        keycap(215,706,pad?"D-PAD":"ARROWS","MOVE");
        text(58,764,"KAZE DRIVE    /    04",10,faint,0,0,1.2f);
        box(914,696,326,75,ink,.87f,11);
        text(949,712,"YOUR CAR",10,faint,0,0,1.1f);
        text(945,734,g.car.model().name,20,white,1);
        text(1215,736,money(g.user.wallet),14,gold,0,1);
    }
    void finishBanner(Game& g){
        auto& f=g.finish;
        float age=f.age;
        if(f.duel){
            float x=925+370*(1-smooth(0,.35f,age)+smooth(10.5f,11,age));
            box(x,112,315,144,ink,.96f,9);
            title(x+22,130,f.rank==1?"DUEL WON":"DUEL LOST",29,f.rank==1?mint:pink);
            text(x+21,182,elapsed(f.time),14);
            text(x+287,180,fmt("+%d YEN",f.payout),16,gold,1,1);
            text(x+18,222,fmt("WINS   %d",g.user.duelsWon),12,faint);
            keycap(x+179,215,pad?"B":"ESC","HIDE");
            box(x,253,315*(1-age/11),3,mint);
            return;
        }
        string rank=fmt("%d%s",f.rank,f.rank==1?"ST":f.rank==2?"ND":f.rank==3?"RD":"TH");
        if(age<1.85f){
            float x=640+710*(smooth(1.48f,1.85f,age)-1+smooth(0,.27f,age));
            box(x-169,112,317,79,ink,.9f,16);
            box(x-168,190,317,5,f.rank<=3?gold:pink);
            title(x,128,"FINISH   "+rank,43,f.rank<=3?gold:white,.5f);
            return;
        }
        float x=926+385*(1-smooth(1.85f,2.24f,age)+smooth(10.5f,11,age));
        box(x,96,318,397,ink,.94f);
        box(x,96,318,5,pink);
        title(x+20,118,g.map.races[f.race].name,22);
        text(x+21,156,f.best?"NEW BEST":"RACE TIME",11,mint,0,0,.37f);
        text(x+294,153,elapsed(f.time),14,white,0,1);
        for(int i=0;i<=opponents;i++){
            if(age<2.1f+.092f*i)continue;
            bool player=f.rank==i+1;
            float y=186+32*i;
            V color=player?ink:white;
            if(player)box(x+9,y,299,29,mint);
            text(x+18,y+9,fmt("%02d",i+1),11,color);
            if(player){
                text(x+58,y+9,"YOU",11,ink);
                text(x+291,y+9,elapsed(f.time),11,ink,0,1);
            }else{
                int id=f.order[i-(i>=f.rank)];auto& b=g.bots[id];
                text(x+57,y+8,b.car.model().name,13,white,1);
                string delta=f.gap[id]?fmt("-%d M",f.gap[id]):elapsed(b.arrived);
                text(x+291,y+9,delta,11,faint,0,1);
            }
        }
        text(x+18,394,"PAYOUT",12,faint);
        text(x+293,388,f.payout?"+ "+money(int(f.payout*smooth(2.6f,3.3f,age))):"NO PAYOUT",21,gold,1,1);
        keycap(x+17,443,pad?"Y":"J","REPLAY",mint);
        keycap(x+173,443,pad?"B":"ESC","HIDE");
        box(x,490,318*(1-age/11),3,mint);
    }
    void pause(Game& g){
        box(0,0,1280,800,ink,.5f);
        box(-110,0,562,800,ink,.94f,100);logo(50,43,1.47f);
        title(119,36,"PAUSED",44);
        text(49,105,fmt("ISLAND STAMPS   %d / %d      BEST DRIFT   %d",g.collected(),stampCount,g.user.resume.driftBest),11,mint);
        const char* choices[]={"RESUME","CONTROLS","SETTINGS","VOLUME","RADIO","FPS COUNTER","TIME OF DAY","WEATHER",
                               "ABANDON EVENT","SAVE GAME","SUNRISE HERE","MAIN MENU","DISPLAY","SAVE & QUIT"};
        for(int i=0;i<14;i++){
            bool sel=g.menu==i;int y=136+40*i;
            bool disable=(i==8&&g.activity==ROAM)||((i==6||i==7||i==10)&&g.activity!=ROAM);
            V color=disable?blue:sel?ink:white;
            box(45,y,385,37,sel?mint:panel,1,6);
            text(64,y+11,choices[i],14,color,1);
            string value;
            if(i==2)value=qualityNames[g.user.quality];
            if(i==3)value=fmt("%d",g.user.volume);
            if(i==4)value=stations[g.user.music];
            if(i==5)value=g.user.showFPS?"ON":"OFF";
            if(i==6)value=fmt("%02d:%02d",int(g.timeOfDay),int(modulo(g.timeOfDay,1)*60));
            if(i==7)value=g.rain>.2f?"RAIN":g.mist>.2f?"CLOUDY":"CLEAR";
            if(!value.empty())text(410,y+12,"< "+value+" >",11,color,0,1);
        }
        keycap(49,714,pad?"A":"ENTER","SELECT",mint);
        keycap(239,714,pad?"B":"ESC","RESUME");
        text(50,762,pad?"L3   SAVE GAME":"F5   SAVE GAME",10,faint,0,0,.8f);
    }
    #include "hud_settings.hpp"
    void display(Game& g){
        const auto& d=g.display;
        box(0,0,1280,800,ink,.68f);
        box(253,164,748,459,ink,.95f,29);
        logo(314,206,1.31f);title(387,196,"DISPLAY",45);
        if(d.confirm>0){
            title(640,312,"KEEP THESE SETTINGS?",38,white,.5f);
            text(640,390,fmt("Restoring previous display in %d seconds",int(ceilf(d.confirm))),15,gold,0,.5f);
            box(330,452,605,5,panel);box(330,452,605*d.confirm/12,5,mint);
            keycap(331,521,pad?"A":"ENTER","KEEP",mint);
            keycap(631,521,pad?"B":"ESC","RESTORE");
            return;
        }
        const char* labels[]={"SCREEN MODE","RESOLUTION","APPLY"};
        for(int i=0;i<3;i++){
            bool sel=i==d.row;float y=285+i*67;
            box(316,y,638,56,sel?mint:panel,1,6);
            text(338,y+19,labels[i],17,sel?ink:white,1);
            string value;
            if(!i)value=d.edit.windowed?"WINDOWED":"FULLSCREEN";
            if(i==1)value=d.edit.w?fmt("%d x %d",d.edit.w,d.edit.h):fmt("NATIVE   %d x %d",d.desktop.w,d.desktop.h);
            if(i<2)text(931,y+19,"<   "+value+"   >",15,sel?ink:white,0,1);
        }
        text(325,499,d.failed?"This mode is unavailable. Try a different resolution.":"Apply to preview for 12 seconds. Confirm to save.",13,d.failed?pink:faint);
        keycap(323,553,pad?"A":"ENTER","SELECT",mint);
        keycap(551,553,pad?"D-PAD":"ARROWS","CHANGE");
        keycap(795,553,pad?"B":"ESC","BACK");
    }
    void controls(){
        box(0,0,1280,800,ink,.96f);
        logo(85,67,1.53f);title(162,56,"DRIVER GUIDE",48);
        text(91,152,"ACTION",12,mint);text(591,152,"CONTROLLER",12,mint);text(939,152,"KEYBOARD",12,mint);
        const char* hints[][3]={
            {"Accelerate   /   brake and reverse","RT   /   LT","W   /   S"},
            {"Steer   /   look around","Left stick   /   Right stick","A  D   /   Q E I K"},
            {"Tap while turning, then power out to drift","A","Space"},
            {"Hold for slow motion and tighter steering","RB","Shift"},
            {"Reset on road   /   change camera","LB   /   Right stick click","R   /   C"},
            {"Enter or locate a tuning garage","X","G"},
            {"Island map   /   focus parking","View   /   X","M   /   G"},
            {"Map cursor   /   zoom","Left stick   /   LB RB","WASD   /   Q E"},
            {"Enter a race at the roadside start","X","G   /   Enter"},
            {"Start work in a taxi, bus or refuse truck","Y","J"},
            {"Pause, settings or abandon event","Menu","Esc"},
            {"Navigate menus   /   change values","D-pad up down   /   left right","Arrow keys"},
            {"Select   /   back","A   /   B","Enter   /   Esc"},
            {"Quick save   /   change radio station","L3   /   D-pad Left","F5   /   T"}
        };
        for(int i=0;i<14;i++){
            int y=183+i*34;
            if(i%2==0)box(80,y-10,1120,34,panel);
            text(91,y,hints[i][0],13);text(591,y,hints[i][1],13,gold);text(939,y,hints[i][2],13);
        }
        text(91,675,"Stop inside a gold ring to serve passengers or load bins. Drive through the green gates in order to race.",13,faint);
        keycap(91,728,pad?"B":"ESC","BACK",mint);
    }
    void result(Game& g){
        bool race=g.activity==RACING;
        box(0,0,1280,800,ink,.48f);
        box(294,164,659,463,ink,.96f,63);
        box(357,164,659,9,pink,1,1);
        text(650,213,race?g.race().name:jobNames[g.user.car-TAXI],16,mint,0,.5f,1.9f);
        string label=race?fmt("%d%s PLACE",g.place,g.place==1?"ST":g.place==2?"ND":g.place==3?"RD":"TH"):"JOB COMPLETE";
        title(647,259,label,64,white,.5f);
        string status;
        if(race)status=string(difficulties[g.user.difficulty])+"     /     "+elapsed(g.timer);
        else if(g.user.car==BUS)status=fmt("%d PASSENGERS   X   300 YEN",g.job.delivered);
        else if(g.user.car==TRUCK)status=fmt("%d BINS   X   850 YEN",g.job.delivered);
        else status="FARE TIME   "+elapsed(g.job.clock);
        text(643,351,status,14,faint,0,.5f,1);
        text(640,408,g.earned?"+ "+money(g.earned):"NO PAYOUT",32,gold,1,.5f);
        text(638,464,"BALANCE    "+money(g.user.wallet),14,white,0,.5f);
        keycap(407,547,pad?"A":"ENTER",race?"RACE AGAIN":"NEXT JOB",mint);
        keycap(679,547,pad?"B":"ESC","FREE ROAM");
    }
    void draw(Game& g,Renderer& renderer,float fps){
        pad=g.gamepad;
        if(g.mode==TITLE)mainMenu(g);
        else if(g.mode==DISPLAY)display(g);
        else if(g.mode==GARAGE)garage(g);
        else if(g.mode==MAP)eventMap(g);
        else if(g.mode==EVENT)eventEntry(g);
        else if(g.mode==SETTINGS)settings(g);
        else if(g.mode==PAUSE)pause(g);
        else if(g.mode==HELP)controls();
        else if(g.mode==RESULT)result(g);
        else{
            if(g.rain>0&&!g.car.covered())for(int j=0;j<117+146*g.user.graphics()[PARTICLES];j++){
                V a=xy(modulo(499*j+g.worldTime*161,1280),modulo(197*j+g.worldTime*(784+j),800));
                line(a,a+xy(3,14),1.25f,white,.39f*g.rain);
            }
            if(g.focus||g.car.speed()>52){
                float alpha=g.focus?.59f:smooth(52,85,g.car.speed())*.37f;
                for(int i=0;i<54;i++){
                    V axis=xy(765*cosf(tau*i/54),522*sinf(tau*i/54));
                    float t=modulo(g.worldTime*1.52f+i*8.373f,1);
                    line(xy(640,348)+axis*(.64f+t*.52f),xy(640,348)+axis*(.69f+t*.81f),
                         1.6f,g.focus?mint:white,alpha*t);
                }
            }
            if(g.activity==ROAM){
                location(g);
                int near=g.nearbyRace();
                if(g.tracked>=0){
                    box(35,151,284,52,ink,.92f,7);
                    text(53,161,targetName(g.map,g.tracked),15,mint,1);
                    float left=std::max(0.f,g.guidance.total-g.routeProgress);
                    text(52,183,fmt("%s   /   %.2f KM",g.tracked==waypointId?"PIN":g.tracked>=raceFirst?"START":g.visiting()?"PLACE":"GARAGE",left/1000),10,white,0,0,.6f);
                    V p=g.guidance.atDistance(g.routeProgress+32);
                    arrow(xy(287,177),yaw(p-g.car.p)-g.lookH,1.39f,mint);
                }else if(auto lot=garageFloor(g.car.p)){
                    box(35,151,284,44,ink,.88f,7);
                    text(55,165,lot->name,15,mint,1);
                    text(292,166,lot->floorName(g.car.deck),13,white,0,1);
                }else if(near>=0){
                    box(35,151,276,44,ink,.93f,7);
                    symbol(xy(58,173),raceFirst+near,11);
                    text(79,165,g.map.races[near].name,14,white,1);
                    text(292,166,"START",11,pink,0,1);
                }
            }else navigation(g,renderer);
            weather(g);speed(g);mapDisplay(g,false);
            bool atStart=g.activity==ROAM&&g.nearbyRace()>=0;
            if(atStart){
                box(488,714,308,52,ink,.96f,9);
                box(491,714,310,4,pink);
                keycap(538,731,pad?"X":"G","ENTER RACE",pink);
            }else if(g.activity==ROAM&&g.nearbyShop()>=0&&g.car.speed()>=4){
                box(520,718,240,46,ink,.91f,8);
                keycap(561,729,pad?"X":"G","ENTER GARAGE",mint);
            }
            if(!atStart&&g.car.speed()<4&&g.activity==ROAM){
                bool work=g.user.car>=TAXI;
                float x=work?321:376;
                box(x-18,726,work?638:528,44,ink,.83f,8);
                x=keycap(x,736,pad?"X":"G","GARAGE");
                x=keycap(x,736,pad?"VIEW":"M","MAP");
                x=keycap(x,736,pad?"RB":"SHIFT","FOCUS",mint);
                x=keycap(x,736,pad?"R3":"C","CAMERA");
                if(work)keycap(x,736,pad?"Y":"J","WORK",gold);
            }
            if(g.focus||g.driftLife>0){
                box(502,49,258,55,ink,.9f,11);
                title(640,60,g.focus?"FOCUS":fmt("DRIFT    %d",int(g.drift)),22,g.focus?mint:gold,.5f);
                box(502,99,258*(g.focus?g.charge:clamp(g.driftLife/1.35f)),5,g.focus?mint:pink);
                if(!g.focus)for(float side:{-1.f,1.f})for(int i=0;i<3;i++)
                    box(634+side*(149+i*13),60+i*3,8,35-i*6,i==0?mint:pink,1,12);
            }
        }
        if(g.toastLife>0&&(g.mode==DRIVE||g.mode==GARAGE)){
            float w=textWidth(g.toast,14)+46;
            box(640-w*.5f,164,w,40,ink,.94f,7);
            text(640,177,g.toast,14,gold,0,.5f);
        }
        if(g.mode==DRIVE&&g.finish.visible())finishBanner(g);
        if(g.mode==DRIVE&&(g.dueling()||g.encounter.invite>=0)){
            auto& e=g.encounter;
            auto& other=g.traffic[g.dueling()?e.rival:e.invite].car;
            V a=renderer.vp.project(ground(other.p,other.model().roof+1.23f));
            if(a.z>2&&fabsf(a.x)<.94f&&fabsf(a.y)<.91f)
                arrow(xy((1+a.x)*640,(1-a.y)*400),pi,1.34f,pink);
            if(e.invite>=0){
                box(854,106,389,162,ink,.94f,12);
                box(865,106,389,5,pink);
                text(889,128,"STREET DUEL   /   "+string(other.model().name),13,mint,0,0,.7f);
                title(884,155,"RACE ME?",33);
                keycap(880,211,pad?"Y":"J","ACCEPT",mint);
                keycap(1053,211,pad?"B":"N","DECLINE");
                box(854,265,388*clamp(e.left/9),4,gold);
            }
        }
        if(g.saveNotice>0){
            box(532,10,212,29,ink,.91f,5);
            text(640,19,g.saveOK?"GAME SAVED":"SAVE FAILED",11,g.saveOK?mint:pink,0,.5f,1);
        }
        if(g.user.showFPS){
            box(1158,0,122,24,ink,.87f);
            text(1218,6,fmt("%.1f FPS",fps),11,mint,0,.5f);
        }
        shapes.upload(m,true);
        glUseProgram(prog);
        float sx=2.f/1280,sy=2.f/800,aspect=renderer.width/float(renderer.heightPx);
        if(aspect>1.6f)sx*=1.6f/aspect;
        else sy*=aspect/1.6f;
        uniform(prog,"scale",V{sx,sy,1});
        shapes.draw();
    }
};
