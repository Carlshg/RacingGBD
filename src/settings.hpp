#pragma once
#include "bindings.hpp"

// Presets pick a complete set. Custom stores the current values separately
// so trying a preset never destroys the driver's previous adjustments.
enum Quality {FAST,DECK,HIGH,ULTRA,EXTREME,CUSTOM};
enum Graphic {SCALE,RANGE,DETAIL,SHADOWS,REFLECTIONS,LIGHTS,PARTICLES,ADAPTIVE,GRAPHIC_COUNT};
constexpr const char* qualityNames[]={"FAST","DECK","HIGH","ULTRA","EXTREME","CUSTOM"};
constexpr const char* optionNames[]={"RENDER SCALE","VIEW DISTANCE","SCENERY DETAIL","SHADOWS","WET REFLECTIONS","LIGHT GLOW","PARTICLES","ADAPTIVE QUALITY"};
constexpr int optionCount[]={7,5,5,4,4,3,4,2};
constexpr int percentages[]={70,80,90,100,125,150,175};
constexpr int distances[]={630,1120,1510,2000,2600};
constexpr int details[]={167,272,389,540,730};
struct Graphics {
    int value[GRAPHIC_COUNT];
    int& operator[](int i){return value[i];}
    int operator[](int i)const{return value[i];}
    bool valid()const{
        for(int i=0;i<GRAPHIC_COUNT;i++)if(value[i]<0||value[i]>=optionCount[i])return false;
        return true;
    }
    string label(int row)const{
        int v=value[row];
        const char* levels[]={"LOW","MEDIUM","HIGH","ULTRA","EXTREME"};
        const char* strength[]={"OFF","STANDARD","HIGH","LIVE"};
        const char* shadows[]={"OFF","CRISP","SOFT","ULTRA SOFT"};
        switch(row){
        case SCALE:return fmt("%d%%",percentages[v]);
        case RANGE:return fmt("%d M",distances[v]);
        case DETAIL:return levels[v];
        case SHADOWS:return shadows[v];
        case REFLECTIONS:case LIGHTS:return strength[v];
        case PARTICLES:return levels[v];
        default:return v?"ON":"OFF";
        }
    }
};
constexpr Graphics extremeGraphics={{5,4,4,3,3,2,3,0}};
constexpr Graphics presets[]={
    {{1,0,0,0,0,0,0,0}},
    extremeGraphics, // Deck starts at Extreme. Adaptive quality is opt-in.
    {{3,2,2,2,2,2,2,0}},
    {{4,3,3,3,2,2,2,0}},
    extremeGraphics
};
static_assert(sizeof(presets)/sizeof(Graphics)==CUSTOM);
struct Options {
    static constexpr int firstBind=2,lastBind=firstBind+Bind::Count-1,visible=9;
    int page=0,row=0,device=0,top=0;
    bool capture=false;
    int swapped=-1,spotify=0;
    int rows()const{return page==0?GRAPHIC_COUNT+1:page==1?4:page==2?7:lastBind+2;}
    bool binding()const{return page==3&&row>=firstBind&&row<=lastBind;}
    void select(int next){
        row=cycle(next,rows());swapped=-1;
        top=std::max(0,std::max(row-visible+1,std::min(top,row)));
    }
    void tab(int step){page=cycle(page+step,4);row=top=0;capture=false;swapped=-1;}
};
