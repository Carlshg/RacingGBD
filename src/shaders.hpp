#pragma once
#include "core.hpp"
u32 shaderProgram(const char* vert,const char* frag){
    u32 prog=glCreateProgram();
    for(int s=0;s<2;s++){
        u32 shader=glCreateShader(s?0x8b30:0x8b31);
        glShaderSource(shader,1,s?&frag:&vert,nullptr);glCompileShader(shader);
        int ok=0; glGetShaderiv(shader,0x8b81,&ok);
        if(!ok){char msg[4096]{};glGetShaderInfoLog(shader,sizeof(msg),nullptr,msg);fprintf(stderr,"%s\n",msg);exit(1);}
        glAttachShader(prog,shader);
    }
    glLinkProgram(prog);
    int ok=0;glGetProgramiv(prog,0x8b82,&ok);
    if(!ok){char msg[4096]{};glGetProgramInfoLog(prog,sizeof(msg),nullptr,msg);fprintf(stderr,"%s\n",msg);exit(1);}
    return prog;
}
void uniform(u32 p,const char* name,float x){glUniform1f(glGetUniformLocation(p,name),x);}
void uniform(u32 p,const char* name,int x){glUniform1i(glGetUniformLocation(p,name),x);}
void uniform(u32 p,const char* name,V v){glUniform3f(glGetUniformLocation(p,name),v.x,v.y,v.z);}
void uniform(u32 p,const char* name,Mat m){glUniformMatrix4fv(glGetUniformLocation(p,name),1,0,m.a);}
const string plantMotion=R"(#version 330 core
layout(location=0) in vec3 p;
layout(location=1) in vec4 normalMat;
layout(location=3) in vec2 st;
uniform vec3 car,dir,dimensions;
uniform float time;
uniform vec3 climate; // fog density, storm strength, lightning
vec3 wind(){
    if(normalMat.w<20.5||normalMat.w>22.5)return p;
    vec3 v=p;
    vec2 delta=p.xz-car.xz;
    float dist=dot(delta,delta);
    if(dist>160000.)return p;
    float sway=sin(p.x*.31+p.z*.17+time*1.63)+.46*sin(time*3.1+p.z*.54);
    v.xz+=vec2(.024,.012)*(sway+climate.y*(3.3+1.6*sway))*min(8.,st.x)*(1.-smoothstep(60000.,160000.,dist));
    if(normalMat.w>21.5 && dist<80. && abs(p.y-car.y-st.x)<2.){
        vec2 lateral=vec2(-dir.z,dir.x);
        float side=dot(delta,lateral);
        vec2 gap=abs(vec2(side,dot(delta,dir.xz)))-dimensions.xy;
        float touch=1.-smoothstep(-.2,1.3,max(gap.x,gap.y));
        float bend=touch*smoothstep(.0,1.3,st.x);
        v.xz+=lateral*sign(side)*bend*1.28;
        v.y-=min(1.7,st.x)*bend*.8;
    }
    return v;
}
)";
const string shadowVS=plantMotion+R"(
uniform mat4 light;
uniform bool lampPass;
void main(){
    // Surface paint and luminous ramp arrows sit a few centimetres above
    // the road to avoid z-fighting. They must not block a grazing beam.
    int mat=int(normalMat.w);
    if(lampPass && (mat==4 || mat==9 || mat==17))gl_Position=vec4(0.,0.,2.,1.);
    else gl_Position=light*vec4(wind(),1);
}
)";
const char* shadowFS=R"(#version 330 core
void main(){}
)";
const char* skyVS=R"(#version 330 core
out vec2 uv;
void main(){
    uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2)*2.-1.;
    gl_Position=vec4(uv,1.,1.);
})";
const char* skyFS=R"(#version 330 core
in vec2 uv;
out vec4 outColor;
uniform vec3 forward,side,top,lightDir,horizon,zenith;
uniform float time,night,haze,dusk;
uniform vec3 climate;
float hash(vec2 p){vec3 a=fract(p.xyx*.1031);a+=dot(a,a.yzx+33.33);return fract((a.x+a.y)*a.z);}
float noise(vec2 p){
    vec2 i=floor(p),f=fract(p); f=f*f*(3.-2.*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
void main(){
    vec3 ray=normalize(forward+uv.x*side+uv.y*top);
    vec3 sky=mix(horizon,zenith,smoothstep(-.12,.62,ray.y));
    float l=max(dot(ray,lightDir),0.);
    float warm=dusk*(1.-haze);
    vec3 sunrise=mix(vec3(1.,.57,.35),vec3(.97,.37,.45),smoothstep(.04,.31,ray.y));
    sunrise=mix(sunrise,vec3(.24,.18,.52),smoothstep(.24,.71,ray.y));
    sky=mix(sky,sunrise,warm*(1.-night*.78));
    sky+=vec3(1.,.7,.26)*pow(l,17.)*.35*(1.-haze*.7);
    vec2 st=ray.xz/max(.015,ray.y);
    float stars=step(.995,hash(floor(st*26.)))*max(0.,1.-length(fract(st*26.)-.5)*4.);
    sky+=stars*night*(1.-haze);
    vec2 p=st*1.72-vec2(time*.017,time*.007);
    float c=noise(p)*.57+noise(p*2.35)*.27+noise(p*5.7)*.12+noise(p*13.)*.04;
    float clouds=smoothstep(.555,.57,c+haze*.24)*smoothstep(.005,.145,ray.y);
    vec3 cloud=mix(vec3(.82,.89,1.),vec3(1.,.994,.966),smoothstep(.618,.646,c));
    cloud=mix(cloud,vec3(.16,.18,.32),night)* (1.-.33*haze);
    cloud=mix(cloud,mix(vec3(.49,.27,.54),vec3(1.,.66,.47),pow(l,6.)),warm*.82);
    vec3 finalSky=mix(sky,cloud,clouds*(.94-warm*.32));
    float glow=pow(l,135.)*.5+pow(l,610.)*.34;
    finalSky+=vec3(1.,.65,.32)*glow*(1.-haze);
    float disc=smoothstep(.9986-.00045*warm,.9988-.00045*warm,l);
    finalSky=mix(finalSky,vec3(1.,.995,.79),disc*(1.-haze*.9)*(1.-night));
    if(climate.y>0.){
        float mass=noise(st*2.7-vec2(.16,.064)*time);
        vec3 storm=mix(zenith*.72,horizon,.16+.55*smoothstep(.22,.91,.61*c+.39*mass));
        finalSky=mix(finalSky,storm,climate.y*smoothstep(-.05,.34,ray.y));
        // A broad glow in one cloud bank, followed by delayed thunder.
        finalSky+=vec3(.39,.48,.64)*climate.z*pow(max(0.,dot(ray,normalize(vec3(.39,.41,-1.)))),5.);
    }
    outColor=vec4(mix(finalSky,horizon,climate.x*.94),1);
})";
const string sceneVS=plantMotion+R"(
layout(location=2) in vec4 rgba;
out vec3 pos;
flat out vec3 n;
flat out int kind;
out vec4 tint,shadow;
out vec2 uv;
uniform mat4 camera,light;
void main(){
    kind=int(normalMat.w>20.5&&normalMat.w<22.5?st.y:normalMat.w);
    pos=wind();n=normalMat.xyz/126.;
    uv=st;tint=rgba;
    shadow=light*vec4(pos,1);
    gl_Position=camera*vec4(pos,1);
})";
const char* sceneFS=R"(#version 330 core
in vec3 pos;
flat in vec3 n;
flat in int kind;
in vec4 tint,shadow;
in vec2 uv;
out vec4 outColor;
uniform sampler2D type;
uniform sampler2DShadow depths;
uniform sampler2D lightMap;
uniform sampler2D puddles;
uniform vec3 wetSurface,wetNormal;
// The lens is the right headlamp in local coordinates. Mirror its X
// coordinate for the other lamp. Body space has negative Z at the nose.
struct CarLights { mat4 frame; vec3 lens; };
uniform CarLights player,traffic[4];
uniform mat4 lampClip;
uniform sampler2DShadow lampDepth;
uniform bool lampShadows;
uniform float lamps,polish;
uniform vec3 eye,lightDir,horizon,zenith,car,dir,under,dimensions;
uniform float night,time,haze,rain,dusk,viewRange,shadows,focus;
uniform float waterFilm;
uniform vec3 climate;
float hash(vec2 v){vec3 p=fract(v.xyx*.1031);p+=dot(p,p.yzx+33.33);return fract((p.x+p.y)*p.z);}
// Work in the lamp plane, so a road pitching up by ten degrees
// receives the same light as a flat road under the same car.
float lowBeam(vec3 p,vec3 lens,float reach){
    float ahead=lens.z-p.z;
    if(ahead<=0. || ahead>=reach)return 0.;
    float spread=.54+.235*ahead;
    vec2 side=(p.xx-vec2(lens.x,-lens.x))/spread;
    vec2 beams=exp(-side*side);
    float intensity=max(beams.x,beams.y)+.18*min(beams.x,beams.y);
    // A broad lower spill lights the pavement. Feather the upper edge
    // above the slightly dipped beam, without a world-height cutoff.
    float vertical=p.y-lens.y+.026*ahead;
    float cutoff=1.-smoothstep(.15+.034*ahead,.54+.082*ahead,vertical);
    float spill=smoothstep(-.86-min(4.,.31*ahead),-.16-min(2.6,.15*ahead),vertical);
    float falloff=smoothstep(.04,2.4,ahead)*(1.-smoothstep(6.,reach,ahead));
    return intensity*cutoff*spill*falloff;
}
float patches(vec2 p){
    vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
void main(){
    bool paved=kind==1 || kind==9 || kind==23;
    if(wetSurface.x<0. && (dot(pos-car,wetNormal)<.10 || paved || kind==24))discard;
    if(kind==20){
        float r=dot(uv,uv);
        float spread=exp(-r*4.8)*.26+exp(-r*27.)*.52;
        outColor=vec4(tint.rgb,tint.a*spread);
        return;
    }
    vec3 c=tint.rgb;
    vec3 toEye=eye-pos;
    float d=length(toEye);
    vec3 look=toEye/max(d,.01);
    float sun=max(dot(n,lightDir),0.);
    vec3 q=shadow.xyz*.5+.5;
    float shade=1.;
    float fade=smoothstep(.405,.498,max(abs(q.x-.5),abs(q.y-.5)));
    if(shadows>.5 && fade<1. && q.z<1. && q.z>0.){
        q.z-=.00048+.001*(1.-sun);
        float visibility=texture(depths,q);
        if(shadows>1.5&&d<80.){
            vec2 tap=vec2(.00062,.00029);
            if(shadows>2.5)tap*=.61;
            visibility=(visibility+texture(depths,q+vec3(tap,0.))+texture(depths,q-vec3(tap,0.))+
                texture(depths,q+vec3(-tap.y,tap.x,0.))+texture(depths,q+vec3(tap.y,-tap.x,0.)))*.2;
        }
        if(shadows>2.5&&d<80.){
            vec2 more=vec2(.00067,.00028);
            visibility=(visibility*5.+texture(depths,q+vec3(more,0.))+texture(depths,q-vec3(more,0.))+
                texture(depths,q+vec3(-more.y,more.x,0.))+texture(depths,q+vec3(more.y,-more.x,0.)))/9.;
        }
        shade=mix(visibility,1.,fade);
    }
    float light=sun*shade*(1.-haze*.68);
    vec3 ambience=mix(vec3(.695,.723,.832),vec3(.215,.237,.461),night);
    vec3 diffuse=ambience+(.12*n.y)+mix(vec3(.47,.415,.315),vec3(.07,.093,.13),night)*light;
    diffuse+=dusk*vec3(.35,.03,-.103)*light;
    diffuse*=mix(vec3(1.),vec3(1.02,.86,.92),dusk);
    vec4 pool=texture(lightMap,pos.xz/4096.+.5);
    float interior=(kind!=2&&kind!=10)?smoothstep(.42,2.9,-pos.y):0.;
    bool parking=(abs(pos.x+100.)<74.&&abs(pos.z-79.)<53.)||
                 (abs(pos.x-1300.)<74.&&abs(pos.z-879.)<53.);
    if(parking&&pos.y>6.&&pos.y<23.5)interior=max(interior,.54);
    float evening=max(max(night,dusk*.52),interior);
    diffuse=mix(diffuse,vec3(.39,.46,.64)+.11*max(n.y,0.),interior);
    // Warm low sun reflected from the road and cool fill on shaded faces.
    diffuse+=dusk*(1.-night)*vec3(.14,.052,.014)*(1.-abs(n.y))*(1.-interior);
    diffuse+=vec3(.012,.036,.076)*(1.-shade)*(1.-night);
    diffuse*=1.-pool.a*.43;
    diffuse*=1.-.28*climate.y*(1.-interior);
    diffuse+=climate.z*vec3(.21,.25,.32)*max(0.,n.y)*(1.-interior);
    diffuse+=pool.rgb*evening*(.34+.87*max(0.,n.y))*(paved?1.:1.-smoothstep(8.,30.,pos.y-car.y));
    vec3 color=c*diffuse;
    float distanceFog=d/viewRange;
    float fog=smoothstep(.015,1.08,distanceFog)*.89;
    vec3 body=(player.frame*vec4(pos,1.)).xyz;
    vec2 local=vec2(body.x,-body.z);
    if(paved||kind==12||kind==24){
        if(paved&&n.y>.65){
            bool line=kind==9,slab=kind==23;
            float grain=(hash(floor(pos.xz*26.))-.5)*(1.-smoothstep(8.,45.,d));
            float film=waterFilm*(1.-smoothstep(.0,.42,interior));
            color+=vec3(grain*(line?.009:slab?.018:.034));
            color*=1.-film*(slab?.12:line?.055:.24);
            if((film>0.||evening>0.)&&polish>.5){
                // Small pools fill depressions in rough asphalt. Concrete
                // stays diffuse, while lane paint carries a narrow highlight.
                float poolMask=0.;
                if(!line&&!slab&&film>.04&&d<105.){
                    float level=patches(pos.xz*vec2(.51,.32))*.74+patches(pos.zx*1.4)*.26;
                    poolMask=smoothstep(.78-film*.38,.86-film*.28,level)*(1.-smoothstep(66.,105.,d));
                }
                float smoothness=slab?.21:line?.69:.37+.61*poolMask;
                float rough=1.-smoothness;
                float fresnel=pow(1.-clamp(dot(look,n),0.,1.),2.);
                float wet=film*(.21+.79*fresnel)*smoothness;
                // Open stretches reflect the storm sky even where there
                // are no buildings or cars in the local reflection pass.
                vec3 ray=reflect(-look,n);
                vec3 clouds=mix(horizon,zenith,smoothstep(.04,.77,ray.y));
                color=mix(color,clouds,wet*(.36+.08*haze));
                float reflection=max(dot(ray,lightDir),0.);
                float spec=pow(reflection,12.+47.*smoothness)*shade;
                color+=film*smoothness*spec*vec3(.58,.54,.51)*(1.-haze*.7);
                color+=vec3(1.,.38,.14)*spec*dusk*(.13+.61*wet);
                vec2 smear=pos.xz+look.xz*(1.9+grain*rough*1.9);
                color+=texture(lightMap,smear/4096.+.5).rgb*evening*(.066+film*.34)*smoothness;
                if(wetSurface.x>0. && wet>.005 && d<92.){
                    vec2 st=gl_FragCoord.xy*wetSurface.xy;
                    // Fade as the road curves away from the local plane,
                    // independent of its absolute altitude or steepness.
                    float gap=abs(dot(pos-car,wetNormal));
                    float nearPlane=1.-smoothstep(.14+.005*d,.68+.026*d,gap);
                    nearPlane*=smoothstep(.942,.998,dot(n,wetNormal));
                    float fleck=hash(floor(pos.xz*vec2(16.,21.)))-.5;
                    float ripple=sin(pos.x*8.+pos.z*6.+time*9.)*.0014*rain*poolMask;
                    st+=vec2(fleck*.004,grain*.026)*rough+vec2(0.,ripple);
                    vec2 dy=vec2(0.,.001+rough*(.009+abs(fleck)*.023));
                    vec4 mirror=texture(puddles,st)*.50+
                        (texture(puddles,st-dy)+texture(puddles,st+dy))*.25;
                    float strength=nearPlane*wet*.94*(1.-smoothstep(50.,92.,d));
                    color=color*(1.-strength*mirror.a)+mirror.rgb*strength*(1.+night*.21);
                }
                if(d<105.&&film+interior>0.){
                    vec2 offset=look.xz*(1.14+grain*1.9*rough);
                    vec3 streak=texture(lightMap,(smear+offset*2.)/4096.+.5).rgb;
                    streak+=texture(lightMap,(smear+offset*4.)/4096.+.5).rgb;
                    if(polish>1.5){
                        streak+=texture(lightMap,(smear+offset*6.)/4096.+.5).rgb*.77;
                        streak+=texture(lightMap,(smear+offset*8.)/4096.+.5).rgb*.5;
                    }
                    color+=streak*evening*(film*.23+interior*.07)*smoothness*(.84+grain*.42);
                }
            }
        }
        // Unsealed surfaces darken as they absorb rain, without a mirror.
        if(kind==24||kind==12)color*=1.-waterFilm*(kind==24?.29:.12);
        vec2 box=abs(local)-dimensions.xy;
        float dist=length(max(box,0.));
        float contact=1.-smoothstep(.55,2.4,abs(body.y));
        color*=1.-.65*contact*(1.-smoothstep(-.09,.75,dist));
        color+=contact*under*(1.-smoothstep(0.,1.14,dist))*(.175+.76*night)*smoothstep(-.2,.04,max(box.x,box.y));
        if(d<80. && shadows>1.5)for(int j=0;j<4;j++){
            if(traffic[j].lens.x<=0.)continue;
            vec3 diff=(traffic[j].frame*vec4(pos,1.)).xyz;
            vec2 footprint=vec2(traffic[j].lens.x*1.29,-traffic[j].lens.z*.83);
            float gap=length(max(vec2(0.),abs(diff.xz)-footprint));
            color*=1.-.48*(1.-smoothstep(.0,.68,gap))*(1.-smoothstep(.38,1.25,abs(diff.y)));
        }
        if(local.y<0.)color+=vec3(1.,.012,.045)*(.17+evening)*exp(-abs(box.y)*(.9-.42*rain)-abs(abs(local.x)-.68)*2.7)*(.48+1.32*lamps);
    }
    if(kind==2){
        float t=time*1.15;
        vec2 st=pos.xz;
        float swell=sin(dot(st,vec2(.46,.22))-1.8*t)+.64*sin(dot(st,vec2(-.2,.83))-.91*t);
        float ripples=sin(st.x*1.72-st.y*2.15+t*3.2+swell)+.67*sin(st.y*2.83+t+st.x*.72);
        float wave=swell+.7*ripples;
        float fresnel=pow(1.-abs(look.y),3.);
        vec3 water=mix(vec3(.026,.42,.55),vec3(.06,.68,.73),.52+.22*swell);
        water*=1.-.49*climate.y;
        color=mix(water*diffuse,horizon,.12+.48*fresnel+.057*wave);
        float crest=smoothstep(1.73-.45*climate.y,2.38-.36*climate.y,wave);
        color+=vec3(.47,.59,.63)*crest*(1.-night*.81)*(1.-smoothstep(38.,210.,d));
        float bank=1980.-max(abs(st.x),abs(st.y));
        if(st.y>290.&&st.y<490.)bank=min(st.y-290.,490.-st.y);
        else if(st.x>21.&&st.x<815.&&st.y>=490.&&st.y<1230.)
            bank=min(min(st.x-21.,815.-st.x),1230.-st.y);
        if(st.x>21.&&st.x<815.&&st.y<490.&&st.y>390.)bank=100.;
        color+=vec3(.35,.52,.57)*(1.-smoothstep(.2,2.4,abs(bank)+.61*wave))*(1.-.75*night);
        float trail=pow(max(0.,dot(normalize(-look.xz),normalize(lightDir.xz))),68.);
        color+=vec3(1.,.59,.25)*trail*(.37+max(0.,wave)*.58)*dusk*(1.-haze);
        fog=smoothstep(120.,min(2100.,viewRange),d);
    }
    if(kind==5||kind==6){
        vec3 refl=reflect(-look,n);
        float sky=smoothstep(.06,.68,refl.y);
        float spec=pow(max(0.,dot(refl,lightDir)),42.)*(1.-night)*shade;
        if(kind==5){
            color=mix(c*.58,mix(horizon,zenith,.78),sky*.35+.035);
            color+=step(.57,sky)*vec3(.05,.037,.058)+vec3(.045,.054,.06)*smoothstep(.38,.72,abs(refl.y));
        }else{
            color=c*(diffuse+.10+night*.22)+vec3(.15,.16,.18)*sky*(1.-abs(dot(look,n)));
        }
        float rim=pow(1.-clamp(dot(n,look),0.,1.),3.);
        color+=spec*.55+(horizon*vec3(.19,.17,.22)+pool.rgb*evening*.32)*rim;
        if(kind==6)color+=pool.rgb*evening*(.08+.24*rim);
    }
    if(kind==7&&abs(n.y)<.2&&pos.y>3.){
        vec2 at=vec2(abs(n.z)>.5?pos.x:pos.z,pos.y);
        // Group window proportions and lighting by facade.
        float style=hash(floor(c.rb*64.));
        vec2 cell=at*vec2(style<.34?.23:style<.66?.34:.47,style<.5?.27:.31);
        vec2 f=fract(cell);
        float pattern=hash(floor(cell));
        if(f.x>(style<.4?.04:.17) && f.y>(style>.69?.49:.27)){
            vec3 glass=mix(vec3(.13,.21,.38),vec3(.49,.74,.85),pattern*.34+min(1.,pos.y/98.)*.65);
            color=mix(color*.72,glass*diffuse,.76);
            vec3 lit=mix(vec3(.44,.9,1.),vec3(1.,.72,.35),step(.71,pattern));
            if(pattern>.42)color=mix(color,lit,night*.97);
        }
    }
    if(kind==10){
        color=c*mix(vec3(1.),vec3(.21,.25,.5),night);
        color=mix(color,color*vec3(1.18,.79,.92)+vec3(.12,.014,.08),dusk);
        fog=.22+.64*haze+.16*dusk;
    }
    if(kind==8||kind==17){
        if(texture(type,uv).r<.4)discard;
        color=c*(kind==8?1.12:.9);
    }
    if(kind==3||kind==18)color=c*1.28+vec3(.13,.065,.037);
    if(kind==11)color=c*(.83+night*.28);
    if(kind==4||kind==13)color=c*(.9+night*.25);
    if(kind==14)color=c;
    if(kind==19)color=c*(diffuse*.66+vec3(.51,.42,.45)*(1.-.56*night)) + vec3(.07,.01,.025);
    if(d<95. && evening+haze>.02 && kind!=14){
        float cone=lowBeam(body,player.lens,60.);
        if(lampShadows && cone>.001){
            vec4 clip=lampClip*vec4(pos,1.);
            vec3 uvz=.5+.5*clip.xyz/clip.w;
            float edge=max(abs(uvz.x-.5),abs(uvz.y-.5));
            if(edge<.5 && uvz.z>0.){
                // The shallow incidence on asphalt needs more bias than
                // a vertical surface facing the bumper.
                uvz.z-=.00017+.00089*abs(n.y);
                float lit=texture(lampDepth,uvz);
                cone*=mix(.12+.88*lit,1.,smoothstep(.42,.50,edge));
            }
        }
        color+=cone*(evening+haze*.19)*vec3(.69,.65,.55)*(.43+c*.55);
        color+=vec3(.072,.079,.065)*evening*cone*cone*(1.-smoothstep(7.,23.,-body.z));
        if(paved)for(int j=0;j<4;j++){
            if(traffic[j].lens.x<=0.)continue;
            vec3 diff=(traffic[j].frame*vec4(pos,1.)).xyz;
            color+=vec3(.43,.39,.29)*evening*lowBeam(diff,traffic[j].lens,26.);
            float behind=diff.z+traffic[j].lens.z;
            if(abs(diff.y)<2. && behind>0. && behind<7.)
                color+=vec3(.55,.015,.045)*evening*(1.-smoothstep(.2,2.,abs(diff.x)))*(1.-smoothstep(0.,7.,behind));
        }
    }
    // Extinction is in metres, independent of the selected draw distance.
    float density=climate.x*(.017-.007*smoothstep(12.,165.,pos.y))+.0021*climate.y;
    fog=1.-(1.-clamp(fog,0.,1.))*exp(-density*max(0.,d-7.)*(1.-interior));
    color=mix(color,horizon,fog);
    color=mix(color,vec3(.4*color.r,.66*color.g+.25,.82*color.b+.24),.32*focus);
    outColor=vec4(color,tint.a);
})";
