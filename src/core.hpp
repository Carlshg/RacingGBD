#pragma once
#include "platform.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <utility>
#include <cstdarg>
#include <atomic>

using std::vector;
using std::string;
constexpr float pi = 3.14159265f, tau = pi*2;
float sq(float x) {return x*x;}
float clamp(float x,float low=0,float high=1){return std::max(low,std::min(high,x));}
float smooth(float a,float b,float x) {float t=clamp((x-a)/(b-a)); return t*t*(3-2*t);}
float modulo(float x,float y){return x-y*floorf(x/y);}
float wrap(float h){return h-tau*floorf((h+pi)/tau);}
int cycle(int index,int count){return (index+count)%count;}
template<class T> T mix(T a,T b,float t){return a+(b-a)*t;}
template<class T> T damp(T a,T b,float k,float dt){return mix(a,b,1-expf(-dt*k));}
struct V {
    float x=0,y=0,z=0;
    V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
    V operator-()const{return {-x,-y,-z};}
    V operator*(float t)const{return {x*t,y*t,z*t};}
    V operator/(float t)const{return *this*(1/t);}
    V& operator+=(V b){return *this=*this+b;}
    V& operator-=(V b){return *this=*this-b;}
    V& operator*=(float s){return *this=*this*s;}
};
constexpr V up{0,1,0},white{1,1,1};
V flat(float x,float z){return {x,0,z};}
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
float len2(V v){return dot(v,v);}
float len(V v){return sqrtf(len2(v));}
V norm(V v){return v/std::max(.000001f,len(v));}
V fwd(float h){return {sinf(h),0,-cosf(h)};}
V right(float h){return {cosf(h),0,sinf(h)};}
float yaw(V dir){return atan2f(dir.x,-dir.z);}
V rgb(u32 c){return {float(c>>16&255)/255,float(c>>8&255)/255,float(c&255)/255};}
string fmt(const char* format,...){
    char buf[192]; va_list args;va_start(args,format);
    vsnprintf(buf,sizeof(buf),format,args);va_end(args);return buf;
}
struct RNG {
    u32 s=74921;
    u32 next(){s^=s<<13;s^=s>>17;s^=s<<5;return s;}
    int pick(int n){return next()%n;}
    float range(float a,float b){return mix(a,b,(next()&0xffffff)/16777216.f);}
};
struct Mat {
    float a[16]{};
    Mat operator*(const Mat& b)const {
        Mat c;
        for(int i=0;i<4;i++) for(int j=0;j<4;j++) for(int k=0;k<4;k++)
            c.a[4*j+i]+=a[4*k+i]*b.a[4*j+k];
        return c;
    }
    V project(V p)const{
        float w=a[3]*p.x+a[7]*p.y+a[11]*p.z+a[15];
        if(w<=.03f) return {99,99,-1};
        return {(a[0]*p.x+a[4]*p.y+a[8]*p.z+a[12])/w,
                (a[1]*p.x+a[5]*p.y+a[9]*p.z+a[13])/w,w};
    }
};
Mat look(V eye,V dir){
    V f=norm(dir),r=norm(cross(f,up)),u=cross(r,f);
    return {{r.x,u.x,-f.x,0, r.y,u.y,-f.y,0,r.z,u.z,-f.z,0,-dot(eye,r),-dot(eye,u),dot(eye,f),1}};
}
Mat perspective(float fov,float aspect){
    float s=1/tanf(.5f*fov),n=.12f,f=16000;
    return {{s/aspect,0,0,0, 0,s,0,0, 0,0,-(f+n)/(f-n),-1, 0,0,-2*f*n/(f-n),0}};
}

// SDL paths are UTF-8. Use the wide filesystem API for non-ASCII Windows profiles.
#ifdef _WIN32
extern "C" __declspec(dllimport) int MultiByteToWideChar(unsigned,long,const char*,int,wchar_t*,int);
extern "C" __declspec(dllimport) int MoveFileExW(const wchar_t*,const wchar_t*,unsigned long);
std::wstring wide(const char* path){
    int n=MultiByteToWideChar(65001,0,path,-1,nullptr,0);
    std::wstring out(n,0);
    if(n)MultiByteToWideChar(65001,0,path,-1,out.data(),n);
    return out;
}
FILE* openGameFile(const string& path,bool write=false){
    return _wfopen(wide(path.c_str()).c_str(),write?L"wb":L"rb");
}
bool moveGameFile(const string& from,const string& to){
    return MoveFileExW(wide(from.c_str()).c_str(),wide(to.c_str()).c_str(),9)!=0;
}
void removeGameFile(const string& path){_wremove(wide(path.c_str()).c_str());}
#else
FILE* openGameFile(const string& path,bool write=false){return fopen(path.c_str(),write?"wb":"rb");}
bool moveGameFile(const string& from,const string& to){return rename(from.c_str(),to.c_str())==0;}
void removeGameFile(const string& path){remove(path.c_str());}
#endif
