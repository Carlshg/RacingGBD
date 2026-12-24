#pragma once
#include "core.hpp"
#include "settings.hpp"
#include "playground.hpp"
#include <cstddef>
#include <cerrno>
enum Body {COUPE,JEEP,MUSCLE,HATCH,SPORT,PICKUP,GT,RALLY,VAN,EXOTIC,WAGON,HYPER,TAXI,BUS,TRUCK};
struct Model {
    const char* name;
    const char* kind;
    int price;
    float speed,accel,handling,mass,offroad;
    float length,width,roof;
    int paint,second,wing;
};
constexpr Model cars[]={
    // km/h, m/s^2, agility, tonnes, soft ground factor, body dimensions
    {"KAZE RS","STREET COUPE",0,242,9.7f,1,1.4f,.62f,4.52f,1.98f,1.36f,0,1,2},
    {"SUMMIT 4X4","OFF-ROAD",14500,183,7.8f,.86f,2,1,4.4f,2,1.99f,5,1,0},
    {"BISON V8","MUSCLE",23500,269,11,.85f,1.8f,.56f,5,2.1f,1.4f,3,10,1},
    {"MAME S","HOT HATCH",8500,202,9.1f,1.16f,1,.71f,3.8f,1.76f,1.5f,6,2,1},
    {"NEBULA S","SPORTS",35500,281,11.3f,1.1f,1.36f,.56f,4.46f,1.97f,1.24f,7,1,1},
    {"KUMA XL","PICKUP",16700,199,8.5f,.82f,2.32f,.96f,5.55f,2.2f,1.83f,10,1,0},
    {"REI GT","GRAND TOURER",43000,293,11.65f,1,1.72f,.66f,4.88f,2.04f,1.3f,4,9,0},
    {"HAYATE RS","RALLY",28700,233,10.8f,1.18f,1.3f,.93f,4.2f,1.9f,1.5f,9,3,2},
    {"NORU BOX","MINIVAN",11900,181,7.4f,.89f,1.82f,.7f,4.78f,1.94f,2.04f,11,2,0},
    {"ENMA X","SUPERCAR",67000,321,12.9f,1.1f,1.41f,.5f,4.74f,2.16f,1.12f,8,1,3},
    {"SHIKA AWD","WAGON",19300,226,9.2f,1.03f,1.65f,.83f,4.9f,1.95f,1.53f,2,6,1},
    {"RAIJIN 01","HYPERCAR",95000,353,14.2f,1.12f,1.298f,.49f,4.88f,2.17f,1.1f,1,5,3},
    {"HOSHI CAB","TAXI",0,221,9.4f,1.02f,1.6f,.63f,4.86f,1.88f,1.55f,0,1,0},
    {"AOI LINER","CITY BUS",0,119,4.35f,.7f,10,.53f,10.6f,2.51f,3.22f,2,6,0},
    {"ECO HAUL","REFUSE TRUCK",0,135,5.1f,.72f,7.8f,.69f,7.05f,2.5f,3.16f,5,2,0},
};
constexpr int carCount=sizeof(cars)/sizeof(cars[0]);
constexpr u32 paints[]={0xffb514,0x151932,0xf0f6ff,0xe71932,0x7d35ed,0x5fda43,0x00d7bc,0xf9328d,0xff5617,0x1467ed,0x8394ae,0x89dcff};
constexpr const char* paintNames[]={"SOLAR","INK","SNOW","VERMILION","IRIS","LIME","JADE","SAKURA","CITRUS","COBALT","TITANIUM","ICE"};
constexpr const char* wings[]={"CLEAN","LIP","STREET","GT WING"};
constexpr const char* trimNames[]={"GRAPHITE","CHROME","BRONZE","BLACK"};
constexpr const char* patterns[]={"SOLID","TWIN STRIPE","SPORT BAND","TWO TONE"};
constexpr u32 trims[]={0x353c53,0xe7eeff,0xd3984b,0x111222};
constexpr const char* difficulties[]={"EASY","NORMAL","HARD"};
constexpr const char* jobNames[]={"TAXI FARE","BUS ROUTE","WASTE COLLECTION"};
constexpr int raceCount=9;
constexpr const char* driftNames[]={"NEON INK","SAKURA","LIGHTNING","EMBERS","CLEAN"};
enum Part {MODEL,PRIMARY,SECONDARY,LIVERY,WING,TRIM,GLOW,ENGINE,TIRES,BRAKES,NITRO,ART,PARTS};
constexpr const char* labels[]={"VEHICLE","PRIMARY","SECONDARY","LIVERY","SPOILER","TRIM","UNDERGLOW","ENGINE","TIRES","BRAKES","NITROUS","DRIFT ART"};
constexpr int counts[]={carCount,12,12,4,4,4,13,4,4,4,4,5};
constexpr int prices[]={0,450,350,600,950,550,850,2200,1650,1450,1800,350};
struct Build {
    int part[PARTS]{};
    int& operator[](int n){return part[n];}
    int operator[](int n)const{return part[n];}
    V primary()const{return rgb(paints[part[PRIMARY]]);}
    V second()const{return rgb(paints[part[SECONDARY]]);}
    V light()const{return part[GLOW]?rgb(paints[part[GLOW]-1]):V{};}
};
Build stock(int i){
    return {{i,cars[i].paint,cars[i].second,i==MUSCLE?1:i==RALLY?2:0,cars[i].wing,0,i==COUPE?7:0}};
}
float boostSeconds(int stage){return stage?1.5f+stage:0;}
float boostPower(int stage){return stage?6.f+stage*2.f:0;}
float topSpeed(Build b){return cars[b[MODEL]].speed*(1+b[ENGINE]*.043f);}
float acceleration(Build b){return cars[b[MODEL]].accel*(1+b[ENGINE]*.093f);}
float handling(Build b){return cars[b[MODEL]].handling*(1+b[TIRES]*.061f);}
float braking(Build b){return (17.9f-std::min(6.f,cars[b[MODEL]].mass))*(1+b[BRAKES]*.13f);}
string partName(Build b,int i){
    int v=b[i];
    switch(i){
    case MODEL:return cars[v].name;
    case PRIMARY:case SECONDARY:return paintNames[v];
    case WING:return wings[v];
    case TRIM:return trimNames[v];
    case LIVERY:return patterns[v];
    case ART:return driftNames[v];
    case NITRO:return v?fmt("STAGE %d",v):"NONE";
    case GLOW:return v?paintNames[v-1]:"OFF";
    default:return v?fmt("STAGE %d",v):"STOCK";
    }
}
constexpr const char* stations[]={"OFF","PASS FM","COAST FM","NIGHT FM"};
constexpr const char* styles[]={"OFF","EUROBEAT","CITY POP","DRIFT PHONK"};
constexpr const char* tracks[]={"","Redline Ascent","Bayside Drive","After Midnight"};
struct Resume {
    float x=-3,z=1048,h=0,hour=6.58f,weather=0;
    int camera=0,stamps=0,driftBest=0;
};
struct Profile {
    int wallet=6500,car=COUPE,difficulty=1,quality=1,music=0,showFPS=0,volume=7;
    int owned[carCount]{};
    Build builds[carCount];
    float records[raceCount]{};
    int won[raceCount]{},jobs[3]{};
    Resume resume;
    u32 posters=0;
    int displayWidth=0,displayHeight=0,windowed=0,duelsWon=0;
    Graphics custom=presets[DECK];
    int savedDeck=1,savedLink=0,fov=2,shake=1,sensitivity=2;
    int tireVolume=6;
    Bind::Layout controls;
    Graphics graphics()const{return quality==CUSTOM?custom:presets[quality];}
    void adjustGraphics(int row,int step){
        if(!row){quality=cycle(quality+step,CUSTOM+1);return;}
        if(quality!=CUSTOM){custom=graphics();quality=CUSTOM;}
        int& item=custom[row-1];
        item=cycle(item+step,optionCount[row-1]);
    }
    Profile(){for(int i=0;i<carCount;i++){owned[i]=!cars[i].price;builds[i]=stock(i);}}
    int quote(Build b)const{
        int i=b[MODEL],total=owned[i]?0:cars[i].price;
        for(int p=1;p<PARTS;p++){
            int old=builds[i][p];
            if(b[p]==old)continue;
            if(p>=ENGINE&&p<=NITRO){
                for(int n=old+1;n<=b[p];n++)total+=n*prices[p];
            }else total+=prices[p];
        }
        return total;
    }
    bool purchase(Build b){
        int cost=quote(b);
        if(cost>wallet)return false;
        int i=b[MODEL];
        for(int p=ENGINE;p<=NITRO;p++)if(b[p]<builds[i][p])return false;
        wallet-=cost;car=i;owned[i]=1;builds[i]=b;return true;
    }
    void earn(int amount){wallet=std::min(99999999,wallet+amount);}
    bool valid()const{
        if(!controls.valid()||tireVolume<0||tireVolume>10||!custom.valid()||savedDeck<1||savedDeck>3||savedLink<0||savedLink>2||
           fov<0||fov>4||shake<0||shake>1||sensitivity<0||sensitivity>4)return false;
        if(displayWidth<0||displayWidth>32768||displayHeight<0||displayHeight>32768||windowed<0||windowed>1||duelsWon<0)return false;
        if(wallet<0||wallet>99999999||car<0||car>=carCount||!owned[car]||difficulty<0||difficulty>2||
            quality<0||quality>CUSTOM||volume<0||volume>10||music<0||music>3||
            !(fabsf(resume.x)<1981&&fabsf(resume.z)<1981&&fabsf(resume.h)<=pi+.01f&&
              resume.hour>=0&&resume.hour<24&&resume.weather>=0&&resume.weather<240)||
            resume.camera<0||resume.camera>2||resume.stamps<0||resume.stamps>0xfff||resume.driftBest<0)return false;
        for(int i=0;i<carCount;i++){
            if(builds[i][MODEL]!=i)return false;
            for(int j=1;j<PARTS;j++)if(builds[i][j]<0||builds[i][j]>=counts[j])return false;
        }
        return true;
    }
    bool save(const string& path)const{
        if(path.empty()||!valid())return false;
        string tmp=path+".tmp",bak=path+".bak";
        auto f=openGameFile(tmp,true);
        if(!f)return false;
        bool written=fwrite("KZ09",4,1,f)&&fwrite(this,sizeof(Profile),1,f);
        if(fclose(f)!=0||!written){removeGameFile(tmp);return false;}
        // Preserve the last readable profile before replacing the main file.
        Profile old;
        if(old.load(path)&&!moveGameFile(path,bak)){removeGameFile(tmp);return false;}
        return moveGameFile(tmp,path);
    }
    bool load(const string& path){
        if(auto f=openGameFile(path)){
            Profile next;char id[4]{};
            bool ok=fread(id,4,1,f);
            bool oldControls=memcmp(id,"KZ09",4)!=0;
            bool oldRamps=oldControls&&memcmp(id,"KZ08",4)!=0;
            if(ok&&(!oldRamps||!memcmp(id,"KZ07",4)))ok=fread(&next,sizeof(next),1,f);
            else{
                // Pre-09 profiles have eight race slots and no drift art.
                // KZ06 added nitrous and the tire slider after the old fields.
                bool nitro=!memcmp(id,"KZ06",4);
                size_t end=!memcmp(id,"KZ01",4)?offsetof(Profile,resume):
                           !memcmp(id,"KZ02",4)?offsetof(Profile,posters):
                           !memcmp(id,"KZ03",4)?offsetof(Profile,custom):
                           (!memcmp(id,"KZ04",4)||!memcmp(id,"KZ05",4))?offsetof(Profile,tireVolume):
                           nitro?offsetof(Profile,controls):0;
                ok=ok&&end&&fread(&next,offsetof(Profile,builds),1,f);
                for(auto& build:next.builds)ok=ok&&fread(build.part,(nitro?11:10)*sizeof(int),1,f);
                ok=ok&&fread(next.records,sizeof(float),8,f)==8&&fread(next.won,sizeof(int),8,f)==8;
                ok=ok&&fread(reinterpret_cast<unsigned char*>(&next)+offsetof(Profile,jobs),
                             end- offsetof(Profile,jobs),1,f);
            }
            // Version 4 used the slot now occupied by Extreme for Custom.
            if(!memcmp(id,"KZ04",4)&&next.quality==4)next.quality=CUSTOM;
            ok=ok&&next.valid();
            // Retire the old D-right shortcut once. Preserve all custom
            // bindings, including a deliberate reassignment on newer saves.
            if(ok&&oldControls&&next.controls.code[1][Bind::Settings]==14)
                next.controls.bind(Bind::Settings,1,Bind::Unbound);
            // Earlier second ramps pointed south. Rotate a mid-ramp save
            // onto the new grade, keeping height, travel direction and offset.
            if(ok&&oldRamps&&next.savedLink==2){
                auto& r=next.resume;
                if(auto lot=garageFloor(flat(r.x,r.z))){
                    if(cosf(r.h)<0){
                        r.x=2*lot->center.x-r.x;
                        r.h=wrap(r.h+pi);
                    }else r.h=wrap(pi-r.h);
                    r.z=2*lot->center.z+Parking::nearEnd+Parking::farEnd-r.z;
                }
            }
            fclose(f);if(ok)*this=next;
            return ok;
        }
        return false;
    }
};
static_assert(offsetof(Profile,builds)==88&&sizeof(Build)==48,"KZ09 vehicle layout");
static_assert(offsetof(Profile,resume)==892&&offsetof(Profile,posters)==924&&
              offsetof(Profile,custom)==944&&offsetof(Profile,tireVolume)==996&&
              offsetof(Profile,controls)==1000&&sizeof(Profile)==1176,"KZ09 profile layout");
