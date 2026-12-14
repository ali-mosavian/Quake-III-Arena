/* Browser platform for id Software's Quake III Arena. GPL-2.0-or-later. */
#include "../code/renderer/tr_local.h"
#include "../code/client/client.h"
#include "../code/client/snd_local.h"
#include <SDL/SDL.h>
#include <emscripten.h>
#include <emscripten/html5.h>
void Sys_QueEvent(int, sysEventType_t, int, int, int, void *);
void Web_ClientActiveTexture(GLenum unit);
void IN_Init(void);
static SDL_Surface *screen;
qboolean ( * qwglSwapIntervalEXT )( int );
static void Web_MultiTexCoord(GLenum unit, GLfloat s, GLfloat t) { ri.Error(ERR_FATAL,"Immediate multitexture requires r_primitives 2"); }
void GLimp_Init(void) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) ri.Error(ERR_FATAL, "SDL: %s", SDL_GetError());
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    screen = SDL_SetVideoMode(960, 600, 0, SDL_OPENGL);
    if (!screen) ri.Error(ERR_FATAL, "WebGL: %s", SDL_GetError());
    glConfig.vidWidth = 960; glConfig.vidHeight = 600;
    glConfig.windowAspect = 960.0f / 600.0f;
    glConfig.colorBits = 24; glConfig.depthBits = 24;
    glConfig.deviceSupportsGamma = qfalse;
    glConfig.textureCompression = TC_NONE;
    glConfig.textureEnvAddAvailable = qfalse;
    Q_strncpyz(glConfig.vendor_string, (char *)glGetString(GL_VENDOR), sizeof(glConfig.vendor_string));
    Q_strncpyz(glConfig.renderer_string, (char *)glGetString(GL_RENDERER), sizeof(glConfig.renderer_string));
    Q_strncpyz(glConfig.version_string, (char *)glGetString(GL_VERSION), sizeof(glConfig.version_string));
    glConfig.extensions_string[0] = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &glConfig.maxTextureSize);
    glConfig.maxActiveTextures = 2;
    qglActiveTextureARB = glActiveTexture;
    qglClientActiveTextureARB = Web_ClientActiveTexture;
    qglMultiTexCoord2fARB = Web_MultiTexCoord;
    ri.Cvar_Set("r_primitives", "2");
    IN_Init();
}
void GLimp_EndFrame(void) { SDL_GL_SwapBuffers(); }
void GLimp_Shutdown(void) {}
void GLimp_EnableLogging(qboolean enable) {}
void GLimp_LogComment(char *comment) {}
void GLimp_SetGamma(unsigned char r[256], unsigned char g[256], unsigned char b[256]) {}
qboolean GLimp_SpawnRenderThread(void (*fn)(void)) { return qfalse; }
void GLimp_FrontEndSleep(void) {}
void *GLimp_RendererSleep(void) { return NULL; }
void GLimp_WakeRenderer(void *data) {}
void QGL_Shutdown(void) {}
static int keycode(SDLKey key) {
    if(key >= SDLK_F1 && key <= SDLK_F12) return K_F1 + key - SDLK_F1;
    switch(key) {
    case SDLK_UP:return K_UPARROW; case SDLK_DOWN:return K_DOWNARROW;
    case SDLK_LEFT:return K_LEFTARROW; case SDLK_RIGHT:return K_RIGHTARROW;
    case SDLK_LSHIFT:case SDLK_RSHIFT:return K_SHIFT;
    case SDLK_LCTRL:case SDLK_RCTRL:return K_CTRL;
    case SDLK_LALT:case SDLK_RALT:return K_ALT;
    case SDLK_BACKSPACE:return K_BACKSPACE; case SDLK_DELETE:return K_DEL;
    default: return key < 128 ? key : 0;
    }
}
void Sys_SendKeyEvents(void);
static EM_BOOL Web_Keypress(int type, const EmscriptenKeyboardEvent *e, void *unused) {
    /* SDL has now queued the matching keydown; preserve key/character order. */
    Sys_SendKeyEvents();
    if(e->charCode >= 32 && e->charCode < 127 && !e->ctrlKey && !e->altKey)
        Sys_QueEvent(0,SE_CHAR,e->charCode,0,0,NULL);
    return EM_FALSE;
}
void IN_Init(void) {
    static qboolean registered;
    SDL_EnableUNICODE(1);
    if(!registered) {
        emscripten_set_keypress_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW,NULL,EM_FALSE,Web_Keypress);
        registered=qtrue;
    }
}
void IN_Shutdown(void) {}
void IN_Frame(void) {}
void Sys_SendKeyEvents(void) {
    SDL_Event e; int k;
    while(SDL_PollEvent(&e)) switch(e.type) {
    case SDL_KEYDOWN:case SDL_KEYUP:
        k=keycode(e.key.keysym.sym);
        if(k) Sys_QueEvent(0,SE_KEY,k,e.type==SDL_KEYDOWN,0,NULL);
        break;
    case SDL_MOUSEMOTION: Sys_QueEvent(0,SE_MOUSE,e.motion.xrel,e.motion.yrel,0,NULL); break;
    case SDL_MOUSEBUTTONDOWN:case SDL_MOUSEBUTTONUP:
        k=e.button.button==1?K_MOUSE1:e.button.button==3?K_MOUSE2:K_MOUSE3;
        Sys_QueEvent(0,SE_KEY,k,e.type==SDL_MOUSEBUTTONDOWN,0,NULL); break;
    }
}
static int audioPos;
static void audio(void *unused, Uint8 *stream, int length) {
    int pos=audioPos;
    int bytes=dma.samples*2, first=bytes-pos;
    if(first>length) first=length;
    memcpy(stream,dma.buffer+pos,first);
    if(length>first) memcpy(stream+first,dma.buffer,length-first);
    audioPos=(pos+length)%bytes;
}
qboolean SNDDMA_Init(void) {
    SDL_AudioSpec want, have;
    memset(&want,0,sizeof(want)); want.freq=22050; want.format=AUDIO_S16LSB;
    want.channels=2; want.samples=1024; want.callback=audio;
    dma.channels=2; dma.samplebits=16; dma.speed=22050;
    audioPos=0; dma.samples=32768; dma.submission_chunk=1; dma.buffer=calloc(dma.samples,2);
    if(SDL_OpenAudio(&want,&have)<0) return qfalse;
    SDL_PauseAudio(0); return qtrue;
}
int SNDDMA_GetDMAPos(void) { return audioPos/2; }
void SNDDMA_Shutdown(void) { SDL_CloseAudio(); }
void SNDDMA_BeginPainting(void) {}
void SNDDMA_Submit(void) {}
void Com_Memset(void *dest, const int val, const size_t count) { memset(dest,val,count); }
void Com_Memcpy(void *dest, const void *src, const size_t count) { memcpy(dest,src,count); }
void Snd_Memset(void *dest, const int val, const size_t count) { memset(dest,val,count); }
void Sys_SnapVector(float *v) { v[0]=rintf(v[0]); v[1]=rintf(v[1]); v[2]=rintf(v[2]); }
/* The launcher and validation tools can enqueue ordinary engine console commands. */
EMSCRIPTEN_KEEPALIVE void Web_Command(const char *text) {
    Cbuf_AddText(text);
    Cbuf_AddText("\n");
}
