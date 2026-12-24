#pragma once
#include "map.hpp"

constexpr float seaLevel=-2.f;
bool openWater(const Map& map,V p){
    return water(p)&&!pierDeck(p)&&map.surface(p).edge>0;
}

// Straight banks of the river, harbour and four outer coasts. Break the
// west and east shores at the river mouth. Normals point toward dry land.
struct Bank {
    V a,b,inward;
    V nearest(V p)const{
        V axis=b-a;
        return a+axis*clamp(dot(p-a,axis)/len2(axis));
    }
};
inline const Bank banks[]={
    {flat(-1980,290),flat(1980,290),flat(0,-1)},
    {flat(-1980,490),flat(21,490),flat(0,1)},
    {flat(815,490),flat(1980,490),flat(0,1)},
    {flat(21,490),flat(21,1230),flat(-1,0)},
    {flat(815,490),flat(815,1230),flat(1,0)},
    {flat(21,1230),flat(815,1230),flat(0,1)},
    {flat(-1980,-1980),flat(1980,-1980),flat(0,1)},
    {flat(-1980,1980),flat(1980,1980),flat(0,-1)},
    {flat(-1980,-1980),flat(-1980,290),flat(1,0)},
    {flat(-1980,490),flat(-1980,1980),flat(1,0)},
    {flat(1980,-1980),flat(1980,290),flat(-1,0)},
    {flat(1980,490),flat(1980,1980),flat(-1,0)}
};
struct Rescue {V p,dir;};

// Reserve room for the entire vehicle and the first few metres of its
// departure. Search along the bank before increasing the inland setback.
bool clearExit(const Map& map,V p,V dir,float length,float width){
    V side=cross(dir,up);
    float radius=width*.53f+.36f;
    for(float d=-length*.5f;d<length*.5f+6;d+=1.25f){
        V q=p+dir*d;
        if(water(q)||water(q+side*radius)||water(q-side*radius)||garageFloor(q))return false;
        for(auto& obj:map.solid[key(q)]){
            if(obj.kind==BRUSH||obj.deck>0)continue;
            if(fabsf(q.x-obj.center.x)<radius+obj.w&&fabsf(q.z-obj.center.z)<radius+obj.d)return false;
        }
    }
    return true;
}
template<class Available>
Rescue shoreExit(const Map& map,V entry,float length,float width,Available available){
    float best=1e12f;
    Rescue result{flat(-3,1048),flat(0,-1)};
    for(auto& bank:banks){
        V q=bank.nearest(entry);
        float gap=len2(entry-q);
        if(gap>best)continue;
        V along=norm(bank.b-bank.a);
        for(float offset:{10.f,14.f,19.f,28.f}){
            for(int j=0;j<=96;j++){
                float shift=(j%2?-1:1)*((j+1)/2)*1.5f;
                float score=gap+sq(shift)+sq(4*(offset-10));
                if(score>=best)break;
                V anchor=bank.nearest(q+along*shift),p=anchor+bank.inward*offset;
                if(!clearExit(map,p,bank.inward,length,width)||!available(p))continue;
                result={p,bank.inward};best=score;break;
            }
        }
    }
    return result;
}
struct WaterEntry {
    bool active=false,bridge=false;
    V span{},travel{};
    V entry{},out{},splash{};
    float airTime=0,age=-1,fade=0;
    Rescue safe{};
};
