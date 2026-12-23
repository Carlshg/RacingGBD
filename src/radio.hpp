#pragma once
#include "core.hpp"
#define MINIMP3_ONLY_MP3
#define MINIMP3_IMPLEMENTATION
#include "../vendor/minimp3.h"

// Decode packaged stereo music once before SDL starts requesting samples.
// Keep a playhead on each channel so switching back resumes the song.
struct RadioTrack {
    vector<int16_t> pcm;
    size_t cursor=0;
    bool load(const string& path){
        SDL_RWops* file=SDL_RWFromFile(path.c_str(),"rb");
        if(!file)return false;
        int64_t bytes=SDL_RWsize(file);
        vector<u8> mp3(bytes>0&&bytes<8000000?bytes:0);
        bool read=!mp3.empty()&&SDL_RWread(file,mp3.data(),mp3.size(),1)==1;
        SDL_RWclose(file);
        if(!read)return false;
        cursor=0;pcm.clear();
        pcm.reserve(91*48000*2);
        mp3dec_t decoder{};
        mp3dec_init(&decoder);
        for(int i=0;i<bytes;){
            mp3dec_frame_info_t frame{};
            int16_t samples[MINIMP3_MAX_SAMPLES_PER_FRAME];
            int n=mp3dec_decode_frame(&decoder,mp3.data()+i,int(bytes)-i,samples,&frame);
            if(!frame.frame_bytes)break;
            i+=frame.frame_bytes;
            if(!n)continue;
            if(frame.channels!=2||frame.hz!=48000||pcm.size()+2*n>120*48000*2){
                pcm.clear();return false;
            }
            pcm.insert(pcm.end(),samples,samples+2*n);
        }
        return !pcm.empty();
    }
    void mixFrame(float& l,float& r,float gain){
        if(pcm.empty())return;
        l+=pcm[cursor++]*gain;
        r+=pcm[cursor++]*gain;
        if(cursor==pcm.size())cursor=0;
    }
};
