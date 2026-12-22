#pragma once
#include "fleet.hpp"

struct Display {
    // A zero resolution means the desktop mode. Explicit fullscreen modes
    // are always selected from SDL's list for the current monitor.
    struct Setting {int w=0,h=0;bool windowed=false;};
    SDL_Window* window=nullptr;
    vector<SDL_DisplayMode> modes;
    SDL_DisplayMode desktop{};
    Setting current,edit;
    int row=0;
    float confirm=0;
    bool failed=false;
    void enumerate(){
        modes.clear();
        int screen=window?std::max(0,SDL_GetWindowDisplayIndex(window)):0;
        if(!window||SDL_GetDesktopDisplayMode(screen,&desktop)!=0)desktop={0,1280,800,60,nullptr};
        int count=window?SDL_GetNumDisplayModes(screen):0;
        for(int i=0;i<count;i++){
            SDL_DisplayMode m{};
            if(SDL_GetDisplayMode(screen,i,&m)==0&&m.w>=800&&m.h>=540)modes.push_back(m);
        }
    }
    const SDL_DisplayMode* match(Setting s)const{
        const SDL_DisplayMode* best=nullptr;
        for(auto& m:modes)if(m.w==s.w&&m.h==s.h&&(!best||m.refresh>best->refresh))best=&m;
        return best;
    }
    vector<std::pair<int,int>> choices()const{
        vector<std::pair<int,int>> out;
        if(!edit.windowed)out.emplace_back(0,0);
        else for(auto [w,h]:{std::pair<int,int>{960,540},{1024,576},{1280,720},{1280,800},
                            {1366,768},{1600,900},{1920,1080},{2560,1440},{3840,2160}})
            if(w<=desktop.w&&h<=desktop.h)out.emplace_back(w,h);
        for(auto& m:modes)if(!edit.windowed||(m.w<=desktop.w&&m.h<=desktop.h))out.emplace_back(m.w,m.h);
        if(edit.windowed)out.emplace_back(desktop.w,desktop.h);
        std::sort(out.begin(),out.end());
        out.erase(std::unique(out.begin(),out.end()),out.end());
        return out;
    }
    void begin(){
        enumerate();edit=current;row=0;confirm=0;failed=false;
    }
    void change(int step){
        failed=false;
        if(row==0){
            edit.windowed=!edit.windowed;
            if(edit.windowed&&!edit.w){edit.w=std::min(desktop.w,1280);edit.h=std::min(desktop.h,720);}
            if(!edit.windowed&&!match(edit))edit={};
        }else if(row==1){
            auto list=choices();
            auto found=std::find(list.begin(),list.end(),std::make_pair(edit.w,edit.h));
            auto [w,h]=list[cycle(int(found-list.begin())+step,int(list.size()))];
            edit.w=w;edit.h=h;
        }
    }
    bool apply(Setting s){
        if(!window)return true;
        const auto* mode=match(s);
        if(!s.windowed&&s.w&&!mode)return false;
        int idx=std::max(0,SDL_GetWindowDisplayIndex(window));
        if(SDL_SetWindowFullscreen(window,0)!=0)return false;
        if(SDL_SetWindowDisplayMode(window,s.windowed?nullptr:mode)!=0)return false;
        if(s.windowed){
            SDL_SetWindowSize(window,s.w,s.h);
            SDL_SetWindowPosition(window,0x2fff0000|idx,0x2fff0000|idx);
        }else if(SDL_SetWindowFullscreen(window,s.w?1:SDL_FULLSCREEN_DESKTOP)!=0)return false;
        return true;
    }
    void startup(SDL_Window* w,const Profile& user,bool forceWindow){
        window=w;enumerate();
        Setting s={user.displayWidth,user.displayHeight,bool(user.windowed)};
        if(forceWindow)s={1280,800,true};
        if(s.windowed&&(s.w<640||s.h<480||s.w>desktop.w||s.h>desktop.h)&&!forceWindow)s={};
        if(!s.w&&!s.windowed){current={};return;}
        if(apply(s))current=s;
        else{current={};apply(current);}
    }
    void restore(){
        if(!apply(current)){current={};apply(current);}
        edit=current;confirm=0;
    }
    void preview(){
        if(!apply(edit)){restore();failed=true;return;}
        confirm=12;
    }
    void keep(Profile& user){
        current=edit;confirm=0;
        user.displayWidth=current.w;user.displayHeight=current.h;user.windowed=current.windowed;
    }
    void tick(float dt){
        if(confirm>0&&(confirm-=dt)<=0)restore();
    }
};
