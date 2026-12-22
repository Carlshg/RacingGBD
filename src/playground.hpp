#pragma once
#include "core.hpp"

// Parking blocks have a single two-way street ramp. The outer parapets,
// raised deck and basement opening use the same local coordinates.
struct Parking {
    const char* name;V center;float level;
    V street()const{return center+flat(0,100);}
    bool inside(V p)const{
        V q=p-center;
        return q.z>=-66&&q.z<=86&&fabsf(q.x)<=(q.z>24?10.f:68.f);
    }
    float rise(V p)const{return level*clamp((86-(p.z-center.z))/62);}
    float grade(V p)const{
        float z=p.z-center.z;
        return level/62*smooth(22,26,z)*smooth(88,84,z);
    }
};
inline const Parking parking[]={
    {"HIKARI SKY PARK",flat(-100,100),8},
    {"HIKARI UNDERPASS",flat(300,100),-8},
    {"AOBANE ROOFTOP",flat(1300,900),8},
    {"KASUMI BASEMENT",flat(-1100,900),-8}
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
