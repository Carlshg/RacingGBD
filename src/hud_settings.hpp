#pragma once
void settings(Game& g){
    auto& user=g.user;
    auto& tabs=g.options;
    Graphics quality=user.graphics();
    box(-1000,-1000,3300,2800,ink,.68f);
    box(0,0,778,800,ink,.96f,79);
    logo(59,50,1.53f);title(130,42,"SETTINGS",47);
    const char* pages[]={"GRAPHICS","DISPLAY","DRIVING & AUDIO"};
    for(int t=0;t<3;t++){
        float x=59+t*232;
        bool active=tabs.page==t;
        text(x+113,135,pages[t],15,active?mint:faint,1,.5f,.45f);
        box(x,166,224,active?4:1,active?mint:blue);
    }
    const char* video[]={"SCREEN MODE & RESOLUTION","FIELD OF VIEW","IMPACT SHAKE","FPS COUNTER"};
    const char* driving[]={"MASTER VOLUME","RADIO","RACE DIFFICULTY","STICK RESPONSE","CONTROL GUIDE"};
    const char* descriptions[]={
        "Choose a preset or adjust any row to create a custom setup.",
        "Change 3D resolution. Values above 100% smooth edges.",
        "Set how far ahead the landscape and buildings are visible.",
        "Set how far away small objects and signs are drawn.",
        "Choose the softness and resolution of moving shadows.",
        "Control reflected street lights and wet asphalt highlights.",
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
        "Sets the pace and payouts of your next race or duel.",
        "Adjust how quickly steering reacts near the stick center.",
        "Review the keyboard and controller layouts."
    };
    for(int i=0;i<tabs.rows();i++){
        bool selected=i==tabs.row;
        float y=202+i*46;
        V color=selected?ink:white;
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
            if(i==4){value="OPEN";link=true;}
        }
        box(59,y,686,41,selected?mint:panel,selected?1:.86f,6);
        text(82,y+13,label,15,color,1,0,.4f);
        text(721,y+13,link?value+"    >":"<   "+value+"   >",14,selected?ink:gold,0,1);
    }
    text(63,645,!tabs.page?descriptions[tabs.row]:tabs.page==1?screenHelp[tabs.row]:drivingHelp[tabs.row],12,faint);
    keycap(61,723,pad?"LB  RB":"Q  E","TAB",mint);
    keycap(251,723,pad?"D-PAD":"ARROWS","CHANGE");
    keycap(470,723,pad?"A":"ENTER","SELECT");
    keycap(656,723,pad?"B":"ESC","SAVE & BACK");
    box(868,427,359,237,ink,.92f,14);box(882,427,359,4,pink);
    text(907,455,"GRAPHICS PRESET",11,faint,0,0,1.32f);
    title(906,487,qualityNames[user.quality],39);
    text(909,554,"3D SCALE",11,faint);text(1205,554,quality.label(SCALE),11,white,0,1);
    text(909,586,"VIEW DISTANCE",11,faint);text(1205,586,quality.label(RANGE),11,white,0,1);
    text(909,618,"ADAPTIVE QUALITY",11,faint);text(1205,618,quality.label(ADAPTIVE),11,mint,0,1);
}
