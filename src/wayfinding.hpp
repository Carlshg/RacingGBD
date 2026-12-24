#pragma once
#include "map.hpp"
#include "mesh.hpp"

// A gate spans two actual points on the road. Its crossbar follows the
// camber, while the posts tilt with the travel grade along the centreline.
struct RoadGate {
    Basis frame;
    float half;
    RoadGate(V p,V forward){
        V side=cross(forward,up)*7;
        V a=ground(p-side,.02f),b=ground(p+side,.02f);
        V along=ground(p+forward*2)-ground(p-forward*2);
        V x=norm(b-a),y=norm(cross(x,along));
        frame={(a+b)*.5f,x,y,cross(x,y)};
        half=len(b-a)*.5f;
    }
};

// Blend the incoming and outgoing segments at junctions. Keep the line
// in the left lane and ease onto the destination as the route ends.
struct RoadArrow {
    V p,forward;
    float turn;
    RoadArrow(const Path& path,float d){
        float reach=std::min(9.f,std::min(d,path.total-d));
        V center=path.atDistance(d),a=path.atDistance(d-reach),b=path.atDistance(d+reach);
        forward=norm(b-a);
        if(len2(forward)<.5f)forward=path.dir(d,2);
        turn=smooth(.04f,.68f,1-dot(norm(center-a),norm(b-center)));
        p=(a+center*2+b)*.25f-cross(forward,up)*(2.9f*smooth(0,12,path.total-d));
    }
};
inline void routeArrows(Mesh& m,const Path& path,float progress,float time,bool job){
    if(path.total-progress<5)return;
    V base=job?rgb(0xffac14):rgb(0x13eccb),edge=rgb(0x122139);
    // Each face samples the same height field as the asphalt. Shared
    // borders keep the outline, fill and white tip from flickering.
    float end=std::min(path.total-1.6f,progress+192);
    for(float d=ceilf((progress+3)/9)*9;d<end;d+=9){
        RoadArrow a(path,d);
        V f=a.forward,r=cross(f,up);
        float pulse=smooth(.68f,1,cosf(d*.145f-time*4.8f));
        V color=mix(base,white,pulse*.36f);
        float w=1.73f+.42f*a.turn;
        auto at=[&](float x,float z){return ground(a.p+r*x+f*z,.125f);};
        auto chevron=[&](float offset,float scale){
            for(float side:{-1.f,1.f}){
                auto vertex=[&](float u,float v){return at(side*u*w*scale,offset+(v-u*1.67f)*scale);};
                auto band=[&](float front,float back,V tint,int kind){
                    m.quad(vertex(0,front),vertex(.91f,front),vertex(.91f,back),vertex(0,back),tint,kind,up);
                };
                band(1.95f,1.72f,edge,MATTE);
                band(1.72f,1.47f,white,LAMP);
                band(1.47f,.18f,color,BEACON);
                band(.18f,-.08f,edge,MATTE);
                m.quad(vertex(.91f,1.95f),vertex(1,1.95f),vertex(1,-.08f),vertex(.91f,-.08f),edge,MATTE,up);
            }
        };
        chevron(0,1);
        if(a.turn>.4f)chevron(-2.2f,.74f);
    }
}
