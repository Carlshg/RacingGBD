#pragma once
#include "core.hpp"

// The same floor plan drives mesh generation, tires, camera and save restores.
// From the south gate, take the right side to reach the next floor.
// The left side returns to street level through its own gate. Both sides
// stack parallel grades, so a link identifies a floor pair, not a lane.
struct Parking {
    enum Site {SKY,MALL,PORT,INN};
    const char* name;V center;float level;Site site;
    static constexpr float front=32,back=-74,gate=86;
    static constexpr float lane=64,halfWidth=10,exitX=-lane;
    static constexpr float nearEnd=8,farEnd=-50,run=nearEnd-farEnd;
    V street()const{return center+flat(0,100);}
    static bool driveway(float x){
        return fabsf(x)<=halfWidth||fabsf(x-exitX)<=halfWidth;
    }
    bool inside(V p)const{
        V q=p-center;
        return q.z>=back&&q.z<=gate&&(q.z>front?driveway(q.x):fabsf(q.x)<=lane+halfWidth);
    }
    static float t(float z){return (nearEnd-z)/run;}
    float rise(V p,int deck=1,int link=0)const{
        float z=p.z-center.z;
        if(link)return level*(link+clamp(t(z)));
        return level*(deck==1?clamp((gate-z)/(gate-front)):float(deck));
    }
    float grade(V p,int deck=1,int link=0)const{
        float z=p.z-center.z;
        if(link)return level/run;
        return deck==1?level/(gate-front)*smooth(front-2,front+2,z)*smooth(gate+2,gate-2,z):0;
    }
    void traverse(V old,V p,int& deck,int& link)const{
        V q=p-center;
        float along=t(q.z);
        if(!link&&fabsf(fabsf(q.x)-lane)<=halfWidth){
            float before=t(old.z-center.z);
            if(deck<3&&before<=0&&along>0)link=deck;
            if(deck>1&&before>=1&&along<1)link=deck-1;
        }
        if(link){
            deck=link+(along>=.5f);
            if(along<=0||along>=1)link=0;
        }
    }
    string floorName(int deck)const{return fmt("%c%d",level>0?'P':'B',deck);}
};
inline const Parking parking[]={
    {"HIKARI SKY PARK",flat(-100,100),8,Parking::SKY},
    {"HIKARI UNDERPASS",flat(300,100),-8,Parking::MALL},
    {"AOBANE ROOFTOP",flat(1300,900),8,Parking::PORT},
    {"KASUMI BASEMENT",flat(-1100,900),-8,Parking::INN}
};
inline const Parking* garageFloor(V p){
    for(auto& lot:parking)if(lot.inside(p))return &lot;
    return nullptr;
}
struct Stunt {
    const char* name;V street;float heading;bool jump;
    V axis()const{return fwd(heading);}
    V at(float d)const{return street+axis()*d;}
    float length(V p)const{return dot(p-street,axis());}
    float side(V p)const{return dot(p-street,right(heading));}
    static constexpr float toe=83,lip=106,poster=118,rise=5.75f;
    bool contains(V p,float pad=0)const{
        float d=length(p);
        return d>=11-pad&&d<=210+pad&&fabsf(side(p))<=8+pad;
    }
};
inline const Stunt stunts[]={
    {"BAY LAUNCH",flat(755,200),0,true},
    {"EAST WIND JUMP",flat(1080,-400),pi,true},
    {"QUARRY FLYOVER",flat(1600,-72),-pi/2,true},
    {"MAPLE JUMP",flat(-980,200),0,true},
    {"RICE FIELD AIR",flat(-600,1015),pi/2,true},
    {"UME VAULT",flat(-840,800),pi,true},
    {"CEDAR BREAK",flat(-1090,-600),pi,false},
    {"COAST BREAK",flat(732,1400),0,false}
};
constexpr int parkingCount=sizeof(parking)/sizeof(*parking);
constexpr int stuntCount=sizeof(stunts)/sizeof(*stunts);
bool stuntLane(V p,float pad=0){
    for(auto& r:stunts)if(r.contains(p,pad))return true;
    return false;
}
