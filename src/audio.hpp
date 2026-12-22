#pragma once
#include "simulation.hpp"
// All synthesis runs on SDL's audio callback. Only atomic targets cross threads.
struct Audio {
    u32 device=0;
    std::atomic<float> pitch{0},power{0},slide{0},crash{0},wind{0},volume{0},music{0};
    float tone=0,phase=0,beat=0,noise=0,level=0,bass=0,lead=0;
    unsigned bar=0;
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
        pitch=(33+g.car.rpm*116)*(g.focus?.59f:1)*(g.user.car>=BUS?.65f:1);
        power=drive?.065f+.125f*input.throttle+.055f*input.brake:0;
        slide=drive?clamp((g.car.slip-3)/12.f)*.21f:0;
        crash=drive?g.car.impact*.4f:0;
        wind=drive?g.rain*.043f+g.car.speed()*.00054f:0;
        music=g.user.music?.072f:0.f;
        volume=g.user.volume*.094f;
    }
    static void generate(void* state,u8* output,int size){
        static_cast<Audio*>(state)->fill(reinterpret_cast<float*>(output),size/8);
    }
    void fill(float* stream,int n){
        float hz=pitch.load(),amount=power.load(),skid=slide.load(),hit=crash.load();
        float gain=volume.load(),hiss=wind.load(),song=music.load();
        static constexpr float notes[]={55,43.654f,65.406f,49};
        static constexpr float ratios[]={4,6,8,9,6,4,8,6};
        for(int i=0;i<n;i++){
            tone+=.0023f*(hz-tone);
            level+=.003f*(amount-level);
            phase+=tau*tone/48000;
            if(phase>tau*2)phase-=tau*2;
            float whiteNoise=rng.range(-1,1);
            noise+=.122f*(whiteNoise-noise);
            float motor=sinf(phase)+.48f*sinf(2*phase)+.27f*sinf(3.5f*phase)+noise*.59f;
            float sample=motor*level+noise*hit+whiteNoise*hiss+skid*(.45f*sinf(phase*8+noise)+noise);
            if(song>0){
                float root=notes[(bar/16)%4];
                beat+=7.6f/48000;
                if(beat>=1){beat-=1;bar++;}
                bass=modulo(bass+tau*root/48000,tau);
                lead=modulo(lead+tau*root*ratios[bar%8]/48000,tau);
                float kick=bar%4==0?1.8f*sinf(beat*56)*expf(-beat*7):0;
                sample+=(kick+sinf(bass)+.54f*sinf(lead)*(1-beat)+
                    whiteNoise*expf(-beat*14)*(bar%8==4?1.6f:.37f))*song;
            }
            stream[i*2]=stream[i*2+1]=clamp(sample*gain,-1,1);
        }
    }
};
