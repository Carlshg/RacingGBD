#pragma once
#include "render.hpp"
#include "menu_layout.hpp"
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
    void arrow(V p,float angle,float scale,V col){
        V f=xy(sinf(angle),-cosf(angle))*scale,r=xy(cosf(angle),sinf(angle))*scale;
        m.alpha=1;
        m.tri(p+f*10,p-r*8-f*8,p-f*4,col);
        m.tri(p+f*10,p-f*4,p+r*8-f*8,col);
    }
    #include "hud_menus.hpp"
    #include "hud_settings.hpp"
    #include "hud_map.hpp"
    #include "hud_drive.hpp"
    void navigation(Game& g,Renderer& renderer){
        bool race=g.activity==RACING;
        eventStatus(g);
        if(g.countdown>0){
            sunriseMark(640,241,59);
            text(640,209,fmt("%d",std::min(3,int(ceilf(g.countdown)))),64,paper,1,.5f);
            return;
        }
        V dest=g.guide();float distance=len(dest-g.car.p);
        V loc=renderer.vp.project(ground(dest,g.finishGate()?10.7f:6.f));
        float bearing=wrap(yaw(dest-g.car.p)-g.lookH);
        if(g.finishGate()&&distance<85&&loc.z>0&&fabsf(loc.x)<.72f)return;
        float x=clamp((loc.x+1)*640,392,888),y=clamp((1-loc.y)*400-35,123,338);
        if(loc.z<0)x=bearing>0?888:392;
        box(x-48,y-14,96,28,navy,.93f);
        text(x+1,y-6,fmt("%d M",int(distance)),12,paper,0,.5f);
        arrow(xy(x,y+30),fabsf(bearing)>1?bearing:pi,1.14f,amber);
        if(!race&&g.job.via){
            float turn=g.job.changeHeading;
            box(x-48,y-43,96,27,amber);
            text(x+2,y-36,turn>0?"RIGHT":"LEFT",12,ink,0,.5f);
        }
        if(race&&g.checkpoint+1<int(g.race().gates.size())){
            auto& path=g.race().path;
            float d=g.race().gates[g.checkpoint];
            float turn=wrap(yaw(path.dir(d+15))-yaw(path.dir(d-15)));
            if(fabsf(turn)>.45f){
                box(x-48,y-43,96,27,amber);text(x+2,y-36,turn>0?"RIGHT":"LEFT",12,ink,0,.5f);
            }
        }

    }
    void finishBanner(Game& g){
        auto& f=g.finish;
        float age=f.age;
        if(f.duel){
            float x=925+370*(1-smooth(0,.35f,age)+smooth(10.5f,11,age));
            box(x,112,315,144,navy,.96f);
            title(x+22,130,f.rank==1?"DUEL WON":"DUEL LOST",29,f.rank==1?amber:sun);
            text(x+21,182,elapsed(f.time),14);
            text(x+287,180,fmt("+%d YEN",f.payout),16,amber,1,1);
            text(x+18,222,fmt("WINS   %d",g.user.duelsWon),12,mist);
            if(!g.hint(Bind::Decline).empty())keycap(x+179,215,g.hint(Bind::Decline),"HIDE");
            box(x,253,315*(1-age/11),3,amber);
            return;
        }
        string rank=fmt("%d%s",f.rank,f.rank==1?"ST":f.rank==2?"ND":f.rank==3?"RD":"TH");
        if(age<1.85f){
            float x=640+710*(smooth(1.48f,1.85f,age)-1+smooth(0,.27f,age));
            box(x-169,112,317,79,navy,.94f);
            box(x-168,190,317,5,f.rank<=3?amber:sun);
            title(x,128,"FINISH   "+rank,43,f.rank<=3?amber:paper,.5f);
            return;
        }
        float x=926+385*(1-smooth(1.85f,2.24f,age)+smooth(10.5f,11,age));
        box(x,96,318,397,navy,.94f);
        box(x,96,318,5,sun);
        title(x+20,118,g.map.races[f.race].name,22);
        text(x+21,156,f.best?"NEW BEST":"RACE TIME",11,amber,0,0,.37f);
        text(x+294,153,elapsed(f.time),14,paper,0,1);
        for(int i=0;i<=opponents;i++){
            if(age<2.1f+.092f*i)continue;
            bool player=f.rank==i+1;
            float y=186+32*i;
            V color=player?ink:paper;
            if(player)box(x+9,y,299,29,amber);
            text(x+18,y+9,fmt("%02d",i+1),11,color);
            if(player){
                text(x+58,y+9,"YOU",11,ink);
                text(x+291,y+9,elapsed(f.time),11,ink,0,1);
            }else{
                int id=f.order[i-(i>=f.rank)];auto& b=g.bots[id];
                text(x+57,y+8,b.car.model().name,13,paper,1);
                string delta=f.gap[id]?fmt("-%d M",f.gap[id]):elapsed(b.arrived);
                text(x+291,y+9,delta,11,mist,0,1);
            }
        }
        text(x+18,394,"PAYOUT",12,mist);
        text(x+293,388,f.payout?"+ "+money(int(f.payout*smooth(2.6f,3.3f,age))):"NO PAYOUT",21,amber,1,1);
        action({x+13,434,144,42},g.hint(Bind::Work),"REPLAY",true);
        action({x+163,434,142,42},g.hint(Bind::Decline),"HIDE");
        box(x,490,318*(1-age/11),3,amber);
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
        else if(g.mode==HELP)controls(g);
        else if(g.mode==RESULT)result(g);
        else if(g.dip.active){
            if(g.dip.age>=0){
                box(511,700,258,47,navy,.94f);
                text(640,714,"RETURNING TO SHORE",17,paper,1,.5f,.6f);
                box(511,744,258*clamp(g.dip.age/1.12f),3,amber);
                box(-1800,-800,5000,2400,ink,smooth(.87f,1.12f,g.dip.age));
            }
        }else{
            if(g.focus||g.car.speed()>52){
                float alpha=g.focus?.59f:smooth(52,85,g.car.speed())*.37f;
                for(int i=0;i<54;i++){
                    V axis=xy(765*cosf(tau*i/54),522*sinf(tau*i/54));
                    float t=modulo(g.worldTime*1.52f+i*8.373f,1);
                    line(xy(640,348)+axis*(.64f+t*.52f),xy(640,348)+axis*(.69f+t*.81f),
                         1.6f,g.focus?amber:paper,alpha*t);
                }
            }
            if(g.activity==ROAM)location(g);
            else navigation(g,renderer);
            weather(g);speed(g);mapDisplay(g,false);driveActions(g);
            if(g.dip.fade>0)box(-1800,-800,5000,2400,ink,smooth(0,.31f,g.dip.fade));
        }
        if(g.toastLife>0&&(g.mode==DRIVE||g.mode==GARAGE)){
            float w=textWidth(g.toast,14)+46;
            drivePanel(640-w*.5f,164,w,40);
            text(640,177,g.toast,14,paper,0,.5f);
        }
        if(g.mode==DRIVE&&g.finish.visible())finishBanner(g);
        if(g.mode==DRIVE&&(g.dueling()||g.encounter.invite>=0)){
            auto& e=g.encounter;
            auto& other=g.traffic[g.dueling()?e.rival:e.invite].car;
            V a=renderer.vp.project(ground(other.p,other.model().roof+1.23f));
            if(a.z>2&&fabsf(a.x)<.94f&&fabsf(a.y)<.91f)
                arrow(xy((1+a.x)*640,(1-a.y)*400),pi,1.34f,sun);
            if(e.invite>=0){
                box(854,106,389,162,navy,.94f);
                box(854,106,389,5,sun);
                text(889,128,"HARD DUEL   /   "+string(other.model().name),13,amber,0,0,.7f);
                title(884,155,"RACE ME?",33);
                action({877,207,158,43},g.hint(Bind::Work),"ACCEPT",true);
                action({1049,207,169,43},g.hint(Bind::Decline),"DECLINE");
                box(854,265,388*clamp(e.left/9),4,amber);
            }
        }
        if(g.saveNotice>0){
            box(532,10,212,29,ink,.91f,5);
            text(640,19,g.saveOK?"GAME SAVED":"SAVE FAILED",11,g.saveOK?amber:sun,0,.5f,1);
        }
        if(g.user.showFPS){
            box(1158,0,122,24,ink,.87f);
            text(1218,6,fmt("%.1f FPS",fps),11,amber,0,.5f);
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
