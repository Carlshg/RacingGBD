#pragma once
#include "../src/control.hpp"
#include <cassert>
#include "../src/audio.hpp"

// A test driver uses the public throttle, brake and steering inputs. Unlike
// the isolated reward tests, these runs must travel the full routes.
void driveRoutes(const Map* scenery=nullptr){
    Game g;
    if(scenery)g.map=*scenery;
    for(int id=0;id<raceCount;id++){
        g.event=id;
        g.user.difficulty=1;
        g.startRace();
        auto& path=g.race().path;
        float d=0;
        while(g.mode==DRIVE&&g.activity==RACING&&g.timer<600){
            float speed=g.car.speed();
            while(d<path.total-1&&len(g.car.p-path.atDistance(d+1))<len(g.car.p-path.atDistance(d)))d++;
            float t=wrap(yaw(path.atDistance(d+6+.32f*speed)-g.car.p)-g.car.h);
            float goal=46;
            for(int i=1;i<=90;i+=4){
                float p=d+i;
                float diff=dot(path.dir(p-11),path.dir(p+11));
                if(p+11>=path.total)break;
                if(diff<.65f)goal=std::min(goal,sqrtf(100.f+21.f*std::max(0,i-5)));
                else if(diff<.96f)goal=std::min(goal,sqrtf(400.f+24.f*i));
            }
            if(fabsf(t)>1)goal=7;
            Input in={clamp((goal-speed)*1.3f),clamp((speed-goal)*1.1f),clamp(t*2.7f,-1,1)};
            g.tick(1.f/120,in);
        }
        assert(g.mode==DRIVE&&g.finish.visible()&&g.checkpoint==int(g.race().gates.size()));
    }

    for(int id=TAXI;id<=TRUCK;id++){
        Game g; if(scenery)g.map=*scenery; g.user.car=id;g.car.build=stock(id);g.startJob();
        while(g.mode==DRIVE&&g.timer<380){
            auto& c=g.car;auto goal=g.guide();
            float t=wrap(yaw(goal-c.p)-c.h);
            float distance=len(goal-c.p),gap=len(g.destination()-c.p);
            float maxSpeed=20;
            if(g.job.via)maxSpeed=std::min(maxSpeed,sqrtf(std::max(10.f,(distance-19)*14)));
            if(fabsf(t)>.3f)maxSpeed=5;
            if(gap<36)maxSpeed=std::min(maxSpeed,sqrtf(std::max(0.f,(gap-5)*14)));
            if(gap<8)maxSpeed=0;
            float drive=clamp((maxSpeed-c.speed())*2,-1,1);
            Input in={clamp(drive),clamp(-drive),clamp(t*2.7f,-1,1)};
            if(maxSpeed==0&&c.speed()<1)in={};
            g.tick(1.f/120,in);
        }
        assert(g.mode==RESULT&&g.job.done()&&g.earned>0);
    }
}

void exploreChecks(){
    Game g;
    g.teleport(flat(-4,220),0);
    g.mode=TITLE;g.titleRow=2;command(g,ACCEPT);assert(g.mode==GARAGE);
    command(g,CANCEL);assert(g.mode==TITLE&&len2(g.car.p-flat(-4,220))==0);
    g.titleRow=0;command(g,ACCEPT);
    command(g,GARAGE_KEY);assert(g.mode==MAP&&g.atlas.selected==g.nearestShop());
    command(g,GARAGE_KEY);assert(g.mode==DRIVE);
    int balance=g.user.wallet;
    for(int i=0;i<stampCount;i++){
        command(g,MAP_KEY);
        assert(g.mode==MAP);
        g.atlas.point(g.map,stampFirst+i);
        V from=g.car.p;
        command(g,ACCEPT);
        assert(g.mode==DRIVE&&g.visiting()&&len2(g.car.p-from)==0);
        const auto& route=g.guidance;
        assert(len2(route.points.back()-stamps[i].p)<.01f);
        for(float d=0;d<route.total-7;d+=3)assert(g.map.surface(route.atDistance(d)).edge<.1f);
        g.teleport(stamps[i].p,0);g.charge=.2f;g.tick(.01f,{});
        assert(g.visited(i)&&g.tracked==-1&&g.collected()==i+1&&g.charge==1);
        g.tick(.01f,{});assert(g.user.wallet==balance+(i+1)*700);
    }
    V here=g.car.p;command(g,MENU_KEY);g.menu=6;command(g,ACCEPT);
    assert(g.mode==DRIVE&&len2(g.car.p-here)==0&&g.timeOfDay==6.58f);
    assert(!g.finishGate());
    g.startRace();g.checkpoint=g.race().gates.size()-1;
    assert(!g.finishGate());g.countdown=0;assert(g.finishGate());
    auto& path=g.race().path;
    V end=path.points.back();
    g.teleport(end,pi);g.car.v=flat(0,20);
    g.tick(.008f,{});assert(g.finish.visible()&&!g.finishGate());
    int after=g.user.wallet;
    for(int i=0;i<240;i++)g.tick(1.f/120,{.4f});
    assert(g.finish.visible()&&g.activity==ROAM&&len(g.car.p-end)>20);
    for(int i=0;i<1100;i++)g.tick(1.f/120,{});
    assert(!g.finish.visible()&&g.mode==DRIVE&&g.user.wallet==after);

    Audio music;float samples[4096];
    assert(music.loadMusic());
    for(int i=1;i<=3;i++){
        auto& track=music.tracks[i];
        assert(track.pcm.size()>=89*96000&&track.pcm.size()<91*96000);
        for(int j=1;j<i;j++)assert(track.pcm!=music.tracks[j].pcm);
        track.cursor=track.pcm.size()-2;
        float l=0,r=0;track.mixFrame(l,r,1);assert(!track.cursor);
    }
    for(int i=1;i<=4;i++){
        command(g,RADIO_KEY);
        music.station=g.user.music;music.volume=1;
        for(int j=0;j<20;j++)music.fill(samples,2048);
        float peak=0;
        for(float v:samples){assert(std::isfinite(v));peak=std::max(peak,fabsf(v));}
        assert(music.playing==i%4&&(i==4?peak==0:peak>.005f));
    }
    puts("PASS: 12 place routes and one-time rewards, menu toggles, moving race finish and three radio stations.");
}

void revisedChecks(){
    Game g;
    // A very short A press enters once and cannot pull the handbrake.
    Controls controls{};
    g.mode=TITLE;
    controls.button(g,0,true);assert(g.mode==DRIVE&&(controls.blocked&1)&&!controls.tapBoost&&!controls.tapHand);
    controls.button(g,0,false);assert(!(controls.blocked&1));
    controls.button(g,6,true);controls.button(g,6,false);assert(g.mode==PAUSE);
    controls.stick(g,0,1,.016f);assert(g.menu==1);
    controls.stick(g,0,1,.016f);assert(g.menu==1);
    controls.button(g,1,true);controls.button(g,1,false);assert(g.mode==DRIVE);
    controls.button(g,4,true);controls.button(g,4,false);assert(g.mode==MAP);
    controls.button(g,4,true);controls.button(g,4,false);assert(g.mode==DRIVE);
    g.car.build[NITRO]=1;controls.button(g,0,true);assert(controls.tapBoost&&!controls.tapHand);
    controls.button(g,0,false);controls.tapBoost=false;
    controls.button(g,2,true);controls.button(g,2,false);
    assert(g.mode==DRIVE&&controls.tapHand&&!controls.tapBoost);
    g.car.v=flat(0,-24);
    for(int i=0;i<40;i++)g.car.drive(g.map,{.7f,0,.8f},1.f/120,1.f/120,0,false);
    assert(g.car.slip<1&&g.car.h>.25f&&!g.car.drifting());
    for(int i=0;i<48;i++)g.car.drive(g.map,{.87f,0,.8f,i==0},1.f/120,1.f/120,0,false);
    assert(g.car.drifting()&&g.car.slip>6);
    for(int i=0;i<83;i++)g.car.drive(g.map,{1},1.f/120,1.f/120,0,false);
    assert(!g.car.drifting()&&g.car.slip<.5f);
    Car a=g.car,b=g.car;
    a.place(flat(0,0),0);b.place(flat(.6f,-4),0);a.v=flat(0,-32);
    assert(bump(a,b)>30&&b.speed()>10&&a.speed()<25&&fabsf(b.spinKick)>.1f);
    for(auto& city:cities)assert(g.map.footing(flat(city.x0+90,city.z0+90)).loose==0);
    for(auto& workshop:workshops)assert(!g.map.footing(workshop.apron()).loose);
    assert(!g.map.footing(flat(854,702)).loose);
    for(int id:{COUPE,JEEP,RALLY,HYPER,BUS}){
        auto cruise=[&](V at){
            a.build=stock(id);a.place(at,0);
            for(int i=0;i<60*60;i++){
                a.p=at; // Compare steady speed on the same flat patch.
                a.drive(g.map,{1},1.f/60,1.f/60,0,false);
            }
            return a.speed()*3.6f;
        };
        float road=cruise(flat(0,0)),grass=cruise(flat(760,-70)),trail=cruise(flat(897,-56));
        printf("%s asphalt / grass / gravel: %.1f / %.1f / %.1f km/h\n",a.model().name,road,grass,trail);
        assert(grass>road*.74f&&grass<road*.97f&&trail>grass&&trail>road*.88f&&trail<road);
        assert(fabsf(road-cruise(flat(-500,100)))<.05f);
        if(id==COUPE){
            a.p=flat(760,-70);float v=a.speed();
            a.drive(g.map,{1},1.f/60,1.f/60,0,false);
            assert(a.speed()>v-.1f);
        }
    }
    assert(g.traffic.size()>350);
    g.startRace();g.countdown=0;
    Bot& rival=g.bots.front();
    g.teleport(rival.car.p-flat(0,-4),0);g.car.v=flat(0,-32);
    g.tick(.008f,{});assert(rival.car.speed()>9&&rival.stun>0);
    V after=rival.car.p;
    g.tick(.008f,{});assert(len(rival.car.p-after)>.05f);
    g.finishActivity();g.teleport(stamps[0].p,0);g.tick(.01f,{});
    assert(g.collected()==1);int paid=g.user.wallet;g.tick(.01f,{});assert(g.user.wallet==paid);
    g.teleport(g.cones[0].p,0);g.car.v=flat(0,-19);g.tick(.01f,{});
    assert(g.cones[0].lift>0);
    g.savePath="build/check-save.bin";
    g.nextSave=.01f;g.tick(.02f,{});assert(g.saveOK);
    Game other;other.savePath=g.savePath;other.loadProfile();
    assert(other.collected()==1&&len(other.car.p-g.car.p)<2&&other.user.wallet==paid);
    int prior=other.user.wallet;other.user.earn(40);command(other,SAVE_KEY);
    assert(other.saveOK);
    FILE* damaged=fopen(g.savePath.c_str(),"wb");assert(damaged);fclose(damaged);
    g.loadProfile();assert(g.user.wallet==prior&&g.hasProgress);
    // Reproduce the exact on-disk records written by the previous games.
    auto writeOld=[&](const char* id,const Profile& profile,size_t size){
        FILE* file=fopen(g.savePath.c_str(),"wb");assert(file);
        fwrite(id,1,4,file);fwrite(&profile,88,1,file);
        bool nitro=!strcmp(id,"KZ06");
        for(auto& build:profile.builds)fwrite(build.part,nitro?44:40,1,file);
        fwrite(profile.records,32,1,file);fwrite(profile.won,32,1,file);
        fwrite(reinterpret_cast<const unsigned char*>(&profile)+offsetof(Profile,jobs),size-(nitro?812:752),1,file);
        fclose(file);
    };
    writeOld("KZ01",g.user,764);
    Profile legacy;assert(legacy.load(g.savePath)&&legacy.wallet==paid&&legacy.resume.stamps==0);
    writeOld("KZ02",g.user,796);
    assert(legacy.load(g.savePath)&&legacy.wallet==paid&&legacy.resume.stamps==g.user.resume.stamps);
    assert(!legacy.posters&&!legacy.windowed&&!legacy.duelsWon);
    legacy.posters=0x9a;legacy.duelsWon=2;legacy.displayWidth=1920;legacy.displayHeight=1080;
    writeOld("KZ03",legacy,816);
    Profile v3;assert(v3.load(g.savePath)&&v3.posters==0x9a&&v3.displayWidth==1920&&v3.savedDeck==1);
    legacy.quality=HIGH; // Start on Soft, as in the old Deck preset.
    legacy.adjustGraphics(1+SHADOWS,1);legacy.savedDeck=3;
    assert(legacy.save(g.savePath));
    Profile current;assert(current.load(g.savePath)&&current.posters==0x9a&&current.duelsWon==2);
    assert(current.displayWidth==1920&&current.displayHeight==1080);
    assert(current.quality==CUSTOM&&current.graphics()[SHADOWS]==3&&current.savedDeck==3);
    legacy.quality=4;
    writeOld("KZ04",legacy,868);
    assert(current.load(g.savePath)&&current.quality==CUSTOM&&current.graphics()[SHADOWS]==3);
    current.quality=EXTREME;
    current.builds[HYPER][ENGINE]=3;current.builds[TRUCK][BRAKES]=2;
    current.records[7]=85.f;
    writeOld("KZ05",current,868);
    assert(legacy.load(g.savePath)&&legacy.quality==EXTREME&&legacy.records[7]==85);
    assert(legacy.builds[HYPER][ENGINE]==3&&legacy.builds[TRUCK][BRAKES]==2);
    for(auto& build:legacy.builds)assert(!build[NITRO]);
    current.builds[COUPE][NITRO]=2;current.tireVolume=3;current.won[7]=3;
    writeOld("KZ06",current,932);
    assert(legacy.load(g.savePath)&&legacy.builds[COUPE][NITRO]==2&&legacy.tireVolume==3);
    assert(legacy.won[7]==3&&!legacy.won[8]&&legacy.records[7]==85&&!legacy.records[8]);
    assert(legacy.controls.valid()&&!legacy.controls.toggleFocus&&!legacy.builds[COUPE][ART]);
    current.builds[COUPE][ART]=2;current.records[8]=389;current.won[8]=2;
    assert(current.save(g.savePath)&&legacy.load(g.savePath)&&legacy.quality==EXTREME);
    assert(legacy.builds[COUPE][ART]==2&&legacy.records[8]==389&&legacy.won[8]==2);
    remove(g.savePath.c_str());remove((g.savePath+".bak").c_str());
}

// A continuous drive with steering and pedals, from the south entrance
// to the third floor and out through the west gate without ever reversing.
void throughParking(Game& g,const Parking& lot){
    auto p=flat;
    Path path;
    Line points={p(0,100),p(0,51),p(0,32),p(3,23),p(12,19)};
    for(int i=1;i<=2;i++){
        points.insert(points.end(),{p(37,19),p(53,19),p(62,15),p(64,6),p(64,-21),
                                    p(64,-46),p(62,-55),p(54,-59),p(34,-58)});
        if(i==1)points.insert(points.end(),{p(14,-58),p(6,-55),p(4,-46),p(4,-21),
                                           p(4,6),p(7,15),p(16,19)});
    }
    points.push_back(p(0,-58));
    for(int i=2;i>=1;i--){
        points.insert(points.end(),{p(-34,-58),p(-54,-59),p(-62,-55),p(-64,-46),
                                    p(-64,-21),p(-64,6)});
        if(i==2)points.insert(points.end(),{p(-61,15),p(-51,20),p(-30,20),p(-14,20),
                     p(-6,16),p(-4,7),p(-4,-30),p(-4,-47),p(-6,-55),p(-14,-58)});
    }
    points.insert(points.end(),{p(-64,22),p(-64,51),p(-64,100)});
    auto line=curve(points);
    for(V point:line)path.add(lot.center+point);
    g.teleport(lot.street(),0);
    float d=0;bool top=false,westGate=false;
    vector<int> ramps;
    for(int tick=0;tick<120*160&&d<path.total-4;tick++){
        auto& car=g.car;
        while(d<path.total-1&&len2(car.p-path.atDistance(d+1))<len2(car.p-path.atDistance(d)))d++;
        float a=wrap(yaw(path.atDistance(d+5)-car.p)-car.h);
        float speed=car.speed();
        int previous=car.link;
        g.tick(1.f/120,{clamp(7-speed),clamp(speed-7),clamp(a*3.1f,-1,1)});
        if(car.link&&!previous)ramps.push_back(car.p.x>lot.center.x?car.link:-car.link);
        top|=car.deck==3&&!car.link;
        V local=car.p-lot.center;
        if(fabsf(local.x-lot.exitX)<3&&fabsf(local.z-59)<.1f)
            westGate=fabsf(car.lift-lot.level*.5f)<.03f;
    }
    if(!top||d<path.total-5)fprintf(stderr,"Parking test at %s failed %.1f/%.1f, %f %f, tier %d\n",lot.name,d,path.total,g.car.p.x-lot.center.x,g.car.p.z-lot.center.z,g.car.deck);
    assert((ramps==vector<int>{1,2,-2,-1}));
    assert(top&&westGate&&d>path.total-5&&fabsf(g.car.lift)<.1f&&g.car.deck==1);
}

void playSpaceChecks(const Map* scenery=nullptr){
    Game g;
    if(scenery)g.map=*scenery;
    g.traffic.clear();g.localCars.clear();
    g.charge=1;g.user.car=COUPE;g.car.build=stock(COUPE);
    for(auto& line:g.map.trails){
        Path gravel;gravel.append(line);
        assert(g.map.surface(line.front()).edge<=0&&g.map.surface(line.back()).edge<=0);
        for(float t=0;t<gravel.total;t+=.75f){
            V p=gravel.atDistance(t);
            assert(g.map.trailGap(p)<.1f&&!water(p));
            for(auto& obj:g.map.solid[key(p)]){
                V off=p-obj.center;
                V d=off-flat(clamp(off.x,-obj.w,obj.w),clamp(off.z,-obj.d,obj.d));
                assert(len2(d)>sq(2.1f));
            }
        }
    }
    for(auto& lot:parking){
        throughParking(g,lot);
        // The chase camera can trail the player by several metres.
        // Keep it on the correct grade just after each landing.
        for(int link=1;link<=2;link++){
            g.teleport(lot.center+flat(lot.exitX,lot.nearEnd+1),pi,link);
            V q=lot.center+flat(lot.exitX,lot.nearEnd-6);
            assert(fabsf(g.car.floorHeight(q)-lot.rise(q,link,link))<.01f);
            g.teleport(lot.center+flat(lot.lane,lot.farEnd-1),0,link+1);
            q=lot.center+flat(lot.lane,lot.farEnd+6);
            assert(fabsf(g.car.floorHeight(q)-lot.rise(q,link,link))<.01f);
        }
        g.teleport(lot.center+flat(lot.exitX,lot.gate+1),pi);
        V q=lot.center+flat(lot.exitX,lot.gate-6);
        assert(fabsf(g.car.floorHeight(q)-lot.rise(q))<.01f);
        g.teleport(lot.street(),0);
        // Enter from the actual street, cross the deck, and reverse onto the road.
        for(int i=0;i<2000&&g.car.p.z>lot.center.z-21;i++)
            g.tick(1.f/120,{g.car.speed()<15?1.f:0.f});
        assert(fabsf(g.car.lift-lot.level)<.02f&&g.car.p.z<lot.center.z-20);
        for(int i=0;i<2800&&g.car.p.z<lot.center.z+99;i++)g.tick(1.f/120,{0,1});
        assert(fabsf(g.car.lift)<.01f&&g.car.p.z>lot.center.z+98);
        for(float x:{lot.lane,lot.exitX})for(int link=1;link<=2;link++){
            V approach=lot.center+flat(x,lot.nearEnd+10);
            g.teleport(approach,0,link);
            bool sloped=false;
            for(int i=0;i<1700&&lot.t(g.car.p.z-lot.center.z)<1.17f;i++){
                g.tick(1.f/120,{g.car.speed()<11?1.f:0.f});
                sloped|=g.car.link==link&&fabsf(g.car.grade)>.1f;
            }
            assert(sloped&&g.car.deck==link+1&&!g.car.link&&fabsf(g.car.lift-lot.level*(link+1))<.02f);
            g.car.v={};
            for(int i=0;i<2100&&lot.t(g.car.p.z-lot.center.z)>-.13f;i++)
                g.tick(1.f/120,{0,g.car.speed()<10?1.f:0.f});
            assert(g.car.deck==link&&!g.car.link&&fabsf(g.car.lift-lot.level*link)<.02f);
        }
    }
    int start=g.user.wallet;
    g.teleport(stunts[0].at(31)+flat(5.7f,0),0);
    g.car.v=flat(0,-16);
    for(int t=0;t<25;t++)g.tick(1.f/120,{1});
    assert(g.shards.size()==12&&g.user.wallet==start);
    for(const auto& site:stunts)if(site.jump){
        g.teleport(site.at(site.lip+5),site.heading+pi);
        g.car.v=-site.axis()*14;
        for(int t=0;t<60;t++)g.tick(1.f/120,{1});
        assert(site.length(g.car.p)>site.lip&&!g.car.flight&&g.car.ramp<0);
    }
    for(int i=0;i<stuntCount;i++){
        auto& s=stunts[i];g.teleport(s.street,s.heading);
        bool inAir=false;
        for(int t=0;t<1400&&s.length(g.car.p)<188;t++){
            g.tick(1.f/120,{1});
            if(g.car.flight&&g.car.lift>5)inAir=true;
        }
        if(!(g.user.posters&(1u<<i)))fprintf(stderr,"Missed site %d at %.1f, sideways %.1f, height %.1f\n",i,s.length(g.car.p),s.side(g.car.p),g.car.lift);
        assert(g.user.posters&(1u<<i));
        assert(inAir==s.jump&&!g.car.flight);
        assert(g.user.wallet==start+(i+1)*1000);
        g.teleport(s.street,s.heading);
        for(int t=0;t<1100&&s.length(g.car.p)<140;t++)g.tick(1.f/120,{1});
        assert(g.user.wallet==start+(i+1)*1000);
    }
    if(scenery){
        // The long-wheelbase bus used to snag a vending machine at the
        // rear of the first ramp when turning on wet tires.
        g.user.car=BUS;g.car.build=stock(BUS);
        g.weather=118;
        throughParking(g,parking[2]);
    }
    puts("PASS: six open gravel routes, four gate-to-gate drives, twelve parking floors and sixteen reversible ramps, crates, six jumps and eight posters.");
}

void cityChecks(){
    Game g;
    g.traffic.clear();g.localCars.clear();
    g.savePath="build/check-parking.bin";
    for(auto& lot:parking){
        for(float x:{lot.lane,lot.exitX})for(int link=0;link<=2;link++){
            g.teleport(lot.center+flat(link?x:(x<0?x:0),link?-18:59),x>0?0:pi,link?link:1,link);
            V p=g.car.base();assert(g.save());
            g.teleport({},0);g.loadProfile();
            assert(g.car.link==link&&len2(p-g.car.base())<.01f);
        }
        // A V9 driver saved a quarter of the way from level 2 to 3.
        // Match the exact height, and face the same destination on reload.
        for(bool returning:{false,true}){
            auto& profile=g.user;
            profile.savedDeck=profile.savedLink=2;
            profile.resume.x=lot.center.x-63;
            profile.resume.z=lot.center.z-35.5f;
            profile.resume.h=returning?0:pi;
            FILE* f=openGameFile(g.savePath,true);assert(f);
            assert(fwrite("KZ07",4,1,f)&&fwrite(&profile,sizeof(profile),1,f));
            fclose(f);
            g.loadProfile();
            assert(g.car.link==2&&fabsf(g.car.lift-2.25f*lot.level)<.01f);
            assert(fabsf(g.car.p.x-lot.center.x-(returning?-63:63))<.01f);
            assert(fabsf(cosf(g.car.h)-(returning?-1:1))<.01f);
        }
    }
    remove(g.savePath.c_str());remove((g.savePath+".bak").c_str());g.savePath.clear();
    g.display.begin();
    g.display.change(1);g.display.preview();assert(g.display.confirm>0);
    g.display.tick(13);assert(g.display.confirm<=0&&!g.display.current.windowed);
    g.mode=TITLE;g.titleRow=5;command(g,ACCEPT);assert(g.mode==SETTINGS);
    command(g,RIGHT);command(g,RIGHT);assert(g.user.quality==ULTRA);
    command(g,DOWN);command(g,LEFT);assert(g.user.quality==CUSTOM&&g.user.graphics()[SCALE]==3);
    command(g,UP);command(g,LEFT);assert(g.user.quality==EXTREME&&g.user.graphics()[SCALE]==5);
    assert(g.user.graphics()[REFLECTIONS]==3);
    command(g,RIGHT);assert(g.user.graphics()[SCALE]==3);
    command(g,NEXT_TAB);command(g,ACCEPT);assert(g.mode==DISPLAY);
    command(g,RIGHT);command(g,DOWN);command(g,RIGHT);command(g,DOWN);command(g,ACCEPT);
    assert(g.display.confirm>0);command(g,ACCEPT);
    assert(g.mode==SETTINGS&&g.user.windowed&&g.user.displayWidth);
    command(g,CANCEL);assert(g.mode==TITLE);
    g.mode=DRIVE;
    for(int t=0;t<280;t++){
        Light a=signal({},true,t*.1f),b=signal({},false,t*.1f);
        assert(a==STOP||b==STOP);
    }
    assert(signal({},true,11)==AMBER&&signal({},true,14)==STOP&&signal({},true,2)==GO);
    Bot bot;bot.car.build=stock(COUPE);bot.cruise=20;bot.lane=-3.3f;bot.road=6;
    auto& path=g.map.loops[bot.road];
    bot.grid(path,1330,20);
    for(int i=0;i<1200;i++){
        bot.obeyLights(14+i/120.f);
        bot.drive(g.map,path,1.f/120,0,-1);
    }
    assert(bot.car.p.z>17&&bot.car.p.z<22&&bot.car.speed()<.1f);
    for(int i=0;i<600;i++){
        bot.obeyLights(28+i/120.f);
        bot.drive(g.map,path,1.f/120,0,-1);
    }
    assert(bot.along>1415&&bot.car.p.x< -14); // this route turns west on green
    g.teleport(flat(-3,802),0);bot.grid(path,540,20);
    Bot tail=bot;tail.grid(path,508,20);
    for(int i=0;i<1100;i++){
        bot.watch(g.car,false);bot.drive(g.map,path,1.f/120,0,-1);
        tail.watch(bot.car,false);tail.drive(g.map,path,1.f/120,0,-1);
        assert(bump(g.car,bot.car)==0&&bump(bot.car,tail.car)==0);
    }
    assert(bot.car.speed()<.2f&&bot.car.p.z>807&&bot.car.p.z<814);
    assert(tail.car.speed()<.2f&&tail.car.p.z>bot.car.p.z+6);
    g.traffic.push_back(bot);
    g.localCars={0};
    g.car.v=flat(0,-17);
    g.encounter.cooldown=0;g.considerChallenge(.1f);assert(g.encounter.invite==0);
    command(g,CANCEL);assert(g.activity==ROAM&&g.encounter.invite==-1&&g.encounter.cooldown>10);
    g.encounter.cooldown=0;g.considerChallenge(.1f);
    V from=g.car.p,other=g.traffic[0].car.p,velocity=g.car.v;
    command(g,JOB_KEY);
    assert(g.dueling()&&g.activity==RACING&&g.countdown==0);
    assert(len2(g.car.p-from)+len2(g.car.v-velocity)+len2(g.traffic[0].car.p-other)==0);
    auto route=g.race().path;
    for(float d=0;d<route.total;d+=3)assert(g.map.surface(route.atDistance(d)).edge<.1f);
    int wallet=g.user.wallet;
    g.checkpoint=int(g.race().gates.size())-1;g.car.p=route.points.back();g.tick(.008f,{});
    assert(g.activity==ROAM&&g.finish.duel&&g.finish.rank==1&&g.user.wallet==wallet+3000&&!g.dueling());
    g.teleport(from,0);g.encounter.invite=0;command(g,JOB_KEY);
    assert(g.dueling()&&fabsf(route.total-g.race().path.total)>1);
    wallet=g.user.wallet;
    for(int i=0;i<120*180&&g.dueling();i++)g.tick(1.f/120,{});
    assert(!g.dueling()&&g.finish.rank==2&&g.user.wallet==wallet);
    puts("PASS: screen mode confirmation and rollback, red/green traffic queues, stopped player, decline, rolling duel and both outcomes.");
}

void mapChecks(){
    Game g;Controls c{};
    command(g,MAP_KEY);
    auto& a=g.atlas;
    for(int id=0;id<pinCount;id++){
        assert(a.visible(a.pins[id],14));
        for(int j=0;j<id;j++)assert(len(a.pins[id]-a.pins[j])>29);
        a.pick(a.pins[id]);assert(a.selected==id);
        command(g,NEXT_TAB);assert(a.selected==id&&a.zoom==1);
        command(g,PREVIOUS_TAB);assert(a.selected==id&&a.zoom==0);
    }
    V p=Controls::uiCoordinates(960,540,1920,1080);
    assert(len(p-xy(640,400))<.1f);
    SDL_Event e{};e.type=0x401;e.mouse.button=1;
    e.mouse.x=int(a.pins[parkFirst].x);e.mouse.y=int(a.pins[parkFirst].y);
    c.mouse(g,e);assert(g.mode==DRIVE&&g.tracked==parkFirst);
    command(g,MAP_KEY);command(g,GARAGE_KEY);assert(a.selected==parkFirst+1);
    command(g,ACCEPT);assert(g.tracked==parkFirst+1);
    command(g,MAP_KEY);a.pick(xy(840,375));assert(a.selected<0);
    command(g,ACCEPT);assert(g.tracked==waypointId&&g.map.surface(g.waypoint).edge<0);
    for(int i=0;i<raceCount;i++){
        command(g,MAP_KEY);a.point(g.map,raceFirst+i);
        V start=g.map.races[i].path.points.front();
        V was=g.car.p;
        command(g,ACCEPT);
        assert(g.activity==ROAM&&g.tracked==raceFirst+i&&!g.finishGate()&&len2(g.car.p-was)==0);
        assert(len2(g.guidance.points.back()-start)<.1f);
        g.teleport(start,0);g.followDirections(.1f);assert(g.nearbyRace()==i&&g.tracked==-1);
        command(g,GARAGE_KEY);assert(g.mode==EVENT&&g.activity==ROAM&&g.event==i&&!g.liveGate());
        command(g,CANCEL);assert(g.mode==DRIVE&&!g.liveGate());
        command(g,GARAGE_KEY);command(g,ACCEPT);assert(g.activity==RACING&&!g.liveGate());
        g.countdown=0;assert(g.liveGate()&&!g.finishGate());
        g.checkpoint=int(g.race().gates.size())-1;assert(g.finishGate());
        g.finishActivity();assert(!g.liveGate()&&!g.finishGate());
        g.teleport(g.race().path.points.back(),0);assert(!g.finishGate());
    }
    command(g,MAP_KEY);a.point(g.map,raceFirst);command(g,JOB_KEY);
    assert(g.mode==EVENT&&!g.liveGate());command(g,CANCEL);assert(g.mode==MAP);
    command(g,JOB_KEY);command(g,ACCEPT);assert(g.activity==RACING);
    command(g,MAP_KEY);assert(g.mode==MAP&&!g.liveGate());
    a.point(g.map,0);command(g,JOB_KEY);assert(g.activity==RACING&&g.mode==MAP);
    command(g,ACCEPT);assert(g.mode==DRIVE&&g.activity==RACING&&g.event==0);
    g.finishActivity();g.car.build=stock(BUS);g.user.car=BUS;
    g.startJob();V stop=g.destination();command(g,MAP_KEY);assert(g.mode==MAP);
    command(g,ACCEPT);assert(g.mode==DRIVE&&g.activity==WORKING&&len2(stop-g.destination())==0);
    puts("PASS: cursor, 40 pins, zoom, road waypoint, all drive-up race starts, cancel and finish visibility.");
}

void contactChecks(){
    Car a,b;
    a.build=b.build=stock(COUPE);
    auto place=[&](float x,float z){
        a.place({},0);b.place(flat(x,z),0);
    };
    auto impact=[&](){
        auto momentum=[&](){return a.v*a.model().mass+b.v*b.model().mass;};
        auto energy=[&](){return len2(a.v)*a.model().mass+sq(a.spinKick)/a.invInertia()
                               +len2(b.v)*b.model().mass+sq(b.spinKick)/b.invInertia();};
        V before=momentum();float kinetic=energy();
        assert(bump(a,b)>0);
        assert(len(before-momentum())<.001f&&energy()<=kinetic+.001f);
    };
    place(0,-4.33f);a.v=flat(0,-25);impact();
    assert(a.speed()>10&&b.speed()>12&&b.speed()-a.speed()<3&&fabsf(a.spinKick)<.0001f);
    assert(!bump(a,b));
    place(1.86f,.11f);a.v=flat(2.7f,-32);b.v=flat(0,-13);impact();
    assert(-a.v.z>31&&fabsf(a.v.x)<2&&a.scrape>.4f);
    place(.86f,-4.29f);a.v=flat(0,-24);impact();float turn=a.spinKick;
    place(-.86f,-4.29f);a.v=flat(0,-24);impact();
    assert(fabsf(turn)>.6f&&fabsf(turn+a.spinKick)<.01f);
    b.build=stock(BUS);
    place(0,-(a.model().length+b.model().length)*.48f);a.v=flat(0,-20);impact();
    assert(b.speed()<5&&a.speed()<4);
    place(0,-2);a.v=flat(0,-20);a.lift=8;
    assert(!bump(a,b)&&a.speed()==20);
    Game g;V tree=flat(-3,1048);
    g.car.build=stock(COUPE);
    g.map.plant(tree,1,true,0xee8132);
    auto brush=[&](float dt){
        g.teleport(tree+flat(0,4),0);g.car.v=flat(0,-28);
        for(int i=0;i<int(.4f/dt);i++){
            g.car.p+=g.car.v*dt;g.car.collide(g.map,dt);g.scatter(dt);
        }
        assert(g.car.speed()>22&&g.car.speed()<27&&g.car.p.z<tree.z-4);
        assert(!g.shards.empty()&&g.shards.front().type==LEAF&&!g.car.impact);
        return g.car.speed();
    };
    float v=brush(1.f/60);assert(fabsf(v-brush(1.f/120))<.2f);
    V oak=tree+flat(0,-36);
    g.map.plant(oak,.34f,false,0x679e46);
    g.teleport(oak+flat(1.17f,1.57f),0);g.car.v=flat(0,-28);g.car.collide(g.map);
    assert(g.car.v.x>2&&g.car.v.z< -24&&fabsf(g.car.spinKick)>.2f);
    g.teleport(oak+flat(0,2.38f),0);g.car.v=flat(0,-28);g.car.collide(g.map);
    assert(g.car.speed()<2&&g.car.impact>.7f);
    // Isolate one bay. The same bay may also be occupied on P2.
    assert(!g.parked.empty());g.parked.resize(1);
    auto& parked=g.parked.front();V origin=parked.p;
    g.teleport(origin+flat(.39f,-3.9f),pi,2);g.car.v=flat(0,13);
    g.moveParked(1.f/120);assert(!parked.speed()&&g.car.speed()==13);
    g.teleport(origin+flat(.39f,-3.9f),pi,1);g.car.v=flat(0,13);
    g.moveParked(1.f/120);assert(parked.speed()>3&&fabsf(parked.spinKick)>.1f);
    g.teleport(parking[0].center,0);
    for(int i=0;i<240;i++)g.moveParked(1.f/120);
    assert(!parked.speed()&&len(parked.p-origin)>.45f);
    puts("PASS: momentum, yaw, sideswipes, bus mass, separate floors, soft foliage and trunk deflection.");
}
void menuChecks(){
    Game g;Controls c;
    auto press=[&](int button){c.button(g,button,true);c.button(g,button,true);c.button(g,button,false);};
    auto point=[&](Menu::Rect r,float off=0){
        SDL_Event evt{};evt.type=0x401;evt.mouse.button=1;
        evt.mouse.x=int(r.mid()+off);evt.mouse.y=int(r.cy());c.mouse(g,evt);
    };
    for(Activity a:{ROAM,RACING,WORKING}){
        g.mode=DRIVE;g.activity=a;
        press(6);assert(g.mode==PAUSE);
        press(12);press(0);assert(g.mode==SETTINGS&&g.options.page==0);
        press(10);press(0);assert(g.mode==DISPLAY);
        press(1);press(10);assert(g.mode==SETTINGS&&g.options.page==2);
        press(11);press(0);assert(g.mode==HELP);press(1);
        int diff=g.user.difficulty;
        g.options.row=2;press(14);assert((diff==g.user.difficulty)==(a!=ROAM));
        press(1);assert(g.mode==PAUSE);
        press(3);assert(g.mode==SETTINGS);
        press(1);press(1);assert(g.mode==DRIVE&&g.activity==a);
        c.keyboard(g,F2);assert(g.mode==SETTINGS);
        c.keyboard(g,E);assert(g.options.page==1);c.keyboard(g,ESC);assert(g.mode==DRIVE);
        c.keyboard(g,ESC);point(Menu::pause(1));assert(g.mode==SETTINGS);
        point(Menu::tab(1));point(Menu::setting(0));assert(g.mode==DISPLAY);
        point(Menu::display(0));point(Menu::display(2));assert(g.display.confirm>0);
        point(Menu::restore);point(Menu::back);point(Menu::back);point(Menu::back);
        assert(g.mode==DRIVE&&g.activity==a);
    }
    g.activity=ROAM;g.mode=TITLE;point(Menu::title(5));assert(g.mode==SETTINGS);
    point(Menu::setting(0));assert(g.user.quality==HIGH);
    point(Menu::setting(0),151);assert(g.user.quality==DECK);
    point(Menu::back);point(Menu::title(2));assert(g.mode==GARAGE);
    point(Menu::part(0),168);assert(g.preview[MODEL]==JEEP);
    point(Menu::back);assert(g.mode==TITLE);
    point(Menu::title(0));g.prepareRace(0);point(Menu::difficulty(2));
    assert(g.user.difficulty==2&&g.mode==EVENT);point(Menu::start);
    assert(g.mode==DRIVE&&g.activity==RACING);
    c.keyboard(g,ESC);c.keyboard(g,AD);c.keyboard(g,ENTER);
    assert(g.mode==SETTINGS);float countdown=g.countdown;g.tick(.1f,{});
    assert(g.countdown==countdown);
    c.keyboard(g,ESC);c.keyboard(g,ESC);assert(g.activity==RACING&&g.mode==DRIVE);
    puts("PASS: keyboard, mouse and controller settings in free roam, races and jobs, nested display and help.");
}
void checks(){
    menuChecks();
    contactChecks();
    mapChecks();cityChecks();playSpaceChecks();
    exploreChecks();
    revisedChecks();
    driveRoutes();
    Game g;
    assert(g.map.races.size()==raceCount);
    for(int a=0;a<workshopCount;a++){
        g.teleport(workshops[a].apron(),0);
        command(g,GARAGE_KEY);
        assert(g.mode==GARAGE&&g.bay==a);
        command(g,CANCEL);
        for(int b=0;b<workshopCount;b++){
            Path path=g.map.directions(g.car.p,b);
            assert(len(path.points.front()-workshops[a].street)<.1f);
            assert(len(path.points.back()-workshops[b].apron())<.1f);
            for(float d=0;d<path.total-14;d+=4)assert(g.map.surface(path.atDistance(d)).edge<.1f);
        }
        command(g,MAP_KEY);
        int target=(a+1)%workshopCount;
        g.atlas.point(g.map,target);assert(g.atlas.selected==target);
        command(g,ACCEPT);assert(g.mode==DRIVE&&g.tracked==target);
        g.teleport(workshops[target].apron(),0);g.followDirections(.1f);assert(g.tracked==-1);
        command(g,MAP_KEY);g.atlas.point(g.map,a);command(g,JOB_KEY);
        assert(g.mode==GARAGE&&g.bay==a&&len(g.car.p-workshops[a].apron())<1);
        command(g,CANCEL);
    }
    g.teleport(flat(-3,1048),0);
    for(auto& race:g.map.races){
        assert(fabsf(race.gates.back()-race.path.total)<.01f);
        for(float d=0;d<race.path.total;d+=3)
            assert(g.map.surface(race.path.atDistance(d)).edge<0);
    }
    for(int id=0;id<carCount;id++){
        Car c;c.build=stock(id);c.place(flat(-3,1048),0);
        for(int i=0;i<480;i++)c.drive(g.map,{1},1.f/120,1.f/120,0,false);
        assert(c.speed()>12&&c.p.z<1025);
        for(int i=0;i<840;i++)c.drive(g.map,{0,1},1.f/120,1.f/120,0,false);
        assert(dot(c.v,fwd(c.h))<0);
    }
    Car normal=g.car,focus=g.car;
    normal.v=focus.v=flat(0,-29);
    for(int i=0;i<48;i++){
        normal.drive(g.map,{0,0,.7f},1.f/120,1.f/120,0,false);
        focus.drive(g.map,{0,0,.7f},1.f/120,1.f/120,0,true);
    }
    assert(focus.h>normal.h*1.6f);
    g.tick(.1f,{1,0,0,false,true});
    assert(g.focus&&g.worldTime<.04f&&g.charge<1);
    for(int i=0;i<1500;i++)g.tick(.01f,{});
    assert(!g.focus&&g.charge==1);
    for(int d=0;d<3;d++){
        assert(prize(1,d)>prize(2,d)&&prize(2,d)>prize(3,d)&&prize(3,d)>0);
        for(int pos=1;pos<=6;pos++){
            g.user.difficulty=d;
            g.startRace();g.countdown=0;
            auto& path=g.race().path;
            g.checkpoint=g.race().gates.size()-1;
            g.teleport(path.points.back(),0);
            for(int i=0;i<pos-1;i++)g.bots[i].along=path.total;
            int before=g.user.wallet;
            g.tick(.01f,{});g.tick(.01f,{});
            assert(g.mode==DRIVE&&g.finish.visible()&&g.place==pos&&g.user.wallet-before==prize(pos,d));
            if(pos>=4)assert(g.earned==0);
            command(g,CANCEL);assert(g.activity==ROAM);
        }
    }
    for(int i=0;i<raceCount;i++){
        g.event=i;float last=999;
        for(int d=0;d<3;d++){
            g.user.difficulty=d;g.startRace();
            auto& path=g.race().path;
            float t=0;
            while(std::any_of(g.bots.begin(),g.bots.end(),[&](const Bot& b){return b.along<path.total;})&&t<600){
                g.updateRace(1.f/60);t+=1.f/60;
            }
            if(t>=last||t>=600)fprintf(stderr,"Race %d difficulty %d took %.1f vs %.1f\n",i,d,t,last);
            assert(t<last&&t<600);last=t;
            for(auto& b:g.bots)assert(b.along==path.total);
        }
    }
    g.finishActivity();
    for(int id=TAXI;id<=TRUCK;id++){
        g.user.car=id;g.car.build=stock(id);
        V startPos=g.car.p,velocity=g.car.v;float facing=g.car.h;
        command(g,JOB_KEY);assert(g.activity==WORKING);
        assert(len(startPos-g.car.p)==0&&len(g.car.v-velocity)==0&&facing==g.car.h);
        assert(len(g.guidance.points.back()-g.destination())<.1f);
        int start=g.user.wallet;
        for(auto& stop:g.job.stops){
            g.teleport(stop.p,0);
            assert(g.job.tick(stop.p,3,2)==0);
            g.updateJob(.5f);assert(g.job.hold>0);
            if(id==TRUCK)assert(g.user.wallet==start);
            g.updateJob(.8f);
        }
        assert(g.mode==RESULT&&g.job.load==0);
        assert(g.earned==g.user.wallet-start);
        if(id==BUS)assert(g.earned==29*300);
        if(id==TRUCK)assert(g.earned==6*850);
        if(id==TAXI){int fast=g.job.fare();g.job.clock+=50;assert(g.job.fare()<fast);}
        command(g,CANCEL);
    }
    g.finishActivity();
    g.timeOfDay=23.99f;g.weather=100;
    for(int i=0;i<200;i++)g.tick(.01f,{});
    assert(g.timeOfDay<1&&g.rain>0);
    g.weather=239.99f;g.tick(.02f,{});
    assert(g.weather<1&&g.rain==0);
    g.user=Profile();
    g.teleport(workshops[0].apron(),0);
    command(g,GARAGE_KEY);
    command(g,RIGHT);command(g,ACCEPT);
    assert(g.mode==GARAGE&&g.user.wallet==6500&&!g.user.owned[JEEP]);
    command(g,LEFT);command(g,DOWN);command(g,RIGHT);
    assert(g.user.builds[0][PRIMARY]==0);
    g.row=ENGINE;command(g,RIGHT);command(g,ACCEPT);
    assert(g.user.wallet==3850&&g.car.build[ENGINE]==1&&g.car.build[PRIMARY]==1);
    assert(topSpeed(g.car.build)>topSpeed(stock(0)));
    g.user.earn(15000);
    command(g,GARAGE_KEY);command(g,RIGHT);command(g,ACCEPT);
    assert(g.user.car==JEEP&&g.user.owned[JEEP]&&g.user.wallet==4350);
    const char* save="build/test-profile.bin";
    g.user.save(save);
    Profile loaded;
    assert(loaded.load(save)&&loaded.wallet==4350&&loaded.owned[JEEP]&&loaded.builds[0][ENGINE]);
    remove(save);
    puts("PASS: 9 full drives and 3 job routes, 7 garages and 49 road routes, world cycles, course continuity, 15 vehicles, focus, 5 bots x 9 races x 3 levels, all 18 payouts, jobs, purchases, save round trip.");
}
