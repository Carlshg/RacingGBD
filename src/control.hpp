#pragma once
#include "simulation.hpp"
enum Command {ACCEPT,CANCEL,UP,DOWN,LEFT,RIGHT,GARAGE_KEY,MAP_KEY,JOB_KEY,RESET_KEY,CAMERA_KEY,MENU_KEY,GUIDE_KEY};
void command(Game& g,Command key){
    auto& user=g.user;
    int x=(key==RIGHT)-(key==LEFT),y=(key==DOWN)-(key==UP);
    bool confirm=key==ACCEPT,back=key==CANCEL||key==MENU_KEY;
    switch(g.mode){
    case DRIVE:
        if(key==MENU_KEY){g.mode=PAUSE;g.menu=0;}
        if(key==GUIDE_KEY){g.mode=HELP;g.back=DRIVE;}
        if(key==RESET_KEY&&g.countdown<=0)g.reset();
        if(key==CAMERA_KEY)g.cam=cycle(g.cam+1,3);
        if(key==GARAGE_KEY||key==MAP_KEY||key==JOB_KEY){
            if(g.activity!=ROAM){g.message("PAUSE TO ABANDON THE CURRENT EVENT");return;}
            g.toastLife=0;
            if(key==GARAGE_KEY){
                int nearby=g.nearbyShop();
                if(nearby>=0)g.enterShop(nearby);
                else{
                    g.shopMap=true;g.mode=MAP;
                    g.selectedShop=g.tracked>=0?g.tracked:g.nearestShop();
                }
            }
            if(key==MAP_KEY){
                g.shopMap=false;int near=g.nearbyRace();
                if(near>=0)g.event=near;
                g.mode=MAP;
            }
            if(key==JOB_KEY)g.startJob();
        }
        break;
    case GARAGE:{
        if(back||key==GARAGE_KEY){g.mode=DRIVE;g.toastLife=0;break;}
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
            g.car.build=b;g.teleport(g.car.p,g.car.h);g.mode=DRIVE;g.save();
            g.message(user.car>=TAXI?(g.gamepad?"PRESS Y TO START WORK":"PRESS J TO START WORK"):g.car.model().name);
        }
        break;
    }
    case MAP:
        if(back||key==MAP_KEY){g.mode=DRIVE;g.shopMap=false;break;}
        if(key==GARAGE_KEY){
            g.shopMap=!g.shopMap;
            g.selectedShop=g.tracked>=0?g.tracked:g.nearestShop();
            break;
        }
        if(g.shopMap){
            g.selectedShop=cycle(g.selectedShop+y,workshopCount);
            if(confirm)g.navigate(g.selectedShop==g.tracked?-1:g.selectedShop);
            if(key==JOB_KEY)g.enterShop(g.selectedShop);
            break;
        }
        g.event=cycle(g.event+y,raceCount);
        user.difficulty=cycle(user.difficulty+x,3);
        if(x)g.save();
        if(confirm)g.startRace();
        break;
    case PAUSE:
        if(back){g.mode=DRIVE;break;}
        g.menu=cycle(g.menu+y,10);
        if(x||confirm){
            int step=x?x:1;
            switch(g.menu){
            case 0:if(confirm)g.mode=DRIVE;break;
            case 1:if(confirm){g.mode=HELP;g.back=PAUSE;}break;
            case 2:user.quality=cycle(user.quality+step,3);break;
            case 3:user.volume=cycle(user.volume+step,11);break;
            case 4:user.music=!user.music;break;
            case 5:user.showFPS=!user.showFPS;break;
            case 6:if(g.activity==ROAM)g.timeOfDay=modulo(g.timeOfDay+step*3+24,24);break;
            case 7:if(g.activity==ROAM){
                int cur=g.rain>.2f?2:g.mist>.2f?1:0;
                int next=cycle(cur+step,3);
                g.weather=next==0?0:next==1?80:124;g.mist=next!=0;g.rain=next==2;
            }break;
            case 8:if(confirm&&g.activity!=ROAM)g.finishActivity();break;
            case 9:if(confirm)g.quit=true;break;
            }
            g.save();
        }
        break;
    case HELP:if(back||confirm||key==GUIDE_KEY)g.mode=g.back;break;
    case RESULT:
        if(back)g.finishActivity();
        else if(confirm){if(g.activity==RACING)g.startRace();else g.startJob();}
        break;
    }
}
enum Scan {A=4,C=6,D=7,E=8,G=10,J=13,M=16,Q=20,R=21,S=22,W=26,ENTER=40,ESC=41,
           SPACE=44,F1=58,F11=68,AR=79,AL=80,AD=81,AU=82,LSHIFT=225,RSHIFT=229};
struct Controls {
    SDL_GameController* pad=nullptr;
    SDL_Window* window;
    u32 held=0;
    bool fullscreen=false;
    float look=0;
    ~Controls(){if(pad)SDL_GameControllerClose(pad);}
    void connect(){
        if(pad&&!SDL_GameControllerGetAttached(pad)){
            SDL_GameControllerClose(pad);pad=nullptr;held=0;
        }
        for(int i=0;!pad&&i<SDL_NumJoysticks();i++)
            if(SDL_IsGameController(i))pad=SDL_GameControllerOpen(i);
    }
    void keyboard(Game& g,int code){
        static const std::pair<int,Command> keys[]={
            {ESC,MENU_KEY},{ENTER,ACCEPT},{AU,UP},{AD,DOWN},{AR,RIGHT},{AL,LEFT},
            {G,GARAGE_KEY},{M,MAP_KEY},{J,JOB_KEY},{C,CAMERA_KEY},{R,RESET_KEY},{F1,GUIDE_KEY}};
        if(code==F11)SDL_SetWindowFullscreen(window,(fullscreen=!fullscreen)?SDL_FULLSCREEN_DESKTOP:0);
        for(auto pair:keys)if(pair.first==code)command(g,pair.second);
    }
    float axis(int i)const{
        if(!pad)return 0;
        float raw=SDL_GameControllerGetAxis(pad,i)/32767.f;
        float dead=i>=4?.05f:.15f;
        return copysignf(clamp((fabsf(raw)-dead)/(1-dead)),raw);
    }
    Input read(Game& g){
        SDL_Event evt{};
        while(SDL_PollEvent(&evt)){
            if(evt.type==0x100)g.quit=true;
            if(evt.type==0x200&&evt.window.event==13&&g.mode==DRIVE)command(g,MENU_KEY);
            if(evt.type==0x653||evt.type==0x654){
                connect();g.gamepad=pad;
                if(!pad&&g.mode==DRIVE)command(g,MENU_KEY);
            }
            if(evt.type==0x300&&!evt.key.repeat){
                g.gamepad=false;keyboard(g,evt.key.scancode);
            }
        }
        u32 down=0;
        for(int i=0;pad&&i<15;i++)if(SDL_GameControllerGetButton(pad,i))down|=1u<<i;
        if(down||axis(5)>0||axis(4)>0||fabsf(axis(0))>.12f)g.gamepad=true;
        const std::pair<int,Command> buttons[]={{0,ACCEPT},{1,CANCEL},{2,GARAGE_KEY},{3,JOB_KEY},{4,MAP_KEY},
            {6,MENU_KEY},{8,CAMERA_KEY},{9,RESET_KEY},{11,UP},{12,DOWN},{13,LEFT},{14,RIGHT}};
        for(auto pair:buttons)if((down&~held)&(1u<<pair.first))command(g,pair.second);
        held=down;
        auto k=SDL_GetKeyboardState(nullptr);
        float steering=axis(0);
        if(k[A]||k[D]||k[AL]||k[AR]||k[S]||k[W])g.gamepad=false;
        look=clamp(axis(2)+k[E]-k[Q],-1,1);
        return {std::max(axis(5),float(k[W]||k[AU])),std::max(axis(4),float(k[S]||k[AD])),
               clamp(steering+(k[D]||k[AR])-(k[A]||k[AL]),-1,1),bool(k[SPACE]||(down&1)),
               bool(k[LSHIFT]||k[RSHIFT]||(down&(1<<10)))};
    }
};
