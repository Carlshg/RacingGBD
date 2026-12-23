#pragma once
#include "simulation.hpp"
// All synthesis runs on SDL's audio callback. Only atomic targets cross threads.
struct Audio {
    u32 device=0;
    std::atomic<float> pitch{0},power{0},slide{0},crash{0},wind{0},volume{0};
    std::atomic<float> leaves{0},metal{0},rumble{0},spray{0},jet{0};
    std::atomic<float> rubber{0},texture{0};
    float scrub=0,center=.11f,low=0,band=0,grit=0,flutter=0;
    std::atomic<int> station{0};
    float tone=0,phase=0,beat=0,noise=0,level=0,bass=0,lead=0;
    unsigned bar=0;
    int playing=0;
    float mixLevel=0,pad=0,deep=0,lowWind=0;
    RNG rng;
    void start(){
        if(SDL_InitSubSystem(0x10))return;
        SDL_AudioSpec desired={48000,0x8120,2,0,512,0,0,generate,this};
        device=SDL_OpenAudioDevice(nullptr,0,&desired,nullptr,0);
        if(device)SDL_PauseAudioDevice(device,0);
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
        float loose=garageFloor(g.car.p)?0:smooth(.35f,3.8f,g.map.surface(g.car.p).edge);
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
        // Fade through silence before changing the sequencer. Three original
        // eight-bar patterns, with their own tempo, voicing and drum grooves.
        static constexpr float bpm[]={0,119,86,151};
        static constexpr float roots[][8]={
            {},{55,43.654f,65.406f,49,55,43.654f,73.416f,49},
            {65.406f,82.407f,55,43.654f,65.406f,49,55,43.654f},
            {73.416f,55,58.27f,65.406f,73.416f,65.406f,58.27f,49}
        };
        static constexpr float melody[][16]={
            {},{4,6,8,9,6,4,8,6,4,6,8,12,10,9,6,8},
            {6,0,9,0,0,8,0,4,6,0,0,8,9,0,8,0},
            {4,4,8,6,4,6,8,4,3,6,9,6,8,4,6,8}
        };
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
            if(tune!=playing&&mixLevel<=0){
                playing=tune;bar=0;beat=bass=lead=pad=0;
            }
            if(playing){
                mixLevel=clamp(mixLevel+(tune==playing?.00056f:-.00056f));
                beat+=bpm[playing]/(15*48000);
                if(beat>=1){beat-=1;bar++;}
                float root=roots[playing][(bar/16)%8];
                float ratio=melody[playing][(bar/2+bar/64*4)%16];
                unsigned step=bar%16;
                bass=modulo(bass+tau*root/48000,tau);
                lead=modulo(lead+tau*root*ratio/48000,tau);
                pad=modulo(pad+tau*root*3.012f/48000,tau);
                float t=beat+bar%2;
                float pluck=smooth(0,.044f,t)*expf(-t*1.76f)*(1-smooth(1.8f,2,t));
                float line=ratio?pluck*(sinf(lead)+.23f*sinf(lead*2)):0;
                bool down=playing==2?(step==0||step==7||step==10):step%4==0;
                float kick=down?1.35f*sinf(beat*35+4*(1-expf(-beat*20)))*expf(-beat*5):0;
                float drum=whiteNoise*(step%8==4?1.2f*expf(-beat*6):.4f*expf(-t*16));
                float low=.77f*sinf(bass)+.2f*sinf(2*bass);
                if(playing==2){low*=.7f;line+=.41f*sinf(pad)+.28f*sinf(bass*2);}
                if(playing==3){low+=.23f*sinf(3*bass);line+=.42f*pluck*sinf(lead*1.5f);}
                sample+=(kick+drum+low+.8f*line)*.077f*mixLevel;
            }
            stream[i*2]=stream[i*2+1]=clamp(sample*gain,-1,1);
        }
    }
};
