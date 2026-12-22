#pragma once
#include "../src/vehicles.hpp"
#include <cassert>

// No graphics context is required for the mounting and grade checks.
void lampChecks(){
    for(int id=0;id<carCount;id++){
        Car car;car.build=stock(id);
        for(float heading:{0.f,pi,.45f}){
            car.place(flat(-3,-987),heading);
            LampRig ref(car);
            for(float lock:{-1.f,-.5f,.5f,1.f}){
                car.steer=lock;
                LampRig rig(car);
                for(float s:{-1.f,1.f}){
                    V lens=rig.layout.headlamp(s);
                    V mount=rig.body(lens);
                    assert(len(mount-ref.body(ref.layout.headlamp(s)))<.0001f);
                    assert(len(rig.body.z-ref.body.z)<.0001f);
                    V local=rig.worldToBody().project(mount);
                    assert(fabsf(local.x-lens.x)<.001f&&fabsf(local.y-lens.y)<.001f);
                }
            }
            // This road rises several metres in the beam's reach. In
            // chassis coordinates the pavement should stay close to y=0.
            V patch=ground(car.p+fwd(heading)*24);
            assert(fabsf(patch.y-height(car.p))>3);
            assert(fabsf(ref.worldToBody().project(patch).y)<.65f);
            car.pitch=.033f;car.roll=-.08f;
            LampRig tilted(car);
            V forward=tilted.body(tilted.layout.headlamp(1))-tilted.body.z*17;
            assert(fabsf(tilted.worldToBody().project(forward).y-tilted.layout.lightY)<.001f);
        }
        for(const auto& lot:parking){
            car.place(lot.center+flat(64,-13),0,1,1);
            V p=car.p+fwd(car.h)*18;
            V surface=ground(p,lot.rise(p,1,1));
            assert(fabsf(LampRig(car).worldToBody().project(surface).y)<.1f);
        }
    }
    puts("PASS: fixed headlamp mounts, hills, banking and garage grades for all 15 models.");
}

// Cast upwards from the top of the actual tire mesh. A line around the
// side of the wheel alone cannot cover exposed rubber on a low bonnet.
bool paintedAbove(const Mesh& mesh,V p){
    for(size_t i=0;i<mesh.v.size();i+=3){
        if(mesh.v[i].mat!=PAINT)continue;
        V a=mesh.v[i].p,b=mesh.v[i+1].p-a,c=mesh.v[i+2].p-a;
        float area=cross(b,c).y;
        if(fabsf(area)<.000001f)continue;
        float u=cross(p-a,c).y/area,v=cross(b,p-a).y/area;
        if(u>=-.0001f&&v>=-.0001f&&u+v<=1.0001f&&a.y+u*b.y+v*c.y>p.y+.008f)return true;
    }
    return false;
}
void bodyworkChecks(){
    Mesh mesh;
    for(int id=0;id<carCount;id++)for(bool close:{false,true})for(float lock:{-1.f,0.f,1.f}){
        Car car;car.build=stock(id);car.place({},0);car.steer=lock;
        LampRig rig(car);
        mesh.v.clear();vehicle(mesh,car,close);
        int crowns=0,lenses[2]{};
        V sum[2]{};
        for(auto& pt:mesh.v){
            if(pt.mat==HEADLAMP){
                int side=pt.p.x>0;
                sum[side]+=pt.p;lenses[side]++;
            }
            if(pt.mat!=RUBBER||pt.p.y<rig.body.o.y+2*rig.layout.r-.016f)continue;
            assert(paintedAbove(mesh,pt.p));crowns++;
        }
        assert(crowns>=8);
        for(int i:{0,1}){
            assert(lenses[i]);
            V mount=rig.body(rig.layout.headlamp(i?1:-1));
            assert(len(sum[i]/float(lenses[i])-mount)<.0001f);
        }
    }
    puts("PASS: tire crowns and headlamp lenses at both mesh detail levels and three steering angles.");
}
