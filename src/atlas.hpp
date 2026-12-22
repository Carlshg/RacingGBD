#pragma once
// The full map and the driving HUD use one ID per destination. Pins mark
// street entrances, so navigation never tries to route to a roof.
constexpr int stampFirst=workshopCount,parkFirst=stampFirst+stampCount;
constexpr int stuntFirst=parkFirst+parkingCount,raceFirst=stuntFirst+stuntCount;
constexpr int pinCount=raceFirst+raceCount,waypointId=pinCount;
V targetPoint(const Map& map,int id){
    if(id>=raceFirst)return map.races[id-raceFirst].path.points.front();
    return id<stampFirst?workshops[id].apron():placeTarget(id-stampFirst);
}
const char* targetName(const Map& map,int id){
    if(id==waypointId)return "WAYPOINT";
    if(id>=raceFirst)return map.races[id-raceFirst].name;
    return id<stampFirst?workshops[id].name:placeName(id-stampFirst);
}
const char* targetType(int id){
    if(id<0||id==waypointId)return "CUSTOM PIN";
    if(id<stampFirst)return "GARAGE";
    if(id<parkFirst)return "LANDMARK";
    if(id<stuntFirst)return parking[id-parkFirst].level>0?"PARKING   /   ABOVE GROUND":"PARKING   /   UNDERGROUND";
    if(id<raceFirst)return stunts[id-stuntFirst].jump?"JUMP":"POSTER";
    return "RACE START";
}
V xy(float x,float y){return {x,y,0};}
struct Atlas {
    static constexpr float left=432,right=1248,top=28,bottom=721;
    static constexpr V origin={(left+right)*.5f,(top+bottom)*.5f,0};
    V focus{},cursor=origin;
    std::array<V,pinCount> pins;
    int zoom=0,selected=-1;
    float scale()const{return .163f*(1<<zoom);}
    V screen(V p)const{return origin+xy(p.x-focus.x,p.z-focus.z)*scale();}
    V world(V a)const{return focus+flat(a.x-origin.x,a.y-origin.y)/scale();}
    bool visible(V p,float pad=0)const{
        return p.x>=left+pad&&p.x<=right-pad&&p.y>=top+pad&&p.y<=bottom-pad;
    }
    void pick(V p){
        cursor=xy(clamp(p.x,left+9,right-9),clamp(p.y,top+9,bottom-9));
        float best=19*19;selected=-1;
        for(int i=0;i<pinCount;i++){
            float r=len2(cursor-pins[i]);
            if(visible(pins[i],10)&&r<best){best=r;selected=i;}
        }
    }
    void layout(const Map& map){
        float x=std::max(0.f,2090-(right-left)*.5f/scale());
        float z=std::max(0.f,2090-(bottom-top)*.5f/scale());
        focus=flat(clamp(focus.x,-x,x),clamp(focus.z,-z,z));
        for(int i=0;i<pinCount;i++)pins[i]=screen(targetPoint(map,i));
        // Separate neighboring symbols at overview scale, with a leader
        // back to the exact entrance. Hit testing uses the displaced icons.
        for(int pass=0;pass<14;pass++){
            bool settled=true;
            for(int i=0;i<pinCount;i++)for(int j=0;j<i;j++){
                V delta=pins[i]-pins[j];float d=len2(delta);
                if(d>sq(33.9f))continue;
                settled=false;
                V step=d<.001f?xy(17,0):norm(delta)*((34-sqrtf(d))*.5f);
                pins[i]+=step;pins[j]-=step;
            }
            if(settled)break;
        }
    }
    void point(const Map& map,int i){
        if(!visible(pins[i],24)){
            focus=targetPoint(map,i);layout(map);
        }
        pick(pins[i]);
    }
    void open(const Map& map,V p,int id){
        zoom=0;focus={};layout(map);
        if(id>=0&&id<pinCount)point(map,id);
        else pick(screen(p));
    }
    void magnify(const Map& map,int step){
        int next=std::clamp(zoom+step,0,3);
        if(next==zoom)return;
        int id=selected;V anchor=id>=0?targetPoint(map,id):world(cursor);
        zoom=next;
        focus=anchor-flat(cursor.x-origin.x,cursor.y-origin.y)/scale();
        layout(map);
        if(id>=0)point(map,id);
        else pick(screen(anchor));
    }
    void move(const Map& map,V delta){
        V p=cursor+delta;
        if(zoom){
            V within=xy(clamp(p.x,left+30,right-30),clamp(p.y,top+30,bottom-30));
            V overflow=p-within;
            if(len2(overflow)>.0001f){
                V before=focus;
                focus+=flat(overflow.x,overflow.y)/scale();layout(map);
                p-=xy(focus.x-before.x,focus.z-before.z)*scale();
            }
        }
        pick(p);
    }
    void pan(const Map& map,V delta){
        if(!zoom)return;
        focus+=flat(delta.x,delta.y)/scale();layout(map);pick(cursor);
    }
    void stepTo(const Map& map,V dir){
        int best=-1;float score=1e9f;
        V start=selected<0?cursor:pins[selected];
        for(int i=0;i<pinCount;i++){
            if(i==selected)continue;
            V d=pins[i]-start;
            float along=dot(d,dir);
            if(along<.01f)continue;
            float cost=len2(d)/along;
            if(cost<score){score=cost;best=i;}
        }
        if(best>=0)point(map,best);
    }
};
