#pragma once
#include "core.hpp"
#include "playground.hpp"
#include <queue>

// All map and vehicle coordinates are metres. North is -Z.
// Shoreline and road heights are shared by physics and scenery generation.
float height(V p){
    float west=smooth(-520,-1460,p.x)*smooth(400,-640,p.z);
    float north=smooth(-660,-1600,p.z);
    float south=smooth(1360,1880,p.z);
    return north*(117+32*sinf(.008f*p.x)+21*cosf(.011f*p.z))+
        west*(52+15*sinf(.012f*p.z)+13*cosf(.016f*p.x))+
        south*(23+11*sinf(.009f*p.x))+
        10*smooth(545,1140,p.z)*smooth(-900,-500,p.x)*smooth(900,510,p.x);
}
V ground(V p,float offset=0){p.y=height(p)+offset;return p;}
V roadNormal(V p){
    V x=flat(.75f,0),z=flat(0,.75f);
    return norm(cross(ground(p+z)-ground(p-z),ground(p+x)-ground(p-x)));
}
bool water(V p){
    return (p.z>290&&p.z<490) || (p.x>21&&p.x<815&&p.z>=490&&p.z<1230) ||
        fabsf(p.x)>1980||fabsf(p.z)>1980;
}
struct City {
    const char* name;
    int x0,z0,nx,nz;
    int x1()const{return x0+200*nx;}
    int z1()const{return z0+200*nz;}
    bool contains(V p,float pad=0)const{
        return p.x>=x0-pad&&p.x<=x1()+pad&&p.z>=z0-pad&&p.z<=z1()+pad;
    }
};
constexpr City cities[]={{"HIKARI CITY",-600,-600,6,4},{"KASUMI",-1600,800,3,3},{"AOBANE",1000,600,3,4}};
// Concrete apron west of Aobane's industrial block, up to the waterline.
bool portApron(V p,float pad=0){
    return p.x>=815-pad&&p.x<=992+pad&&p.z>=600-pad&&p.z<=800+pad;
}
// The deck spans open water. Keep water() as the actual coastline so
// the sea still renders below the piles and the banks stay in place.
bool pierDeck(V p){
    return (p.x>=22&&p.x<=268&&p.z>=405&&p.z<=540)||
           (p.x>=10&&p.x<=22&&p.z>=494&&p.z<=534);
}
bool pavedArea(V p){
    for(auto& c:cities)if(c.contains(p,14))return true;
    if(pierDeck(p)||portApron(p)||garageFloor(p)||stuntLane(p))return true;
    return p.x>=-15&&p.x<=21&&p.z>=550&&p.z<=1223;
}
const char* district(V p){
    if(pierDeck(p))return "ASAHI PIER";
    if(portApron(p))return "AOBANE PORT";
    for(auto& c:cities) if(c.contains(p,58)) return c.name;
    if(p.z<-680) return "SHIRO PASS";
    if(p.z<290&&p.x<-650) return "MOMIJI HILLS";
    if(p.z<290)return "AOI FIELDS";
    if(p.z<500)return "ASAHI RIVER";
    if(p.z>1450)return "NAGISA COAST";
    if(p.x<-200)return "UME VALLEY";
    return "SAKURA QUAY";
}
struct Workshop {
    const char* name;
    V street;
    float face;
    V outward()const{return -fwd(face);}
    V center()const{return street-outward()*30;}
    V apron()const{return street-outward()*13.7f;}
};
inline const Workshop workshops[]={
    {"SAKURA QUAY",flat(0,1013),-pi/2},
    {"HIKARI WEST",flat(-600,-105),-pi/2},
    {"SHIRO PASS",flat(0,-743),pi/2},
    {"KASUMI",flat(-1600,1210),-pi/2},
    {"UME VALLEY",flat(-600,1070),-pi/2},
    {"NAGISA COAST",flat(520,1400),pi},
    {"AOBANE",flat(1600,1090),pi/2}
};
constexpr int workshopCount=sizeof(workshops)/sizeof(Workshop);
using Line=vector<V>;
Line curve(Line pts){
    Line out;
    pts.insert(pts.begin(),pts.front());pts.push_back(pts.back());
    for(size_t i=1;i+2<pts.size();i++){
        V a=pts[i-1],b=pts[i],c=pts[i+1],d=pts[i+2];
        int n=std::max(3,int(len(c-b)/15));
        for(int j=0;j<n;j++){
            float t=float(j)/n;
            out.push_back((b*2+(c-a)*t+(a*2-b*5+c*4-d)*(t*t)+(b*3-a-c*3+d)*(t*t*t))*.5f);
        }
    }
    out.push_back(pts.back());return out;
}
struct Path {
    Line points;
    vector<float> dist;
    float total=0;
    void add(V p){
        if(!points.empty()){
            float d=len(p-points.back());if(d<.05f)return;total+=d;
        }
        points.push_back(p);dist.push_back(total);
    }
    void append(const Line& line){for(V p:line)add(p);}
    V atDistance(float d)const{
        if(d<=0)return points.front();
        if(d>=total)return points.back();
        size_t i=std::upper_bound(dist.begin(),dist.end(),d)-dist.begin();
        return mix(points[i-1],points[i],(d-dist[i-1])/(dist[i]-dist[i-1]));
    }
    V dir(float d,float span=1)const{return norm(atDistance(d+span)-atDistance(d-span));}
};
enum Type {SPRINT,CIRCUIT};
constexpr const char* events[]={"SPRINT","CIRCUIT"};
struct Race {
    const char* name;
    Type type;
    Path path;
    vector<float> gates;

    Race(const char* title,Type t,Line line): name(title),type(t){
        path.append(line);
        // Keep gates at every junction and break up the long straights.
        float last=0;
        for(size_t i=1;i<path.points.size();i++){
            bool end=i+1==path.points.size();
            float d=path.dist[i];
            bool turn=!end&&dot(norm(path.points[i]-path.points[i-1]),norm(path.points[i+1]-path.points[i]))<.92f;
            if(!turn&&!end&&d-last<65)continue;
            int n=std::max(1,int(ceilf((d-last)/100)));
            for(int j=1;j<=n;j++)gates.push_back(mix(last,d,float(j)/n));
            last=d;
        }
    }
};
struct Road {Line pts;float width;};
struct Segment {V a,b;float half;};
enum SurfaceKind {STRUCTURE,TRUNK,BRUSH};
struct Obstacle {
    V center;float w,d;int deck=0;
    SurfaceKind kind=STRUCTURE;
    u32 leaves=0;
    float trunkHeight=2.3f;
};
struct Surface {float distance=1e5f,edge=1e5f;V center{},dir{};};
constexpr int gridSize=40;
int cell(float x){return std::clamp(int((x+2200)/110),0,gridSize-1);}
int key(V p){return cell(p.z)*gridSize+cell(p.x);}
enum Light {GO,AMBER,STOP};
// Both approaches on one axis share a phase. A short all-red interval
// clears the crossing before the perpendicular pair gets a green.
Light signal(V p,bool alongZ,float time){
    float phase=modulo(time+p.x*.0185f-p.z*.0135f+(alongZ?0:14),28);
    return phase<10?GO:phase<12.5f?AMBER:STOP;
}
bool intersection(V p){
    for(auto& c:cities)if(c.contains(p))return true;
    return false;
}
struct SignalArm {V p;int arm;};
struct Map {
    vector<Road> roads;
    vector<Line> trails;
    vector<Segment> dirt[gridSize*gridSize];
    vector<SignalArm> signals;
    vector<Race> races;
    vector<Path> loops;
    vector<Segment> segments,nearRoad[gridSize*gridSize];
    vector<Obstacle> solid[gridSize*gridSize];
    template<class F> void cells(V low,V high,F fn){
        for(int z=cell(low.z);z<=cell(high.z);z++)
            for(int x=cell(low.x);x<=cell(high.x);x++)fn(z*gridSize+x);
    }
    void block(V p,float w,float d,int deck=0,u32 leaves=0){
        p.y=0;
        V pad=flat(w*.5f+4,d*.5f+4);
        cells(p-pad,p+pad,[&](int i){solid[i].push_back({p,w*.5f,d*.5f,deck,STRUCTURE,leaves});});
    }
    // Home lots and village fences meet cardinal streets. Use the actual
    // rotated endpoints, leaving the gate beside each hedge open.
    void hedge(V a,V b,float thickness,u32 leaves){
        block((a+b)*.5f,std::max(thickness,fabsf(b.x-a.x)),
              std::max(thickness,fabsf(b.z-a.z)),0,leaves);
    }
    void plant(V p,float radius,bool soft,u32 leaves,float trunkHeight=2.3f){
        p.y=0;
        // A continuous capsule includes the ends of the longest bus.
        V pad=flat(radius+8,radius+8);
        cells(p-pad,p+pad,[&](int i){
            solid[i].push_back({p,radius,radius,0,soft?BRUSH:TRUNK,leaves,trunkHeight});
        });
    }
    void road(Line points,float width=15){
        roads.push_back({points,width});
        for(size_t i=1;i<points.size();i++){
            V a=points[i-1],b=points[i];
            Segment s={a,b,width*.5f};segments.push_back(s);
            cells(flat(std::min(a.x,b.x)-44,std::min(a.z,b.z)-44),
                  flat(std::max(a.x,b.x)+44,std::max(a.z,b.z)+44),
                  [&](int j){nearRoad[j].push_back(s);});
        }
    }
    void trail(Line knots){
        trails.push_back(curve(knots));
        auto& line=trails.back();
        for(size_t i=1;i<line.size();i++){
            V a=line[i-1],b=line[i];
            cells(flat(std::min(a.x,b.x)-28,std::min(a.z,b.z)-28),
                  flat(std::max(a.x,b.x)+28,std::max(a.z,b.z)+28),
                  [&](int j){dirt[j].push_back({a,b,4.7f});});
        }
    }
    float trailGap(V p)const{
        float d=1e6f;
        for(auto& s:dirt[key(p)]){
            V axis=s.b-s.a;
            d=std::min(d,len2(p-s.a-axis*clamp(dot(p-s.a,axis)/len2(axis))));
        }
        return sqrtf(d);
    }
    Surface surface(V p,bool nearest=false)const{
        p.y=0; Surface out;
        auto& list=nearest?segments:nearRoad[key(p)];
        for(auto& s:list){
            V d=s.b-s.a;
            V mid=s.a+d*clamp(dot(p-s.a,d)/len2(d));
            float dist=len(mid-p);
            if(dist-s.half<out.edge)out={dist,dist-s.half,mid,norm(d)};
        }
        return out;
    }
    struct Ground {float loose=0,gravel=0;};
    Ground footing(V p)const{
        float loose=smooth(.6f,4.6f,surface(p).edge);
        if(loose==0||pavedArea(p))return {};
        for(auto& shop:workshops){
            V d=p-shop.apron();
            if(fabsf(dot(d,right(shop.face)))<13&&fabsf(dot(d,shop.outward()))<11)return {};
        }
        // Blend through the shoulders to avoid abrupt grip changes.
        return {loose,1-smooth(3.9f,6.f,trailGap(p))};
    }
    // Split roads at actual intersections so navigation follows the street
    // network. The route is computed only on selection or a missed turn.
    Path directions(V from,int destination)const{
        return directions(from,workshops[destination].apron());
    }
    Path directions(V from,V destination)const{
        V start=surface(from,true).center,goal=surface(destination,true).center;
        Line nodes;
        vector<vector<int>> edges;
        auto id=[&](V p){
            for(int i=0;i<int(nodes.size());i++)if(len2(p-nodes[i])<.01f)return i;
            nodes.push_back(p);edges.emplace_back();return int(nodes.size()-1);
        };
        int source=id(start),target=id(goal);
        auto wedge=[](V a,V b){return a.x*b.z-a.z*b.x;};
        for(auto& a:segments){
            V d=a.b-a.a;
            vector<float> cuts{0,1};
            auto insert=[&](V p){
                float t=clamp(dot(p-a.a,d)/len2(d));
                if(len2(a.a+d*t-p)<.005f)cuts.push_back(t);
            };
            insert(start);insert(goal);
            for(auto& b:segments){
                V e=b.b-b.a,delta=b.a-a.a;
                float k=wedge(d,e);
                if(fabsf(k)<.00001f){insert(b.a);insert(b.b);continue;}
                float t=wedge(delta,e)/k,u=wedge(delta,d)/k;
                if(t>0&&t<1&&u>=0&&u<=1)cuts.push_back(t);
            }
            std::sort(cuts.begin(),cuts.end());
            int prev=id(a.a);
            for(float t:cuts){
                int j=id(a.a+d*t);if(prev==j)continue;
                edges[prev].push_back(j);edges[j].push_back(prev);prev=j;
            }
        }
        vector<float> cost(nodes.size(),1e9f);
        vector<int> parent(nodes.size(),-1);
        std::priority_queue<std::pair<float,int>> open;
        open.push({0,source});cost[source]=0;
        while(!open.empty()){
            auto [neg,i]=open.top();open.pop();
            if(i==target)break;
            if(-neg>cost[i])continue;
            for(int j:edges[i]){
                float next=cost[i]+len(nodes[i]-nodes[j]);
                if(next>=cost[j])continue;
                parent[j]=i;cost[j]=next;open.push({-next,j});
            }
        }
        Line reverse;
        for(int i=target;i!=-1;i=parent[i])reverse.push_back(nodes[i]);
        Path path;
        for(auto it=reverse.rbegin();it!=reverse.rend();it++)path.add(*it);
        path.add(destination);
        return path;
    }
    void traffic(Line pts){Path path;path.append(pts);loops.push_back(path);}
    Map(){
        auto P=flat;
        for(auto& c:cities){
            for(int x=c.x0;x<=c.x1();x+=200) road({P(x,c.z0),P(x,c.z1())},x%600?16:21);
            for(int z=c.z0;z<=c.z1();z+=200) road({P(c.x0,z),P(c.x1(),z)},z%400?16:21);
            traffic({P(c.x0,c.z1()),P(c.x0,c.z0),P(c.x1(),c.z0),P(c.x1(),c.z1()),P(c.x0,c.z1())});
            traffic({P(c.x0+200,c.z1()),P(c.x0+200,c.z0+200),P(c.x1(),c.z0+200),P(c.x1(),c.z1()),P(c.x0+200,c.z1())});
        }
        road({P(0,200),P(0,1400)},21);
        road({P(-1000,1400),P(1000,1400)},19);
        road({P(-1000,800),P(0,800)},16);
        road({P(-600,200),P(-600,1400)},16);
        road({P(-1400,800),P(-1400,200),P(-600,200)},19);
        road({P(600,200),P(1200,200),P(1200,600)},19);
        road({P(600,-400),P(1600,-400),P(1600,600)},16);
        road({P(-1400,200),P(-1400,-600),P(-600,-600)},16);
        road({P(-1400,-200),P(-600,-200)},14);
        Line pass=curve({P(-1400,-600),P(-1660,-870),P(-1610,-1100),P(-1220,-1260),P(-1200,-1420),
            P(-1470,-1510),P(-1430,-1700),P(-880,-1790),P(-590,-1540),P(-390,-1610),
            P(-220,-1790),P(180,-1770),P(340,-1560),P(20,-1390),P(0,-1140),P(360,-1010),
            P(690,-1210),P(1120,-1650),P(1490,-1530),P(1310,-1220),P(1130,-930),P(1510,-780),P(1600,-400)});
        road(pass,14);
        Line hill=curve({P(-600,-600),P(-720,-910),P(-510,-1070),P(-630,-1260),P(-900,-1350),P(-880,-1790)});
        road(hill,14);
        road({P(0,-600),P(0,-1140)},18);
        road({P(600,-600),P(690,-1210)},16);
        Line coast=curve({P(-1600,1400),P(-1450,1660),P(-1040,1770),P(-560,1620),P(-310,1720),
            P(140,1840),P(450,1690),P(1040,1730),P(1450,1660),P(1600,1400)});
        road(coast,16);
        road({P(0,1400),P(140,1840)},16);
        Line western=curve({P(-1600,800),P(-1810,550),P(-1810,200),P(-1660,-40),P(-1750,-410),P(-1660,-870)});
        road(western,14);
        // Unpaved shortcuts are kept out of the street GPS and traffic graph.
        trail({P(600,60),P(774,39),P(897,-56),P(974,-46),P(1134,36),P(1301,18),P(1415,113),P(1600,130)});
        trail({P(-1400,74),P(-1250,87),P(-1130,-12),P(-1014,14),P(-874,107),P(-738,85),P(-600,-60)});
        trail({P(0,-828),P(-143,-892),P(-315,-844),P(-487,-913),P(-510,-1070)});
        trail({P(-1400,636),P(-1518,619),P(-1609,548),P(-1661,610),P(-1580,706),P(-1470,800)});
        trail({P(-505,1400),P(-387,1519),P(-186,1552),P(44,1538),P(251,1563),P(435,1510),P(669,1560),P(926,1400)});
        trail({P(872,-400),P(901,-544),P(994,-763),P(926,-942),P(793,-1066),P(690,-1210)});
        traffic({P(0,1400),P(0,0),P(-600,0),P(-600,1400),P(0,1400)});
        traffic({P(1200,1400),P(1200,200),P(0,200),P(0,1400),P(1200,1400)});
        traffic(pass); // completed as a return loop over the city grid
        loops.back().append({P(600,-400),P(600,-600),P(-1400,-600)});
        // Use the city block for the return leg. A direct turn onto the
        // coast road here would require buses to make an acute U-turn.
        traffic(coast);
        loops.back().append({P(1600,1200),P(1400,1200),P(1400,1400),P(-1400,1400),
                             P(-1400,1200),P(-1600,1200),coast.front()});
        // Interior streets, valley and mountain routes, with oncoming lanes.
        for(auto& c:cities){
            float x=c.x0,z=c.z0,w=c.x1(),h=c.z1();
            traffic({P(x,z+200),P(w,z+200),P(w,h-200),P(x,h-200),P(x,z+200)});
            traffic({P(x+200,z),P(w-200,z),P(w-200,h),P(x+200,h),P(x+200,z)});
        }
        traffic({P(-1400,800),P(-1400,200),P(-600,200),P(-600,800),P(-1400,800)});
        traffic({P(-1400,-600),P(-1400,-200),P(-600,-200),P(-600,-600),P(-1400,-600)});
        traffic({P(0,-400),P(0,200),P(1200,200),P(1200,600),P(1600,600),P(1600,-400),P(0,-400)});
        traffic(hill);
        // Return via the continuous western half of the pass.
        for(auto it=std::find_if(pass.rbegin(),pass.rend(),[&](V v){return len2(v-hill.back())<1;});it!=pass.rend();++it)
            loops.back().add(*it);
        loops.back().add(hill.front());
        int count=int(loops.size());
        for(int i=0;i<count;i++)traffic(Line(loops[i].points.rbegin(),loops[i].points.rend()));
        for(auto& c:cities)for(int x=c.x0;x<=c.x1();x+=200)for(int z=c.z0;z<=c.z1();z+=200)
            for(int i=0;i<4;i++){
                V p=P(x,z);
                if(surface(p+fwd(i*pi/2)*26).distance<.5f)signals.push_back({p,i});
            }
        races.emplace_back("REDLINE BAY",SPRINT,Line{P(0,1190),P(0,0),P(600,0),P(600,200),P(1200,200),P(1200,1020)});
        races.emplace_back("HIKARI NIGHTS",CIRCUIT,Line{P(-400,80),P(-400,-400),P(400,-400),P(400,0),P(0,0),P(0,200),P(-400,200),P(-400,80)});
        races.emplace_back("WHITE SUMMIT",SPRINT,pass);
        races.emplace_back("KASUMI LOOP",CIRCUIT,Line{P(-1400,1250),P(-1400,800),P(-1000,800),P(-1000,1400),P(-1600,1400),P(-1600,1000),P(-1400,1000),P(-1400,1250)});
        races.emplace_back("COAST RUN",SPRINT,coast);
        races.emplace_back("MOMIJI SLIDE",SPRINT,hill);
        races.emplace_back("DOCKSIDE",SPRINT,Line{P(1600,1320),P(1600,800),P(1000,800),P(1000,1200),P(1400,1200),P(1400,600),P(1600,600),P(1600,-350)});
        races.emplace_back("CROSS COUNTRY",SPRINT,Line{P(-1000,1400),P(0,1400),P(0,800),P(-600,800),P(-600,-600),P(0,-600),P(0,-1090)});
        // A continuous lap on the outermost through roads. Join Shiro
        // Pass to the western lane at their actual shared bend.
        Line outer={P(1600,-120)};
        for(auto it=pass.rbegin();it!=pass.rend();++it){
            outer.push_back(*it);
            if(len2(*it-western.back())<.01f)break;
        }
        outer.insert(outer.end(),western.rbegin()+1,western.rend());
        outer.insert(outer.end(),coast.begin(),coast.end());
        outer.push_back(outer.front());
        races.emplace_back("ISLAND LOOP",CIRCUIT,outer);
    }
};
