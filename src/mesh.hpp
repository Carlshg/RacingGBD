#pragma once
#include "core.hpp"
#include <unordered_map>

struct Glyph {
    short x,y,w,h,l,t,adv,cap,padding;
    float width() const{return adv/(16.f*cap);}
};
std::unordered_map<int,Glyph> glyphs;
constexpr float atlasSize=1536.f;

void loadType(){
    char* base=SDL_GetBasePath();
    string path=string(base?base:"")+"assets/type.bin"; SDL_free(base);
    FILE* file=openGameFile(path);
    if(!file){fprintf(stderr,"Missing %s\n",path.c_str());exit(1);}
    u32 count=0;
    if(!fread(&count,4,1,file)||count>1000) exit(1);
    while(count--){
        u32 key; Glyph g;
        if(!fread(&key,4,1,file)||!fread(&g,18,1,file)) exit(1);
        glyphs[key]=g;
    }
    unsigned long size=atlasSize*atlasSize;
    vector<u8> data(size);
#ifdef _WIN32
    // The Windows packager expands the atlas before zipping the game.
    size_t read=fread(data.data(),1,size,file);
    fclose(file);
    if(read!=size)exit(1);
#else
    vector<u8> zip(size);
    size_t n=fread(zip.data(),1,zip.size(),file);
    fclose(file);
    if(uncompress(data.data(),&size,zip.data(),n)||size!=data.size()) exit(1);
#endif
    u32 tex; glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
    glTexImage2D(GL_TEXTURE_2D,0,0x8229,atlasSize,atlasSize,0,0x1903,0x1401,data.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,0x2801,0x2703);glTexParameteri(GL_TEXTURE_2D,0x2800,0x2601);
}

enum Material {
    MATTE=0, ROAD, SEA, NEON, LAMP, GLASS, PAINT, OFFICES, SIGN, STRIPE, MOUNTAIN,
    BRAKE, GRASS, HEADLAMP, SHADE, CLOUD, RUBBER, DECAL, BEACON, BLOSSOM, HALO, CANOPY, FLEXIBLE, CONCRETE, GRAVEL
};
struct Vertex {
    V p;
    int8_t nx,ny,nz,mat;
    u8 r,g,b,a;
    float u,v;
};
u8 byte(float f){return u8(clamp(f)*255+.5f);}
struct Basis {
    V o{},x{1,0,0},y=up,z{0,0,1};
    V dir(V p)const{return x*p.x+y*p.y+z*p.z;}
    V operator()(V p)const{return o+dir(p);}
};
Basis at(V p,float heading=0){return {p,right(heading),up,-fwd(heading)};}

// Geometry builders are shared by streamed cars, static scenery and effects.
struct Mesh {
    vector<Vertex> v;
    void foliage(size_t first,float floor,bool flexible){
        // Unused UVs hold the height above the root and original shading.
        for(size_t i=first;i<v.size();i++){
            auto& pt=v[i];
            pt.u=std::max(0.f,pt.p.y-floor);pt.v=pt.mat;
            pt.mat=flexible?FLEXIBLE:CANOPY;
        }
    }
    Basis m;
    float alpha=1;
    void put(V p,V n,V c,int mat,float u=0,float w=0){
        v.push_back({m(p),int8_t(n.x*126),int8_t(n.y*126),int8_t(n.z*126),int8_t(mat),
                    byte(c.x),byte(c.y),byte(c.z),byte(alpha),u,w});
    }
    void tri(V a,V b,V c,V col,int mat=MATTE,V n={}){
        n=m.dir(len2(n)>0?n:norm(cross(b-a,c-a)));
        put(a,n,col,mat);put(b,n,col,mat);put(c,n,col,mat);
    }
    void quad(V a,V b,V c,V d,V col,int mat=MATTE,V n={}){
        n=m.dir(len2(n)>0?n:norm(cross(b-a,c-a)));
        put(a,n,col,mat);put(b,n,col,mat);put(c,n,col,mat);
        put(a,n,col,mat);put(c,n,col,mat);put(d,n,col,mat);
    }
    void glyph(V p,V r,V down,const Glyph& g,V col,int mat=SIGN){
        V a=p+(r*g.l+down*g.t)/g.cap,b=a+r*(float(g.w)/g.cap);
        V c=b+down*(float(g.h)/g.cap),d=c-(b-a),n=m.dir(norm(cross(d-a,b-a)));
        float x=g.x/atlasSize,y=g.y/atlasSize,xx=(g.x+g.w)/atlasSize,yy=(g.y+g.h)/atlasSize;
        put(a,n,col,mat,x,y);put(b,n,col,mat,xx,y);put(c,n,col,mat,xx,yy);
        put(a,n,col,mat,x,y);put(c,n,col,mat,xx,yy);put(d,n,col,mat,x,yy);
    }
    void word(V p,V dir,const string& text,float h,V c,int font=1,int mat=SIGN){
        if(glyphs.empty())return; // Headless vehicle checks have no font atlas.
        float w=0;
        for(char ch:text)w+=glyphs[font*65536+ch].width();
        V start=p-dir*(w*h*.5f)+up*(h*.5f);
        for(char ch:text){
            auto& g=glyphs[font*65536+ch];
            glyph(start,dir*h,-up*h,g,c,mat);
            start+=dir*(g.width()*h);
        }
    }
    void kanji(V center,V dir,const std::u32string& str,float h,V col,bool vertical=false){
        V step=vertical?-up:dir;
        V a=center-step*((str.size()-1)*.55f*h)+up*(h*.52f)-dir*(h*.56f);
        for(auto ch:str){
            auto g=glyphs.find(131072+ch);
            if(g!=glyphs.end()) glyph(a,dir*h,-up*h,g->second,col);
            a+=step*(h*1.1f);
        }
    }
    void box(V p,V size,V col,int mat=MATTE){
        V a=p-size*.5f,b=p+size*.5f;
        V c{a.x,a.y,b.z},d{b.x,a.y,b.z},e{b.x,a.y,a.z};
        V f{a.x,b.y,a.z},g{a.x,b.y,b.z},h{b.x,b.y,a.z};
        quad(c,d,b,g,col,mat);quad(e,a,f,h,col,mat);
        quad(a,c,g,f,col,mat);quad(d,e,h,b,col,mat);
        quad(g,b,h,f,col,mat);quad(c,a,e,d,col,mat);
    }
    void tube(V a,V b,float r,float end,V col,int sides=6,int mat=MATTE,bool caps=true){
        V axis=norm(b-a);
        V x=norm(cross(axis,fabsf(axis.y)>.95f?V{0,0,1}:up)),z=cross(axis,x);
        V u=x;
        for(int i=1;i<=sides;i++){
            float t=tau*i/sides;
            V w=x*cosf(t)+z*sinf(t);
            quad(a+u*r,a+w*r,b+w*end,b+u*end,col,mat);
            if(caps){
                tri(b,b+u*end,b+w*end,col,mat,axis);
                tri(a,a+w*r,a+u*r,col,mat,-axis);
            }
            u=w;
        }
    }
    void beam(V a,V b,float r,V col,int mat=MATTE){tube(a,b,r,r,col,4,mat,false);}
    void rock(V p,V size,V col,int mat=MATTE,int sides=7){
        auto ring=[&](int i,float off){
            float a=(i+off)*tau/sides;
            return p+V{cosf(a)*size.x*(.91f+.08f*sinf(i*13.7f)),size.y*(off-.31f),sinf(a)*size.z};
        };
        V top=p+up*size.y,bot=p-up*size.y;
        for(int i=0;i<sides;i++){
            int j=(i+1)%sides;
            V a=ring(i,0),b=ring(j,0),c=ring(i,.56f),d=ring(j,.56f);
            tri(a,b,c,col,mat);tri(c,b,d,col*.96f,mat);
            tri(top,c,d,col,mat,norm(cross(d-top,c-top)));
            tri(bot,b,a,col*.87f,mat,-up);
        }
    }
};
struct Buffer {
    u32 vao=0,vbo=0; int size=0;
    void upload(Mesh& mesh,bool stream=false){
        size=mesh.v.size();if(!size)return;
        if(!vao){
            glGenVertexArrays(1,&vao);glBindVertexArray(vao);glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
            glVertexAttribPointer(0,3,GL_FLOAT,0,sizeof(Vertex),nullptr);
            glVertexAttribPointer(1,4,0x1400,0,sizeof(Vertex),(void*)12);
            glVertexAttribPointer(2,4,0x1401,1,sizeof(Vertex),(void*)16);
            glVertexAttribPointer(3,2,GL_FLOAT,0,sizeof(Vertex),(void*)20);
            for(int i=0;i<4;i++)glEnableVertexAttribArray(i);
        }
        glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,size*sizeof(Vertex),mesh.v.data(),stream?0x88e0:0x88e4);
        mesh.v.clear();
    }
    void draw() const {if(size){glBindVertexArray(vao);glDrawArrays(4,0,size);}}
};
