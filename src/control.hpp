#pragma once
#include "menu_layout.hpp"
enum Command {ACCEPT,CANCEL,UP,DOWN,LEFT,RIGHT,GARAGE_KEY,MAP_KEY,JOB_KEY,RESET_KEY,CAMERA_KEY,MENU_KEY,GUIDE_KEY,SAVE_KEY,RADIO_KEY,PREVIOUS_TAB,NEXT_TAB,SETTINGS_KEY,CLEAR_BINDING};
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
        user.music=cycle(user.music+1,4);g.message(user.music?string(stations[user.music])+"   /   "+styles[user.music]:"RADIO OFF");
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
            else if(i>=ENGINE&&i<=NITRO){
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
            g.message(user.car>=TAXI&&!g.hint(Bind::Work).empty()?"PRESS "+g.hint(Bind::Work)+" TO START WORK":g.car.model().name);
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
        if(page.capture){if(back)page.capture=false;break;}
        if(key==CLEAR_BINDING&&page.binding()){
            user.controls.bind(page.row-Options::firstBind,page.device,Bind::Unbound);
            page.swapped=-1;
            break;
        }
        if(back){g.mode=g.optionsBack;g.save();break;}
        if(key==PREVIOUS_TAB||key==NEXT_TAB){page.tab(key==NEXT_TAB?1:-1);break;}
        if(y)page.select(page.row+y);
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
        }else if(page.page==2){
            switch(page.row){
                case 0:user.volume=cycle(user.volume+step,11);break;
                case 1:user.music=cycle(user.music+step,4);break;
                case 2:if(g.activity==ROAM)user.difficulty=cycle(user.difficulty+step,3);break;
                case 3:user.sensitivity=cycle(user.sensitivity+step,5);break;
                case 4:user.tireVolume=cycle(user.tireVolume+step,11);break;
                case 5:if(confirm){
                    page.spotify=SDL_OpenURL("https://open.spotify.com/")==0?1:-1;
                    if(page.spotify>0)user.music=0;
                }break;
                case 6:if(confirm){g.back=SETTINGS;g.mode=HELP;}break;
            }
        }else{
            auto& layout=user.controls;
            if(page.row==0)layout.toggleFocus=!layout.toggleFocus;
            else if(page.row==1)layout.toggleNitro=!layout.toggleNitro;
            else if(page.binding()){
                if(x)page.device=1-page.device;
                if(confirm){page.capture=true;page.swapped=-1;}
            }else if(confirm)layout={};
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
struct Controls {
    SDL_GameController* pad=nullptr;
    SDL_Window* window=nullptr;
    u32 held=0,blocked=0;
    bool blockedKeys[512]{},waitStick=false;
    int padID=-1,stickDir=0;
    bool tapHand=false,tapBoost=false,usingMouse=false,showMouse=false;
    float repeat=0;

    float look=0,pitch=0;
    ~Controls(){if(pad)SDL_GameControllerClose(pad);}
    void connect(){
        if(pad&&!SDL_GameControllerGetAttached(pad)){
            SDL_GameControllerClose(pad);pad=nullptr;held=0;padID=-1;stickDir=0;tapHand=tapBoost=false;blocked=0;
        }
        for(int i=0;!pad&&i<SDL_NumJoysticks();i++)
            if(SDL_IsGameController(i))pad=SDL_GameControllerOpen(i);
        if(pad)padID=SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad));
    }
    bool capturing(const Game& g)const{return g.mode==SETTINGS&&g.options.capture;}
    void capture(Game& g,int dev,int code){
        auto& tab=g.options;
        if((!dev&&code==ESC)||(dev&&code==6)){tab.capture=false;return;}
        if(dev!=tab.device||!Bind::allowed(dev,code))return;
        int action=tab.row-Options::firstBind;
        int old=g.user.controls.bind(action,dev,code);
        tab.swapped=old==action?-1:old;
        tab.capture=false;
        waitStick=true;
    }
    void drivePress(Game& g,int action){
        using namespace Bind;
        switch(action){
        case Hand:tapHand=true;return;
        case Focus:
            if(!g.dip.active&&g.countdown<=0&&g.charge>0&&!g.locked)
                g.focusLatch=!g.focusLatch&&g.user.controls.toggleFocus;
            return;
        case Boost:
            if(!g.car.build[NITRO]){
                if(!g.dip.active&&g.toastLife<=0)g.message("FIT NITROUS AT A TUNING GARAGE",1.6f);
            }else if(!g.dip.active&&g.countdown<=0&&g.car.tank>0){
                if(g.user.controls.toggleNitro)g.boostLatch=!g.boostLatch;
                else tapBoost=true;
            }
            return;
        case Reset:command(g,RESET_KEY);return;
        case Camera:command(g,CAMERA_KEY);return;
        case Interact:command(g,GARAGE_KEY);return;
        case Bind::Map:command(g,MAP_KEY);return;
        case Bind::Work:command(g,JOB_KEY);return;
        case Decline:command(g,CANCEL);return;
        case Save:command(g,SAVE_KEY);return;
        case Radio:command(g,RADIO_KEY);return;
        case Guide:command(g,GUIDE_KEY);return;
        case Settings:command(g,SETTINGS_KEY);return;
        }
    }
    void keyboard(Game& g,int code){
        if(code<=0||code>=512)return;
        if(g.mode!=DRIVE)blockedKeys[code]=true;
        if(capturing(g)){capture(g,0,code);return;}
        if(g.mode==SETTINGS&&g.options.binding()&&(code==42||code==76)){
            command(g,CLEAR_BINDING);return; // Backspace or Delete
        }
        if(code==F11&&g.mode!=DISPLAY){
            auto& d=g.display;d.begin();d.change(1);
            if(d.apply(d.edit))d.current=d.edit;
            else d.restore();
            return;
        }
        if(g.mode==DRIVE){
            if(code==ESC){command(g,MENU_KEY);return;}
            auto& b=g.user.controls;
            int action=b.find(0,code);
            if(action<0&&code==b.alias(Bind::Focus))action=Bind::Focus;
            if(action<0&&code==ENTER&&b.code[0][Bind::Interact]==G)command(g,ACCEPT);
            else drivePress(g,action);
            return;
        }
        static const std::pair<int,Command> keys[]={
            {ESC,MENU_KEY},{N,CANCEL},{ENTER,ACCEPT},{AU,UP},{AD,DOWN},{AR,RIGHT},{AL,LEFT},
            {F2,SETTINGS_KEY},{F5,SAVE_KEY},{G,GARAGE_KEY},{M,MAP_KEY},{J,JOB_KEY},{R,RESET_KEY},{F1,GUIDE_KEY}};
        if(g.mode==MAP||g.mode==SETTINGS){
            if(code==Q||code==45){command(g,PREVIOUS_TAB);return;}
            if(code==E||code==46){command(g,NEXT_TAB);return;}
        }
        for(auto pair:keys)if(pair.first==code)command(g,pair.second);
    }
    float axis(int i)const{
        if(!pad)return 0;
        float raw=SDL_GameControllerGetAxis(pad,i)/32767.f;
        float dead=i>=4?.05f:.15f;
        return copysignf(clamp((fabsf(raw)-dead)/(1-dead)),raw);
    }
    float strength(int code)const{
        if(code<0||code>=Bind::PadCount)return 0;
        if(code<Bind::LT||code>=Bind::R4)return (held>>code)&1;
        if(code<=Bind::RT)return std::max(0.f,axis(code-Bind::LT+4));
        int i=code-Bind::LeftX;
        return std::max(0.f,axis(i/2)*(i%2?1:-1));
    }
    // Treat triggers and stick directions as edges for actions and rebinding.
    // Continuous controls read their full range, including small corrections.
    void button(Game& g,int code,bool pressed){
        if(code<0||code>=Bind::PadCount)return;
        u32 bit=1u<<code;
        if(!pressed){held&=~bit;blocked&=~bit;return;}
        if(held&bit)return;
        held|=bit;g.gamepad=true;
        if(g.mode!=DRIVE)blocked|=bit;
        if(capturing(g)){capture(g,1,code);return;}
        if(g.mode==DRIVE){
            if(code==6)command(g,MENU_KEY);
            else drivePress(g,g.user.controls.find(1,code));
            return;
        }
        if(code>=Bind::LT||code==5)return;
        if(code==2&&g.mode==SETTINGS&&g.options.binding()){
            command(g,CLEAR_BINDING);return;
        }
        if((code==9||code==10)&&(g.mode==MAP||g.mode==SETTINGS)){
            command(g,code==9?PREVIOUS_TAB:NEXT_TAB);return;
        }
        if(code==10)return;
        static constexpr Command menuKeys[]={ACCEPT,CANCEL,GARAGE_KEY,JOB_KEY,MAP_KEY,
            CANCEL,MENU_KEY,SAVE_KEY,CAMERA_KEY,RESET_KEY,CANCEL,UP,DOWN,LEFT,RIGHT};
        command(g,menuKeys[code]);
    }
    Input driving(Game& g,const u8* keys){
        const auto& b=g.user.controls;
        auto down=[&](int code){return code>0&&keys[code]&&!blockedKeys[code];};
        auto value=[&](int a){
            if(down(b.code[0][a])||down(b.alias(a))){g.gamepad=false;return 1.f;}
            int code=b.code[1][a];
            return code<0||(blocked&(1u<<code))?0.f:strength(code);
        };
        look=clamp(value(Bind::LookRight)-value(Bind::LookLeft),-1,1);
        pitch=clamp(value(Bind::LookUp)-value(Bind::LookDown),-1,1);
        float steering=value(Bind::Right)-value(Bind::Left);
        float curve=.72f+.12f*(g.user.sensitivity-2);
        steering*=curve+(1-curve)*fabsf(steering);
        return {value(Bind::Gas),value(Bind::Brake),steering,tapHand||value(Bind::Hand)>.42f,
            b.toggleFocus?g.focusLatch:value(Bind::Focus)>.42f,
            b.toggleNitro?g.boostLatch:tapBoost||value(Bind::Boost)>.42f};
    }
    void stick(Game& g,float x,float y,float dt){
        if(g.mode==DRIVE||g.mode==MAP){stickDir=0;return;}
        float extent=std::max(fabsf(x),fabsf(y));
        if(extent<.29f){stickDir=0;waitStick=false;return;}
        if(waitStick||capturing(g))return;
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
        if(capturing(g)){
            if(evt.type==0x401)g.options.capture=false;
            return;
        }
        if(evt.type==0x403){
            if(g.mode!=MAP){
                int y=evt.wheel.y*(evt.wheel.direction==1?-1:1);
                if(y&&g.mode==SETTINGS&&g.options.page==3){
                    command(g,y>0?UP:DOWN);return;
                }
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
                    (g.mode==SETTINGS&&!(g.options.page==1&&!i)&&!(g.options.page==2&&i>=5));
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
            if(g.options.binding()&&click(Menu::clearBinding)){command(g,CLEAR_BINDING);return;}
            for(int i=0;i<4;i++)if(click(Menu::tab(i))){g.options={i,0};return;}
            if(click(Menu::accept))command(g,ACCEPT);
            else if(g.options.page==3){
                auto& page=g.options;
                for(int i=0;i<Options::visible;i++)if(Menu::setting(i).has(p)){
                    page.select(i+page.top);
                    if(page.binding())page.device=p.x>=591;
                    if(!motion)command(g,ACCEPT);
                    return;
                }
            }else rows(g.options.rows(),g.options.row,Menu::setting);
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
                button(g,Bind::fromButton(evt.button.button),evt.type==0x651);
            if(evt.type==0x301&&unsigned(evt.key.scancode)<512)blockedKeys[evt.key.scancode]=false;
            if(evt.type==0x300&&!evt.key.repeat){
                g.gamepad=false;usingMouse=false;keyboard(g,evt.key.scancode);
            }
        }
        for(int i=0;pad&&i<=19;i++){
            int code=Bind::fromButton(i);
            if(code>=0)button(g,code,SDL_GameControllerGetButton(pad,i)!=0);
        }
        for(int i=Bind::LT;pad&&i<Bind::R4;i++)
            button(g,i,strength(i)>((held&(1u<<i))?.26f:.55f));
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
        Input in{};
        if(g.mode==DRIVE)in=driving(g,k);
        else{
            blocked|=held;tapHand=tapBoost=g.boostLatch=g.focusLatch=false;
            for(int code:g.user.controls.code[0])if(code>0&&k[code])blockedKeys[code]=true;
        }
        if(g.gamepad)usingMouse=false;
        bool wantMouse=g.mode!=DRIVE&&usingMouse;
        if(wantMouse!=showMouse){SDL_ShowCursor(wantMouse);showMouse=wantMouse;}
        return in;
    }
};
