#pragma once
#include "core.hpp"
enum Scan {A=4,C=6,D=7,E=8,G=10,I=12,J=13,K=14,M=16,N=17,Q=20,R=21,S=22,W=26,ENTER=40,ESC=41,
           SPACE=44,F1=58,F2=59,F5=62,F11=68,T=23,AR=79,AL=80,AD=81,AU=82,LCTRL=224,LSHIFT=225,RSHIFT=229};

namespace Bind {
enum Action {Gas,Brake,Left,Right,Hand,Focus,Boost,Reset,Camera,Interact,Map,Work,Decline,
             Save,Radio,LookLeft,LookRight,LookUp,LookDown,Guide,Settings,Count};
constexpr const char* names[]={
    "ACCELERATE","BRAKE / REVERSE","STEER LEFT","STEER RIGHT","HANDBRAKE","FOCUS","NITROUS",
    "RESET ON ROAD","CHANGE CAMERA","GARAGE / RACE","ISLAND MAP","WORK / ACCEPT","DECLINE / HIDE",
    "QUICK SAVE","NEXT STATION","LOOK LEFT","LOOK RIGHT","LOOK UP","LOOK DOWN","DRIVER GUIDE","SETTINGS"
};
// Keep the saved axis codes stable. Raw SDL paddle events (16..19)
// overlap those codes, so translate them before polling or capture.
constexpr int Unbound=-1;
enum Axis {LT=15,RT,LeftX,RightX,UpY,DownY,LookL,LookR,LookU,LookD,R4,L4,R5,L5,PadCount};
static_assert(PadCount<=32);
constexpr int fromButton(int raw){
    return raw>=0&&raw<15?raw:raw>=16&&raw<=19?R4+raw-16:Unbound;
}
constexpr const char* buttons[]={"A","B","X","Y","VIEW","","MENU","L3","R3","LB","RB",
    "D-UP","D-DN","D-L","D-R","LT","RT","LS-L","LS-R","LS-UP","LS-DN","RS-L","RS-R","RS-UP","RS-DN",
    "R4","L4","R5","L5"};
static_assert(sizeof(names)/sizeof(*names)==Count&&sizeof(buttons)/sizeof(*buttons)==PadCount);
inline bool allowed(int dev,int code){
    if(dev)return code>=0&&code<PadCount&&code!=5&&code!=6;
    return code>=4&&code<512&&code!=ESC&&code!=F11;
}
inline string keyName(int code){
    if(code==LSHIFT)return "SHIFT";
    if(code==RSHIFT)return "R.SHFT";
    if(code==LCTRL)return "CTRL";
    if(code==ENTER)return "ENTER";
    if(code==SPACE)return "SPACE";
    string s=SDL_GetScancodeName(code);
    if(s.empty()||s.size()>8)return fmt("KEY %d",code);
    for(char& c:s)if(c>='a'&&c<='z')c-=32;
    return s;
}
struct Layout {
    int code[2][Count]={
        {W,S,A,D,SPACE,LSHIFT,LCTRL,R,C,G,M,J,N,F5,T,Q,E,I,K,F1,F2},
        {RT,LT,LeftX,RightX,2,10,0,9,8,11,4,3,1,7,13,LookL,LookR,LookU,LookD,12,Unbound}
    };
    int toggleFocus=0,toggleNitro=0;
    string name(int action,bool pad)const{
        int c=code[pad][action];
        if(c==Unbound)return "UNBOUND";
        return pad?buttons[c]:keyName(c);
    }
    int find(int device,int input)const{
        if(input==Unbound)return -1;
        for(int i=0;i<Count;i++)if(code[device][i]==input)return i;
        return -1;
    }
    // Preserve the familiar alternate keys unless the driver assigns them.
    int alias(int action)const{
        const int extras[]={AU,AD,AL,AR,0,RSHIFT};
        if(action>Focus||code[0][action]!=Layout().code[0][action])return 0;
        int c=extras[action];
        return c&&find(0,c)<0?c:0;
    }
    int bind(int action,int device,int input){
        int previous=find(device,input);
        if(previous>=0)std::swap(code[device][action],code[device][previous]);
        else code[device][action]=input;
        return previous;
    }
    bool valid()const{
        for(int dev=0;dev<2;dev++)for(int i=0;i<Count;i++)
            if(code[dev][i]!=Unbound&&(!allowed(dev,code[dev][i])||find(dev,code[dev][i])!=i))return false;
        return (toggleFocus==0||toggleFocus==1)&&(toggleNitro==0||toggleNitro==1);
    }
};
}
