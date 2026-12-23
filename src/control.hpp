#pragma once
#include "menu_layout.hpp"
enum Command {ACCEPT,CANCEL,UP,DOWN,LEFT,RIGHT,GARAGE_KEY,MAP_KEY,JOB_KEY,RESET_KEY,CAMERA_KEY,MENU_KEY,GUIDE_KEY,SAVE_KEY,RADIO_KEY,PREVIOUS_TAB,NEXT_TAB,SETTINGS_KEY};
void command(Game& g,Command key){
    auto& user=g.user;
    int x=(key==RIGHT)-(key==LEFT),y=(key==DOWN)-(key==UP);
    bool confirm=key==ACCEPT,back=key==CANCEL||key==MENU_KEY;
    if(key==SETTINGS_KEY){
        if(g.mode==SETTINGS){g.mode=g.optionsBack;g.save();}
        else if(g.mode==DRIVE||g.mode==PAUSE||g.mode==TITLE)g.settings();
        return;
    }
    if(key==SAVE_KEY&&(g.mode==DRIVE||g.mode==PAUSE)){g.save();return;}
    if(key==RADIO_KEY&&g.mode==DRIVE){
        user.music=cycle(user.music+1,4);g.message(string("RADIO   /   ")+stations[user.music]);
        g.save();return;
    }
    switch(g.mode){
    case TITLE:
        g.titleRow=cycle(g.titleRow+y,7);
        if(confirm){
            g.returnMode=TITLE;g.toastLife=0;
            switch(g.titleRow){
            case 0:g.mode=DRIVE;break;
            case 1:g.sunrise();g.mode=DRIVE;break;
            case 2:g.enterShop(g.nearestShop(),true);break;
            case 3:g.openMap();break;
            case 4:g.mode=HELP;g.back=TITLE;break;
            case 5:g.settings();break;
            case 6:g.quit=true;break;
            }
        }
        break;
    case DRIVE:
        g.returnMode=DRIVE;
        if(g.dip.active&&key!=MENU_KEY&&key!=RESET_KEY)return;
        if(g.encounter.invite>=0){
            if(key==JOB_KEY){g.acceptChallenge();return;}
            if(key==CANCEL){g.encounter.dismiss();g.message("CHALLENGE DECLINED",1.3f);return;}
            if(key==GARAGE_KEY||key==MAP_KEY)g.encounter.dismiss();
        }
        if(g.finish.visible()){
            if(key==CANCEL||(!g.gamepad&&key==MENU_KEY)){g.finish.age=-1;return;}
            if(key==JOB_KEY&&!g.finish.duel&&g.finish.age>.65f){g.event=g.finish.race;g.startRace();return;}
            if(key==GARAGE_KEY||key==MAP_KEY)g.finish.age=-1;
            if(key==JOB_KEY)return;
        }
        if(key==MENU_KEY){g.mode=PAUSE;g.menu=0;}
        if(key==GUIDE_KEY){g.mode=HELP;g.back=DRIVE;}
        if(key==RESET_KEY&&g.countdown<=0)g.reset();
        if(key==CAMERA_KEY)g.cam=cycle(g.cam+1,3);
        if(g.activity==ROAM&&(key==GARAGE_KEY||confirm)&&g.nearbyRace()>=0){
            g.prepareRace(g.nearbyRace());return;
        }
        if(key==MAP_KEY){g.toastLife=0;g.openMap();return;}
        if(key==GARAGE_KEY||key==JOB_KEY){
            if(g.activity!=ROAM){g.message("PAUSE TO ABANDON THE CURRENT EVENT");return;}
            g.toastLife=0;
            if(key==GARAGE_KEY){
                int nearby=g.nearbyShop();
                if(nearby>=0)g.enterShop(nearby);
                else g.openMap(true);
            }
            if(key==JOB_KEY)g.startJob();
        }
        break;
    case GARAGE:{
        if(back||key==GARAGE_KEY){g.mode=g.returnMode;g.toastLife=0;break;}
        g.row=cycle(g.row+y,PARTS);
        auto& b=g.preview;int i=g.row;
        if(x){
            g.toastLife=0;
            if(i==MODEL)b=user.builds[cycle(b[MODEL]+x,carCount)];
            else if(i>=ENGINE){
                int first=user.builds[b[MODEL]][i];
                b[i]=first+cycle(b[i]-first+x,4-first);
            }else b[i]=cycle(b[i]+x,counts[i]);
        }
        if(confirm){
            int cost=user.quote(b);
            if(!user.purchase(b)){g.message("NEED "+std::to_string(cost-user.wallet)+" MORE YEN");break;}
            g.car.build=b;g.car.tank=1;g.car.refillDelay=0;
            if(g.previewOnly)g.parkAtShop(g.bay);
            else g.teleport(g.car.p,g.car.h);
            g.mode=DRIVE;g.save();
            g.message(user.car>=TAXI?(g.gamepad?"PRESS Y TO START WORK":"PRESS J TO START WORK"):g.car.model().name);
        }
        break;
    }
    case MAP:{
        auto& a=g.atlas;
        if(back||key==MAP_KEY||(g.directGarage&&key==GARAGE_KEY)){
            g.mode=g.returnMode;break;
        }
        if(x||y)a.stepTo(g.map,xy(x,y));
        if(key==NEXT_TAB||key==PREVIOUS_TAB)a.magnify(g.map,key==NEXT_TAB?1:-1);
        if(key==RESET_KEY||key==SAVE_KEY)a.open(g.map,g.car.p,-1);
        if(key==GARAGE_KEY){
            int next=a.selected>=parkFirst&&a.selected<stuntFirst?cycle(a.selected-parkFirst+1,parkingCount):0;
            a.point(g.map,parkFirst+next);
        }
        if(g.activity!=ROAM){
            if(confirm)g.mode=DRIVE;
            break;
        }
        if(confirm)g.routePin();
        if(key==JOB_KEY&&g.tracked>=0&&(a.selected<0||(a.selected>=stampFirst&&a.selected<raceFirst))){
            g.navigate(-1);break;
        }
        if(key==JOB_KEY&&a.selected>=0){
            if(a.selected<stampFirst){g.returnMode=DRIVE;g.enterShop(a.selected);}
            else if(a.selected>=raceFirst)g.prepareRace(a.selected-raceFirst);
        }
        break;
    }
    case EVENT:
        if(back){g.mode=g.back;break;}
        if(x||y){user.difficulty=cycle(user.difficulty+x+y,3);g.save();}
        if(confirm)g.startRace();
        break;
    case SETTINGS:{
        auto& page=g.options;
        if(back){g.mode=g.optionsBack;g.save();break;}
        if(key==PREVIOUS_TAB||key==NEXT_TAB){page.tab(key==NEXT_TAB?1:-1);break;}
        page.row=cycle(page.row+y,page.rows());
        if(!x&&!confirm)break;
        int step=x?x:1;
        if(!page.page)user.adjustGraphics(page.row,step);
        else if(page.page==1){
            switch(page.row){
                case 0:if(confirm){g.display.begin();g.back=SETTINGS;g.mode=DISPLAY;}break;
                case 1:user.fov=cycle(user.fov+step,5);break;
                case 2:user.shake=!user.shake;break;
                case 3:user.showFPS=!user.showFPS;break;
            }
        }else{
            switch(page.row){
                case 0:user.volume=cycle(user.volume+step,11);break;
                case 1:user.music=cycle(user.music+step,4);break;
                case 2:if(g.activity==ROAM)user.difficulty=cycle(user.difficulty+step,3);break;
                case 3:user.sensitivity=cycle(user.sensitivity+step,5);break;
                case 4:user.tireVolume=cycle(user.tireVolume+step,11);break;
                case 5:if(confirm){g.back=SETTINGS;g.mode=HELP;}break;
            }
        }
        break;
    }
    case PAUSE:{
        if(back){g.mode=DRIVE;break;}
        if(key==JOB_KEY){g.settings();break;}
        if(key==GUIDE_KEY){g.mode=HELP;g.back=PAUSE;break;}
        g.menu=cycle(g.menu+y,Menu::rows(g));
        if(!x&&!confirm)break;
        int step=x?x:1;
        switch(Menu::item(g,g.menu)){
        case Menu::RESUME:if(confirm)g.mode=DRIVE;break;
        case Menu::OPTIONS:g.settings();break;
        case Menu::GUIDE:if(confirm){g.mode=HELP;g.back=PAUSE;}break;
        case Menu::SAVE:if(confirm)g.save();break;
        case Menu::CLOCK:
            g.timeOfDay=modulo(g.timeOfDay+step*3+24,24);g.save();break;
        case Menu::WEATHER:{
            g.changeWeather(step);g.save();break;
        }
        case Menu::DAWN:if(confirm){g.sunrise(false);g.mode=DRIVE;g.save();}break;
        case Menu::ABANDON:if(confirm)g.finishActivity();break;
        case Menu::HOME:if(confirm){
            g.save();g.finishActivity();g.mode=TITLE;g.titleRow=0;g.titleTime=0;
        }break;
        case Menu::QUIT:if(confirm)g.quit=true;break;
        }
        break;
    }
    case DISPLAY:{
        auto& d=g.display;
        if(d.confirm>0){
            if(back)d.restore();
            if(confirm){d.keep(user);g.mode=g.back;g.save();}
        }else if(back)g.mode=g.back;
        else{
            d.row=cycle(d.row+y,3);
            if(confirm&&d.row==2)d.preview();
            else if(confirm||x)d.change(x?x:1);
        }
        break;
    }
    case HELP:if(back||confirm||key==GUIDE_KEY)g.mode=g.back;break;
    case RESULT:
        if(back)g.finishActivity();
        else if(confirm){if(g.activity==RACING)g.startRace();else g.startJob();}
        break;
    }
}
enum Scan {A=4,C=6,D=7,E=8,G=10,I=12,J=13,K=14,M=16,N=17,Q=20,R=21,S=22,W=26,ENTER=40,ESC=41,
           SPACE=44,F1=58,F2=59,F5=62,F11=68,T=23,AR=79,AL=80,AD=81,AU=82,LCTRL=224,LSHIFT=225,RSHIFT=229};
struct Controls {
    SDL_GameController* pad=nullptr;
    SDL_Window* window=nullptr;
    u32 held=0;
    int padID=-1,stickDir=0;
    bool blockHand=false,blockBoost=false,tapHand=false,tapBoost=false,usingMouse=false,showMouse=false;
    float repeat=0;

    float look=0,pitch=0;
    ~Controls(){if(pad)SDL_GameControllerClose(pad);}
    void connect(){
        if(pad&&!SDL_GameControllerGetAttached(pad)){
            SDL_GameControllerClose(pad);pad=nullptr;held=0;padID=-1;stickDir=0;tapHand=tapBoost=blockHand=blockBoost=false;
        }
        for(int i=0;!pad&&i<SDL_NumJoysticks();i++)
            if(SDL_IsGameController(i))pad=SDL_GameControllerOpen(i);
        if(pad)padID=SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad));
    }
    bool handDown()const{return tapHand||((held&4)&&!blockHand);}
    bool boostDown()const{return tapBoost||((held&1)&&!blockBoost);}
    void boostPress(Game& g){
        tapBoost=true;
        if(!g.car.build[NITRO]&&!g.dip.active&&g.toastLife<=0)
            g.message("FIT NITROUS AT A TUNING GARAGE",1.6f);
    }
    void keyboard(Game& g,int code){
        static const std::pair<int,Command> keys[]={
            {ESC,MENU_KEY},{N,CANCEL},{ENTER,ACCEPT},{AU,UP},{AD,DOWN},{AR,RIGHT},{AL,LEFT},
            {F2,SETTINGS_KEY},{F5,SAVE_KEY},{T,RADIO_KEY},{G,GARAGE_KEY},{M,MAP_KEY},{J,JOB_KEY},{C,CAMERA_KEY},{R,RESET_KEY},{F1,GUIDE_KEY}};
        if(g.mode==MAP||g.mode==SETTINGS){
            if(code==Q||code==45){command(g,PREVIOUS_TAB);return;}
            if(code==E||code==46){command(g,NEXT_TAB);return;}
        }
        if(code==SPACE&&g.mode==DRIVE)tapHand=true;
        if(code==LCTRL&&g.mode==DRIVE)boostPress(g);
        if(code==F11&&g.mode!=DISPLAY){
            auto& d=g.display;d.begin();d.change(1);
            if(d.apply(d.edit))d.current=d.edit;
            else d.restore();
        }
        for(auto pair:keys)if(pair.first==code)command(g,pair.second);
    }
    float axis(int i)const{
        if(!pad)return 0;
        float raw=SDL_GameControllerGetAxis(pad,i)/32767.f;
        float dead=i>=4?.05f:.15f;
        return copysignf(clamp((fabsf(raw)-dead)/(1-dead)),raw);
    }
    // Dispatch every edge in queue order. Two events in a single frame are
    // still a press and a release. Polling only fills in missed transitions.
    void button(Game& g,int code,bool pressed){
        if(code<0||code>14)return;
        u32 bit=1u<<code;
        if(!pressed){
            held&=~bit;
            if(code==0)blockBoost=false;
            if(code==2)blockHand=false;
            return;
        }
        if(held&bit)return;
        held|=bit;g.gamepad=true;
        static constexpr Command bindings[]={ACCEPT,CANCEL,GARAGE_KEY,JOB_KEY,MAP_KEY,
            CANCEL,MENU_KEY,SAVE_KEY,CAMERA_KEY,RESET_KEY,CANCEL,UP,DOWN,LEFT,RIGHT};
        // Confirming a menu or using X on the map must not consume
        // nitrous or start a drift when the same button is still held.
        if(code==0){
            if(g.mode==DRIVE){boostPress(g);return;}
            blockBoost=true;
        }
        if(code==2){
            if(g.mode==DRIVE){tapHand=true;return;}
            blockHand=true;
        }
        if(code==11&&g.mode==DRIVE){command(g,GARAGE_KEY);return;}
        if((code==9||code==10)&&(g.mode==MAP||g.mode==SETTINGS)){
            command(g,code==9?PREVIOUS_TAB:NEXT_TAB);return;
        }
        if(code==5||code==10)return;
        if(code==13&&g.mode==DRIVE){command(g,RADIO_KEY);return;}
        command(g,bindings[code]);
    }
    void stick(Game& g,float x,float y,float dt){
        if(g.mode==DRIVE||g.mode==MAP){stickDir=0;return;}
        float extent=std::max(fabsf(x),fabsf(y));
        if(extent<.29f){stickDir=0;return;}
        if(extent<.61f)return;
        int direction=fabsf(y)>fabsf(x)?(y<0?UP:DOWN):(x<0?LEFT:RIGHT);
        repeat-=dt;
        if(direction!=stickDir||repeat<=0){
            command(g,Command(direction));repeat=direction==stickDir?.14f:.42f;
            stickDir=direction;
        }
    }
    static V uiCoordinates(int x,int y,int w,int h){
        float unit=std::max(.001f,std::min(w/1280.f,h/800.f));
        return xy(640+(x-w*.5f)/unit,400+(y-h*.5f)/unit);
    }
    void mouse(Game& g,const SDL_Event& evt){
        int w=1280,h=800;
        if(window)SDL_GetWindowSize(window,&w,&h);
        auto& map=g.atlas;
        if(evt.type==0x403){
            if(g.mode!=MAP){
                int y=evt.wheel.y*(evt.wheel.direction==1?-1:1);
                if(y&&(g.mode==GARAGE||g.mode==SETTINGS||g.mode==DISPLAY||g.mode==EVENT))command(g,y>0?LEFT:RIGHT);
                return;
            }
            int delta=evt.wheel.y*(evt.wheel.direction==1?-1:1);
            if(delta)map.magnify(g.map,delta>0?1:-1);
            return;
        }
        bool motion=evt.type==0x400;
        V p=motion?uiCoordinates(evt.motion.x,evt.motion.y,w,h):uiCoordinates(evt.mouse.x,evt.mouse.y,w,h);
        if(!motion&&evt.mouse.button==3){command(g,CANCEL);return;}
        if(!motion&&evt.mouse.button!=1)return;
        auto click=[&](Menu::Rect r){return !motion&&r.has(p);};
        auto rows=[&](int count,int& selected,Menu::Rect (*rect)(int)){
            for(int i=0;i<count;i++){
                auto r=rect(i);
                if(!r.has(p))continue;
                selected=i;
                if(motion)return;
                bool edit=g.mode==GARAGE||(g.mode==DISPLAY&&i<2)||
                    (g.mode==SETTINGS&&!(g.options.page==1&&!i)&&!(g.options.page==2&&i==5));
                if(g.mode==PAUSE){
                    auto item=Menu::item(g,i);
                    edit=item==Menu::CLOCK||item==Menu::WEATHER;
                }
                command(g,edit?(r.previous(p)?LEFT:RIGHT):ACCEPT);
                return;
            }
        };
        if(g.mode!=TITLE&&click(Menu::back)){command(g,CANCEL);return;}
        switch(g.mode){
        case TITLE:
            if(click(Menu::accept))command(g,ACCEPT);
            else rows(7,g.titleRow,Menu::title);
            return;
        case PAUSE:
            if(click(Menu::shortcut))command(g,SETTINGS_KEY);
            else if(click(Menu::accept))command(g,ACCEPT);
            else rows(Menu::rows(g),g.menu,Menu::pause);
            return;
        case SETTINGS:
            for(int i=0;i<3;i++)if(click(Menu::tab(i))){g.options={i,0};return;}
            if(click(Menu::accept))command(g,ACCEPT);
            else rows(g.options.rows(),g.options.row,Menu::setting);
            return;
        case GARAGE:
            if(click(Menu::accept))command(g,ACCEPT);
            else rows(PARTS,g.row,Menu::part);
            return;
        case DISPLAY:
            if(g.display.confirm>0){
                if(click(Menu::keep))command(g,ACCEPT);
                else if(click(Menu::restore))command(g,CANCEL);
            }else if(click(Menu::accept))command(g,ACCEPT);
            else rows(3,g.display.row,Menu::display);
            return;
        case EVENT:
            for(int i=0;i<3;i++)if(click(Menu::difficulty(i))){g.user.difficulty=i;g.save();return;}
            [[fallthrough]];
        case RESULT:
            if(click(Menu::start))command(g,ACCEPT);
            else if(click(Menu::leave))command(g,CANCEL);
            return;
        case MAP:
            if(click({603,738,224,48})){command(g,GARAGE_KEY);return;}
            if(click({836,738,168,48})){command(g,RESET_KEY);return;}
            break;
        default:return;
        }
        if(!motion&&evt.mouse.button==1&&p.x>=42&&p.x<=390){
            if(p.y>=373&&p.y<=409)command(g,ACCEPT);
            if(p.y>=414&&p.y<=454)command(g,JOB_KEY);
            return;
        }
        if(!map.visible(p))return;
        if(motion&&(evt.motion.state&2)){
            V delta=uiCoordinates(0,0,w,h)-uiCoordinates(evt.motion.dx,evt.motion.dy,w,h);
            map.pan(g.map,delta);
        }
        map.pick(p);
        if(!motion&&evt.mouse.button==1)command(g,ACCEPT);
    }
    Input read(Game& g,float dt){
        SDL_Event evt{};
        while(SDL_PollEvent(&evt)){
            if(evt.type==0x100)g.quit=true;
            if(g.mode!=DRIVE&&(evt.type==0x400||evt.type==0x401||evt.type==0x403)){
                g.gamepad=false;usingMouse=true;mouse(g,evt);continue;
            }
            if(evt.type==0x200&&evt.window.event==13&&g.mode==DRIVE){g.mode=PAUSE;g.menu=0;}
            if(evt.type==0x653||evt.type==0x654){
                bool connected=pad!=nullptr;
                connect();g.gamepad=pad;
                if(connected&&!pad&&g.mode==DRIVE)command(g,MENU_KEY);
            }
            if((evt.type==0x651||evt.type==0x652)&&evt.button.which==padID)
                button(g,evt.button.button,evt.type==0x651);
            if(evt.type==0x300&&!evt.key.repeat){
                g.gamepad=false;usingMouse=false;keyboard(g,evt.key.scancode);
            }
        }
        for(int i=0;pad&&i<15;i++)button(g,i,SDL_GameControllerGetButton(pad,i)!=0);
        auto k=SDL_GetKeyboardState(nullptr);
        float steering=axis(0);
        if(held||axis(5)>0||axis(4)>0||fabsf(steering)>.12f||fabsf(axis(1))>.12f)g.gamepad=true;
        if(k[A]||k[D]||k[AL]||k[AR]||k[S]||k[W])g.gamepad=false;
        stick(g,steering,axis(1),dt);
        if(g.mode==MAP){
            V delta=xy(steering+k[D]-k[A],axis(1)+k[S]-k[W]);
            float n=len(delta);
            if(n>.01f)g.atlas.move(g.map,norm(delta)*(dt*clamp(n)*((k[LSHIFT]||k[RSHIFT])?490:252)));
            if(fabsf(axis(2))+fabsf(axis(3))>.01f)g.atlas.pan(g.map,xy(axis(2),axis(3))*dt*410);
        }
        look=clamp(axis(2)+k[E]-k[Q],-1,1);
        pitch=clamp(k[I]-k[K]-axis(3),-1,1);
        if(g.gamepad)usingMouse=false;
        bool wantMouse=g.mode!=DRIVE&&usingMouse;
        if(wantMouse!=showMouse){SDL_ShowCursor(wantMouse);showMouse=wantMouse;}
        if(g.mode!=DRIVE){
            blockHand=held&4;blockBoost=held&1;tapBoost=tapHand=false;
        }
        bool hand=k[SPACE]||handDown();
        // A gentle center gives precise corrections without sacrificing full lock.
        float curve=.72f+.12f*(g.user.sensitivity-2);
        steering*=curve+(1-curve)*fabsf(steering);
        return {std::max(axis(5),float(k[W]||k[AU])),std::max(axis(4),float(k[S]||k[AD])),
               clamp(steering+(k[D]||k[AR])-(k[A]||k[AL]),-1,1),hand,
               bool(k[LSHIFT]||k[RSHIFT]||(held&(1<<10))),bool(k[LCTRL]||boostDown())};
    }
};
