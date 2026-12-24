#pragma once
// Minimal 64-bit ABI for SDL2 and desktop OpenGL 3.3. Windows loads GL functions
// from the active graphics driver via SDL2.
#include <cstdint>
#include <cstddef>
using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
struct SDL_Window;
struct SDL_GameController;
struct SDL_Joystick;
struct SDL_AudioSpec {
    int freq;
    u16 format;
    u8 channels, silence;
    u16 samples, padding;
    u32 size;
    void (*callback)(void*, u8*, int);
    void* userdata;
};
union SDL_Event {
    u32 type;
    struct {u32 type,time,window; u8 event;} window;
    struct {u32 type,time,window; u8 state,repeat,pad[2]; int scancode;} key;
    struct {u32 type,time; int32_t which; u8 button,state,pad[2];} button;
    struct {u32 type,time,window,which,state;int x,y,dx,dy;} motion;
    struct {u32 type,time,window,which;u8 button,state,clicks,pad;int x,y;} mouse;
    struct {u32 type,time,window,which;int x,y;u32 direction;} wheel;
    u8 padding[56];
    uint64_t align;
};
struct SDL_DisplayMode {u32 format;int w,h,refresh;void* data;};
extern "C" {
void SDL_SetMainReady();
struct SDL_RWops;
struct SDL_Surface;
SDL_Surface* SDL_LoadBMP_RW(SDL_RWops*,int);
void SDL_SetWindowIcon(SDL_Window*,SDL_Surface*);
void SDL_FreeSurface(SDL_Surface*);
SDL_RWops* SDL_RWFromFile(const char*,const char*);
int64_t SDL_RWsize(SDL_RWops*);
size_t SDL_RWread(SDL_RWops*,void*,size_t,size_t);
int SDL_RWclose(SDL_RWops*);
int SDL_OpenURL(const char*);
const char* SDL_GetScancodeName(int);
void* SDL_GL_GetProcAddress(const char*);
int SDL_ShowSimpleMessageBox(u32,const char*,const char*,SDL_Window*);
int SDL_GetWindowDisplayIndex(SDL_Window*);
int SDL_GetNumDisplayModes(int);
int SDL_GetDisplayMode(int,int,SDL_DisplayMode*);
int SDL_GetDesktopDisplayMode(int,SDL_DisplayMode*);
int SDL_SetWindowDisplayMode(SDL_Window*,const SDL_DisplayMode*);
void SDL_SetWindowSize(SDL_Window*,int,int);
void SDL_SetWindowPosition(SDL_Window*,int,int);
void SDL_GetWindowSize(SDL_Window*,int*,int*);
int SDL_Init(u32);
void SDL_Quit();
const char* SDL_GetError();
int SDL_GL_SetAttribute(int,int);
SDL_Window* SDL_CreateWindow(const char*,int,int,int,int,u32);
void SDL_DestroyWindow(SDL_Window*);
void* SDL_GL_CreateContext(SDL_Window*);
void SDL_GL_DeleteContext(void*);
int SDL_GL_SetSwapInterval(int);
void SDL_GL_GetDrawableSize(SDL_Window*, int*, int*);
void SDL_GL_SwapWindow(SDL_Window*);
int SDL_SetWindowFullscreen(SDL_Window*,u32);
int SDL_ShowCursor(int);
int SDL_PollEvent(SDL_Event*);
const u8* SDL_GetKeyboardState(int*);
int SDL_NumJoysticks();
int SDL_IsGameController(int);
SDL_GameController* SDL_GameControllerOpen(int);
SDL_Joystick* SDL_GameControllerGetJoystick(SDL_GameController*);
int32_t SDL_JoystickInstanceID(SDL_Joystick*);
int SDL_GameControllerGetAttached(SDL_GameController*);
void SDL_GameControllerClose(SDL_GameController*);
int16_t SDL_GameControllerGetAxis(SDL_GameController*,int);
u8 SDL_GameControllerGetButton(SDL_GameController*,int);
uint64_t SDL_GetPerformanceCounter();
uint64_t SDL_GetPerformanceFrequency();
void SDL_Delay(u32);
int SDL_InitSubSystem(u32);
u32 SDL_OpenAudioDevice(const char*,int,const SDL_AudioSpec*,SDL_AudioSpec*,int);
void SDL_PauseAudioDevice(u32,int);
void SDL_CloseAudioDevice(u32);
char* SDL_GetPrefPath(const char*,const char*);
char* SDL_GetBasePath();
void SDL_free(void*);
#ifndef _WIN32
int uncompress(u8*,unsigned long*,const u8*,unsigned long);
#endif
}
#define KAZE_GL_LIST(GLFN) \
    GLFN(const u8*,glGetString,(u32)) \
    GLFN(u32,glGetError,()) \
    GLFN(void,glClearColor,(float,float,float,float)) \
    GLFN(void,glClear,(u32)) \
    GLFN(void,glViewport,(int,int,int,int)) \
    GLFN(void,glEnable,(u32)) \
    GLFN(void,glDisable,(u32)) \
    GLFN(void,glDepthMask,(u8)) \
    GLFN(void,glDepthFunc,(u32)) \
    GLFN(void,glBlendFunc,(u32,u32)) \
    GLFN(void,glGenVertexArrays,(int,u32*)) \
    GLFN(void,glBindVertexArray,(u32)) \
    GLFN(void,glGenBuffers,(int,u32*)) \
    GLFN(void,glBindBuffer,(u32,u32)) \
    GLFN(void,glBufferData,(u32,intptr_t,const void*,u32)) \
    GLFN(void,glVertexAttribPointer,(u32,int,u32,u8,int,const void*)) \
    GLFN(void,glEnableVertexAttribArray,(u32)) \
    GLFN(void,glDrawArrays,(u32,int,int)) \
    GLFN(u32,glCreateShader,(u32)) \
    GLFN(void,glShaderSource,(u32,int,const char*const*,const int*)) \
    GLFN(void,glCompileShader,(u32)) \
    GLFN(void,glGetShaderiv,(u32,u32,int*)) \
    GLFN(void,glGetShaderInfoLog,(u32,int,int*,char*)) \
    GLFN(u32,glCreateProgram,()) \
    GLFN(void,glAttachShader,(u32,u32)) \
    GLFN(void,glLinkProgram,(u32)) \
    GLFN(void,glGetProgramiv,(u32,u32,int*)) \
    GLFN(void,glGetProgramInfoLog,(u32,int,int*,char*)) \
    GLFN(void,glUseProgram,(u32)) \
    GLFN(int,glGetUniformLocation,(u32,const char*)) \
    GLFN(void,glUniform1i,(int,int)) \
    GLFN(void,glUniform1f,(int,float)) \
    GLFN(void,glUniform3f,(int,float,float,float)) \
    GLFN(void,glUniformMatrix4fv,(int,int,u8,const float*)) \
    GLFN(void,glGenTextures,(int,u32*)) \
    GLFN(void,glActiveTexture,(u32)) \
    GLFN(void,glBindTexture,(u32,u32)) \
    GLFN(void,glTexParameteri,(u32,u32,int)) \
    GLFN(void,glTexImage2D,(u32,int,int,int,int,int,u32,u32,const void*)) \
    GLFN(void,glGenerateMipmap,(u32)) \
    GLFN(void,glGenFramebuffers,(int,u32*)) \
    GLFN(void,glBindFramebuffer,(u32,u32)) \
    GLFN(void,glFramebufferTexture2D,(u32,u32,u32,u32,int)) \
    GLFN(void,glGenRenderbuffers,(int,u32*)) \
    GLFN(void,glBindRenderbuffer,(u32,u32)) \
    GLFN(void,glRenderbufferStorage,(u32,u32,int,int)) \
    GLFN(void,glFramebufferRenderbuffer,(u32,u32,u32,u32)) \
    GLFN(void,glBlitFramebuffer,(int,int,int,int,int,int,int,int,u32,u32)) \
    GLFN(u32,glCheckFramebufferStatus,(u32)) \
    GLFN(void,glDrawBuffer,(u32)) \
    GLFN(void,glReadBuffer,(u32)) \
    GLFN(void,glReadPixels,(int,int,int,int,u32,u32,void*)) \
    GLFN(void,glFinish,())
#ifdef _WIN32
#define GL_DECLARE(ret,name,args) inline ret (*name)args=nullptr;
KAZE_GL_LIST(GL_DECLARE)
inline bool loadGL(){
#define GL_LOAD(ret,name,args) name=reinterpret_cast<decltype(name)>(SDL_GL_GetProcAddress(#name)); if(!name)return false;
    KAZE_GL_LIST(GL_LOAD)
#undef GL_LOAD
    return true;
}
#else
#define GL_DECLARE(ret,name,args) extern "C" ret name args;
KAZE_GL_LIST(GL_DECLARE)
inline bool loadGL(){return true;}
#endif
#undef GL_DECLARE
#undef KAZE_GL_LIST
constexpr u32 SDL_FULLSCREEN_DESKTOP = 0x1001, SDL_OPENGL = 2, SDL_RESIZABLE = 32;
constexpr u32 GL_TEXTURE_2D=0xde1, GL_FRAMEBUFFER=0x8d40, GL_FLOAT=0x1406, GL_ARRAY_BUFFER=0x8892;
constexpr u32 GL_BLEND=0xbe2, GL_DEPTH_TEST=0xb71, GL_COLOR_BUFFER_BIT=0x4000, GL_DEPTH_BUFFER_BIT=0x100;
