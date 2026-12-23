#pragma once
#include "simulation.hpp"
#include "radio.hpp"
// The SDL callback owns the running mixer. Only atomic targets cross threads.
struct Audio {
    u32 device=0;
    std::atomic<float> pitch{0},power{0},slide{0},crash{0},wind{0},volume{0};
    std::atomic<float> leaves{0},metal{0},rumble{0},spray{0},jet{0};
    std::atomic<float> rubber{0},texture{0};
    float scrub=0,center=.11f,low=0,band=0,grit=0,flutter=0;
    std::atomic<int> station{0};
    float tone=0,phase=0,noise=0,level=0;
    RadioTrack tracks[4];
    int playing=0;
    float mixLevel=0,deep=0,lowWind=0;
    RNG rng;
    bool loadMusic(){
        char* base=SDL_GetBasePath();
        string dir=base?base:"";SDL_free(base);
        bool loaded=true;
        const char* names[]={"","pass","coast","night"};
        for(int i=1;i<=3;i++){
            string file=string("assets/radio/")+names[i]+".mp3";
            if(!tracks[i].load(dir+file)&&!tracks[i].load(file))loaded=false;
        }
        return loaded;
    }
    void start(){
        if(SDL_InitSubSystem(0x10))return;
        SDL_AudioSpec desired={48000,0x8120,2,0,512,0,0,generate,this};
        device=SDL_OpenAudioDevice(nullptr,0,&desired,nullptr,0);
        if(device){
            if(!loadMusic())fprintf(stderr,"Missing or invalid radio tracks. Check assets/radio.\n");
            SDL_PauseAudioDevice(device,0);
        }
    }
    ~Audio(){if(device)SDL_CloseAudioDevice(device);}
    void update(const Game& g,Input input){
        bool drive=g.mode==DRIVE;
        jet=drive?g.car.jet:0;
        pitch=(33+g.car.rpm*116)*(g.focus?.59f:1)*(g.user.car>=BUS?.65f:1);
        power=drive?.065f+.125f*input.throttle+.055f*input.brake:0;
        // Slip moves a damped band of friction noise independently of
        // engine RPM. Wet asphalt hisses and loose surfaces sound coarser.
        float slip=smooth(2.4f,15.f,g.car.slip);
        float loose=g.map.footing(g.car.p).loose;
        float wet=g.car.covered()?0:g.wetness();
        float speed=smooth(4.f,48.f,g.car.speed());
        texture=clamp(loose+.58f*wet);
        rubber=(.068f+.063f*speed+.031f*slip-.043f*loose-.021f*wet)*(g.focus?.75f:1);
        slide=drive&&!g.car.flight&&!g.dip.active?slip*(.55f+.45f*speed)*.021f*g.user.tireVolume:0;
        crash=drive?g.car.impact*.32f:0;
        leaves=drive?g.car.rustle*.074f:0;
        metal=drive?g.car.scrape*.059f:0;
        float open=g.car.covered()?.17f:1;
        wind=drive?(g.rain*.029f+g.storm*.022f)*open+g.car.speed()*.00054f:0;
        rumble=drive?(g.thunder*.55f+g.storm*.075f)*open:0;
        spray=drive?g.rain*open*(.018f+smooth(0,39,g.car.speed())*.11f):0;
        if(drive&&g.dip.active){
            power=0;
            if(g.dip.age>=0){
                spray=.88f*expf(-g.dip.age*3.1f);
                rumble=.49f*expf(-g.dip.age*4);
            }
        }
        station=g.user.music;
        volume=g.user.volume*.094f;
    }
    static void generate(void* state,u8* output,int size){
        static_cast<Audio*>(state)->fill(reinterpret_cast<float*>(output),size/8);
    }
    void fill(float* stream,int n){
        float hz=pitch.load(),amount=power.load(),skid=slide.load(),hit=crash.load();
        float gain=volume.load(),hiss=wind.load(),rustle=leaves.load(),scrape=metal.load();
        float thunder=rumble.load(),wet=spray.load(),boost=jet.load();
        float roughness=texture.load(),frequency=rubber.load();
        int tune=station.load();
        for(int i=0;i<n;i++){
            tone+=.0023f*(hz-tone);
            level+=.003f*(amount-level);
            phase+=tau*tone/48000;
            if(phase>tau*2)phase-=tau*2;
            float whiteNoise=rng.range(-1,1);
            noise+=.122f*(whiteNoise-noise);
            lowWind+=.016f*(whiteNoise-lowWind);
            deep+=.012f*(lowWind-deep);
            float motor=sinf(phase)+.48f*sinf(2*phase)+.27f*sinf(3.5f*phase)+noise*.59f;
            scrub+=(skid-scrub)*(skid>scrub?.0016f:.00043f);
            center+=.00058f*(frequency-center);
            flutter+=.00072f*(whiteNoise-flutter);
            float f=clamp(center*(1+flutter*2.7f),.03f,.195f);
            low+=f*band;
            band+=f*(whiteNoise-low-(.34f+roughness*.74f)*band);
            grit+=.32f*(whiteNoise-grit);
            float tire=band*(1.46f-roughness)+(.36f+roughness*.63f)*(grit-lowWind);
            float sample=motor*level+noise*hit+whiteNoise*hiss+scrub*tire;
            sample+=boost*((noise-lowWind)*.55f+lowWind*.64f+.041f*sinf(phase*5+noise));
            sample+=thunder*deep*(3.3f+noise)+wet*(noise-lowWind);
            sample+=rustle*(whiteNoise-noise)*(.62f+.37f*sinf(phase*.5f))
                    +scrape*(whiteNoise+.58f*sinf(phase*12+noise*4));
            float left=sample,right=sample;
            if(tune!=playing&&mixLevel<=0)playing=tune;
            if(playing){
                mixLevel=clamp(mixLevel+(tune==playing?.00032f:-.00032f));
                tracks[playing].mixFrame(left,right,mixLevel*(.84f/32768.f));
            }
            stream[i*2]=clamp(left*gain,-1,1);
            stream[i*2+1]=clamp(right*gain,-1,1);
        }
    }
};
