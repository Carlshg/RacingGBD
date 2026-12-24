#pragma once
#include "simulation.hpp"

// All menu coordinates are in the same 1280 x 800 canvas as the HUD.
// Controller focus, mouse hit testing and rendering share these layouts.
namespace Menu {
struct Rect {
    float x,y,w,h;
    bool has(V p)const{return p.x>=x&&p.y>=y&&p.x<x+w&&p.y<y+h;}
    float mid()const{return x+w*.5f;}
    float cy()const{return y+h*.5f;}
    bool previous(V p)const{return p.x>=x+w-244&&p.x<x+w-172;}
};
enum Item {RESUME,OPTIONS,GUIDE,SAVE,CLOCK,WEATHER,DAWN,ABANDON,HOME,QUIT};
inline int rows(const Game& g){return g.activity==ROAM?9:7;}
inline Item item(const Game& g,int row){
    static constexpr Item roam[]={RESUME,OPTIONS,GUIDE,SAVE,CLOCK,WEATHER,DAWN,HOME,QUIT};
    static constexpr Item busy[]={RESUME,OPTIONS,GUIDE,SAVE,ABANDON,HOME,QUIT};
    return g.activity==ROAM?roam[row]:busy[row];
}
inline Rect title(int row){return {52,266.f+61*row,372,56};}
inline Rect pause(int row){return {52,155.f+59*row,399,54};}
inline Rect tab(int i){return {53+184.f*i,114,178,53};}
inline Rect setting(int row){return {53,190.f+53*row,729,50};}
inline Rect part(int row){return {38,130.f+40*row,393,37};}
inline Rect display(int row){return {325,291.f+65*row,630,56};}
inline Rect difficulty(int i){return {244+266.f*i,325,258,54};}
constexpr Rect accept{45,738,230,48},back{1020,738,215,48};
constexpr Rect keep{325,506,296,58},restore{659,506,296,58};
constexpr Rect start{244,565,354,60},leave{679,565,354,60};
constexpr Rect clearBinding{888,600,319,41};
constexpr Rect shortcut{521,738,243,48};
}
