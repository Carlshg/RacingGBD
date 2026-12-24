#pragma once
void bindingPanel(Game& g){
    auto& tab=g.options;
    auto& keys=g.user.controls;
    for(int i=0;i<Options::visible;i++){
        auto r=Menu::setting(i);
        int row=tab.top+i;
        bool on=row==tab.row;
        if(row<2){
            bool toggle=row==0?keys.toggleFocus:keys.toggleNitro;
            choice(r,on,row?"NITROUS MODE":"FOCUS MODE",toggle?"TOGGLE":"HOLD");
        }else if(row>Options::lastBind)choice(r,on,"RESTORE ALL CONTROLS","RESET",true);
        else{
            int id=row-Options::firstBind;
            fill(r,on?paper:slate,on?1:.8f);
            if(on)box(r.x-6,r.y,4,r.h,sun);
            text(r.x+18,r.cy()-7,Bind::names[id],14,on?ink:paper,0,0,.25f);
            for(int dev=0;dev<2;dev++){
                float x=397+194*dev;
                bool selected=on&&tab.device==dev;
                box(x,r.y,191,r.h,selected?amber:ink,selected?1:on?.14f:.38f);
                string name=selected&&tab.capture?"...":keys.name(id,dev);
                text(x+95,r.cy()-8,name,16,on?ink:paper,1,.5f,.5f);
            }
        }
    }
    text(492,175,"KEYBOARD",10,mist,0,.5f,1.3f);
    text(686,175,"CONTROLLER",10,mist,0,.5f,1.3f);
    box(793,190,3,474,slate);
    box(793,190+474.f*tab.top/tab.rows(),3,474.f*Options::visible/tab.rows(),amber);
    text(56,682,fmt("%02d   /   %02d",tab.row+1,tab.rows()),13,amber);
    text(154,682,tab.swapped<0?"Menu controls stay fixed. Esc and Menu always pause.":string("Swapped with   /   ")+Bind::names[tab.swapped],13,mist);
    box(861,330,379,328,navy,.97f);box(861,330,379,5,sun);
    text(888,361,"DRIVING CONTROLS",12,amber,0,0,1.66f);
    text(886,395,tab.capture?"Listening...":tab.binding()?(tab.device?"Controller":"Keyboard"):tab.row<2?"Input mode":"Defaults",32,paper,1);
    box(888,455,324,1,white,.24f);
    auto help=[&](string a,string b,string c){
        text(888,483,a,14,paper);text(888,512,b,14,paper);text(888,571,c,13,mist);
    };
    if(tab.capture){
        if(tab.device)help("Press a button, pull a trigger","or move a stick in one direction.","Menu or Esc cancels.");
        else help("Press a key to assign it.","An occupied key swaps actions.","Menu or Esc cancels.");
    }else if(tab.binding()){
        help("Select a cell to remap the action.","Occupied controls swap actions.",
             tab.device?"Rear buttons need paddle support.":"Backspace or Delete clears this key.");
        action(Menu::clearBinding,pad?"X":"DEL","CLEAR BINDING");
    }else if(tab.row<2)help("Hold keeps the effect active","while you press the control.","Toggle turns it on or off each press.");
    else help("Reset both devices and switch","Focus and Nitrous back to Hold.","Select Reset to restore all defaults.");
    if(tab.capture){
        foot("","");
        action(Menu::back,pad?"MENU":"ESC","CANCEL",true);
    }else{
        foot(tab.binding()?"REMAP":tab.row<2?"CHANGE":"RESET","SAVE & BACK");
        keycap(331,751,pad?"LB   RB":"Q   E","SWITCH TAB",amber);
        keycap(640,751,pad?"D-PAD":"ARROWS","SELECT");
    }
}
void radioPanel(Game& g){
    int station=g.user.music;
    box(853,281,387,387,navy,.97f);box(853,281,387,5,sun);
    text(878,315,station?"NOW PLAYING":"RADIO OFF",12,mist,0,0,1.66f);
    text(877,350,station?tracks[station]:"Engine only",28,paper,1);
    for(int i=1;i<=3;i++){
        float y=427+38*(i-1);
        V color=i==station?amber:mist;
        circle(xy(883,y+7),4,color);
        text(900,y,stations[i],14,color,1);text(1213,y,styles[i],13,color,0,1);
    }
    box(878,552,335,1,white,.24f);
    text(879,578,"SPOTIFY   /   EXTERNAL",12,amber,0,0,1.15f);
    text(879,608,"Sign in and start music in your browser.",13,paper);
    text(879,631,"Return here to drive with vehicle audio.",13,mist);
}
void settings(Game& g){
    auto& user=g.user;
    auto& tabs=g.options;
    Graphics quality=user.graphics();
    shadeLeft(832,true);
    menuMark(52,39,"SETTINGS",42);
    text(781,56,"KAZE DRIVE    /    10",12,mist,0,1,1.66f);
    const char* pages[]={"GRAPHICS","DISPLAY","DRIVING & AUDIO","CONTROLS"};
    for(int t=0;t<4;t++){
        auto r=Menu::tab(t);
        bool active=tabs.page==t;
        if(active)fill(r,paper);
        else fill(r,slate);
        text(r.mid(),r.cy()-8,pages[t],16,active?ink:mist,1,.5f,.5f);
        if(active)box(r.x,r.y+r.h-4,r.w,4,sun);
    }
    if(tabs.page==3){bindingPanel(g);return;}
    const char* video[]={"SCREEN MODE & RESOLUTION","FIELD OF VIEW","IMPACT SHAKE","FPS COUNTER"};
    const char* driving[]={"MASTER VOLUME","RADIO","RACE DIFFICULTY","STICK RESPONSE","DRIFT SOUND","OPEN SPOTIFY","CONTROL GUIDE"};
    const char* descriptions[]={
        "Deck matches Extreme. Enable Adaptive Quality for automatic scaling.",
        "Change 3D resolution. Values above 100% smooth edges.",
        "Set how far ahead the landscape and buildings are visible.",
        "Set how far away small objects and signs are drawn.",
        "Choose the softness and resolution of moving shadows.",
        "Live mirrors nearby vehicles and scenery on wet roads.",
        "Adjust halos around vehicle lights, signs and lanterns.",
        "Change the amount of rain, petals, smoke and dust.",
        "Reduce detail and resolution during sustained frame drops."
    };
    const char* screenHelp[]={
        "Preview fullscreen or windowed resolutions for 12 seconds.",
        "Adjust the vertical viewing angle in the driving cameras.",
        "Move the camera slightly on impact and on landing.",
        "Show your recent frame rate in the top right corner."
    };
    const char* drivingHelp[]={
        "Set the volume for music and vehicle sounds.",
        "Select an in-game station or turn off the music.",
        "Sets race pace and payouts. Street duels are always Hard.",
        "Adjust how quickly steering reacts near the stick center.",
        "Adjust or mute tire noise during slides without changing the engine or radio.",
        tabs.spotify<0?"Browser unavailable. Open Spotify separately and set Radio to Off.":
            tabs.spotify>0?"Browser requested. Select a station to bring the game radio back.":
            "Open Spotify in your browser and turn off the game radio.",
        "Review the keyboard and controller layouts."
    };
    for(int i=0;i<tabs.rows();i++){
        bool selected=i==tabs.row;
        string label,value;
        bool link=false;
        if(!tabs.page){
            label=i?optionNames[i-1]:"PRESET";
            value=i?quality.label(i-1):qualityNames[user.quality];
        }else if(tabs.page==1){
            label=video[i];
            const auto& d=g.display.current;
            if(!i){value=d.w?fmt("%d x %d",d.w,d.h):"NATIVE";link=true;}
            if(i==1)value=fmt("%d DEG",54+(user.fov-2)*5);
            if(i==2)value=user.shake?"ON":"OFF";
            if(i==3)value=user.showFPS?"ON":"OFF";
        }else{
            label=driving[i];
            if(!i)value=fmt("%d / 10",user.volume);
            if(i==1)value=stations[user.music];
            if(i==2)value=g.activity==ROAM?difficulties[user.difficulty]:"IN EVENT";
            if(i==3)value=fmt("%d / 5",user.sensitivity+1);
            if(i==4)value=user.tireVolume?fmt("%d / 10",user.tireVolume):"OFF";
            if(i>=5){value=i==5?"BROWSER":"OPEN";link=true;}
        }
        choice(Menu::setting(i),selected,label,value,link);
    }
    text(57,682,!tabs.page?descriptions[tabs.row]:tabs.page==1?screenHelp[tabs.row]:drivingHelp[tabs.row],13,mist);
    // A compact readout beside the live scene makes preset changes easy
    // to compare, including when moving between tabs.
    if(tabs.page==2)radioPanel(g);
    else{
        box(868,381,372,301,navy,.96f);
        box(868,381,372,5,sun);
        text(891,413,"CURRENT PRESET",11,mist,0,0,1.53f);
        text(890,444,qualityNames[user.quality],39,paper,1);
        sunriseMark(1182,456,31);
        jp(1170,443,U"風",24,paper);
        box(891,508,323,1,white,.24f);
        int stat[]={SCALE,RANGE,REFLECTIONS,ADAPTIVE};
        for(int j=0;j<4;j++){
            text(891,531+36*j,optionNames[stat[j]],11,mist);
            text(1214,529+36*j,quality.label(stat[j]),14,j==3?amber:paper,0,1);
        }
    }
    foot("SELECT","SAVE & BACK");
    keycap(331,751,pad?"LB   RB":"Q   E","SWITCH TAB",amber);
    keycap(640,751,pad?"D-PAD":"ARROWS","CHANGE");
}
void modal(){
    box(-2000,-800,5300,2400,ink,.61f);
    box(205,132,870,536,navy,.986f);
    box(205,132,870,6,sun);
    for(int j=0;j<2;j++)for(int i=0;i<10;i++)
        if((i+j)%2==0)box(910+14*i,160+j*14,14,14,paper,.32f,3);
}
void display(Game& g){
    auto& d=g.display;
    modal();
    menuMark(325,194,"DISPLAY",42);
    if(d.confirm>0){
        text(640,302,"KEEP THESE SETTINGS?",38,paper,1,.5f);
        text(640,372,fmt("Restoring previous display in %d seconds",int(ceilf(d.confirm))),15,mist,0,.5f);
        box(325,432,630,6,slate);box(325,432,630*d.confirm/12,6,amber);
        action(Menu::keep,pad?"A":"ENTER","KEEP",true);
        action(Menu::restore,pad?"B":"ESC","RESTORE");
        return;
    }
    const char* labels[]={"SCREEN MODE","RESOLUTION","APPLY"};
    for(int i=0;i<3;i++){
        string value;
        if(!i)value=d.edit.windowed?"WINDOWED":"FULLSCREEN";
        if(i==1)value=d.edit.w?fmt("%d x %d",d.edit.w,d.edit.h):fmt("NATIVE   %d x %d",d.desktop.w,d.desktop.h);
        choice(Menu::display(i),i==d.row,labels[i],value,i==2);
    }
    text(327,531,d.failed?"This mode is unavailable. Try a different resolution.":"Apply to preview for 12 seconds. Confirm to save.",14,d.failed?sun:mist);
    foot("SELECT");keycap(330,751,pad?"D-PAD":"ARROWS","CHANGE");
}
void controls(Game& g){
    box(-1500,-1200,4800,3200,ink,.976f);
    menuMark(72,46,"DRIVER GUIDE",42);
    const auto& b=g.user.controls;
    auto hint=[&](string title,int a,int second=-1){
        auto name=[&](bool pad){return b.name(a,pad)+(second<0?"":"   /   "+b.name(second,pad));};
        return std::array<string,3>{title,name(true),name(false)};
    };
    using namespace Bind;
    const std::array<string,3> hints[]={
        hint("Accelerate   /   brake and reverse",Gas,Brake),
        hint("Steer left   /   right",Left,Right),
        hint(b.toggleNitro?"Toggle nitrous after fitting a kit":"Hold for nitrous after fitting a kit",Boost),
        hint("Handbrake   /   tap while turning to drift",Hand),
        hint(b.toggleFocus?"Toggle Focus for tighter steering":"Hold Focus for tighter steering",Focus),
        hint("Reset on road   /   change camera",Reset,Camera),
        hint("Tuning garage   /   start a roadside race",Interact),
        hint("Island map",Bind::Map),
        {"Map cursor   /   zoom","Left stick   /   LB RB","WASD   /   Q E"},
        {"Find parking on the map","X","G"},
        hint("Work or accept a duel   /   decline",Bind::Work,Decline),
        {"Settings   /   driver guide",
         (b.code[1][Settings]==Unbound?"Menu then Y":b.name(Settings,true))+"   /   "+b.name(Guide,true),
         (b.code[0][Settings]==Unbound?"Pause menu":b.name(Settings,false))+"   /   "+b.name(Guide,false)},
        {"Pause   /   switch settings tabs","Menu   /   LB RB","Esc   /   Q E"},
        {"Navigate menus   /   change values","D-pad up down   /   left right","Arrow keys"},
        {"Select   /   back","A   /   B","Enter   /   Esc"},
        hint("Quick save   /   change radio station",Save,Radio)
    };
    float col[]={90,603,968};
    const char* header[]={"ACTION","CONTROLLER","KEYBOARD"};
    box(74,122,1132,39,paper);
    for(int i=0;i<3;i++)text(col[i],134,header[i],15,ink,1,0,1.1f);
    for(int i=0;i<int(sizeof(hints)/sizeof(hints[0]));i++){
        int y=176+i*34;
        if(i%2==0)box(74,y-10,1132,34,slate,.75f);
        for(int j=0;j<3;j++)text(col[j],y,hints[i][j],13,j==1?amber:paper);
    }
    foot();
    text(81,756,"Change driving inputs and switch between Hold and Toggle in Settings / Controls.",13,mist);
}
void result(Game& g){
    bool race=g.activity==RACING;
    modal();
    text(640,193,race?g.race().name:jobNames[g.user.car-TAXI],15,amber,0,.5f,1.8f);
    string label=race?fmt("%d%s PLACE",g.place,g.place==1?"ST":g.place==2?"ND":g.place==3?"RD":"TH"):"JOB COMPLETE";
    text(640,246,label,61,paper,1,.5f);
    string status;
    if(race)status=string(difficulties[g.raceLevel()])+"     /     "+elapsed(g.timer);
    else if(g.user.car==BUS)status=fmt("%d PASSENGERS   X   300 YEN",g.job.delivered);
    else if(g.user.car==TRUCK)status=fmt("%d BINS   X   850 YEN",g.job.delivered);
    else status="FARE TIME   "+elapsed(g.job.clock);
    text(640,343,status,14,mist,0,.5f,1);
    box(244,387,789,1,white,.21f);
    text(640,415,g.earned?"+ "+money(g.earned):"NO PAYOUT",36,amber,1,.5f);
    text(640,483,"BALANCE    "+money(g.user.wallet),14,paper,0,.5f);
    action(Menu::start,pad?"A":"ENTER",race?"RACE AGAIN":"NEXT JOB",true);
    action(Menu::leave,pad?"B":"ESC","FREE ROAM");
}
