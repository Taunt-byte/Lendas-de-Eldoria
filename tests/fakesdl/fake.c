/* SDL falsa para testes headless: valida arquivos e conta chamadas */
#include "SDL.h"
#include "SDL_image.h"
#include "SDL_ttf.h"
#include "SDL_mixer.h"
#include <stdarg.h>
#include <sys/stat.h>
struct SDL_Window { int fs; }; struct SDL_Renderer { int x; }; struct SDL_Texture { int w,h; char tag[600]; Uint8 mr,mg,mb,ma; };
struct SDL_RWops { FILE *f; }; struct _TTF_Font { int size; char path[400]; }; struct Mix_Chunk { int x; }; struct _Mix_Music { int x; };
int fake_missing_files = 0, fake_draws = 0, fake_textures_alive = 0, fake_warnings = 0, fake_errors = 0;
Uint8 fake_keys[SDL_NUM_SCANCODES];
static SDL_Event q[256]; static int qh=0, qt=0;
void fake_push_key(SDL_Scancode sc, int down){ SDL_Event e; memset(&e,0,sizeof e); e.type = down?SDL_KEYDOWN:SDL_KEYUP; e.key.keysym.scancode=sc; q[qt++%256]=e; fake_keys[sc]=(Uint8)down; }
static Uint64 fake_clock = 0; static char base[512];
static int exists(const char*p){ struct stat st; int ok = stat(p,&st)==0; if(!ok){ fake_missing_files++; printf("  [FALTA] %s\n", p);} return ok; }
static SDL_Texture *newtex(int w,int h){ SDL_Texture *t=calloc(1,sizeof *t); t->w=w; t->h=h; t->mr=t->mg=t->mb=t->ma=255; strcpy(t->tag,"?"); fake_textures_alive++; return t; }
FILE *fake_trace = NULL; static Uint8 dr,dg,db,da;
void fake_trace_frame(const char *path){ fake_trace = fopen(path,"w"); }
void fake_trace_end(void){ if(fake_trace){ fclose(fake_trace); fake_trace=NULL; } }
int SDL_Init(Uint32 f){(void)f;return 0;} void SDL_Quit(void){} const char *SDL_GetError(void){return "fake";}
void SDL_Log(const char *fmt, ...){ (void)fmt; }
void SDL_LogWarn(int c, const char *fmt, ...){ (void)c; va_list a; va_start(a,fmt); printf("  WARN: "); vprintf(fmt,a); printf("\n"); va_end(a); fake_warnings++; }
void SDL_LogError(int c, const char *fmt, ...){ (void)c; va_list a; va_start(a,fmt); printf("  ERROR: "); vprintf(fmt,a); printf("\n"); va_end(a); fake_errors++; }
char *SDL_GetBasePath(void){ return strdup(base); } void fake_set_base(const char*b){ snprintf(base,sizeof base,"%s",b); }
void SDL_free(void*p){free(p);} void *SDL_malloc(size_t n){return malloc(n);} char *SDL_strdup(const char*s){return strdup(s);}
int SDL_strcasecmp(const char*a,const char*b){ return strcasecmp(a,b);} 
size_t SDL_strlcpy(char*d,const char*s,size_t n){ size_t l=strlen(s); if(n){ size_t c=l<n-1?l:n-1; memcpy(d,s,c); d[c]=0;} return l; }
void *SDL_memset(void*d,int c,size_t n){return memset(d,c,n);} void *SDL_memcpy(void*d,const void*s,size_t n){return memcpy(d,s,n);}
int SDL_snprintf(char*b,size_t n,const char*f,...){ va_list a; va_start(a,f); int r=vsnprintf(b,n,f,a); va_end(a); return r; }
int SDL_atoi(const char*s){return atoi(s);} Sint64 SDL_strtoll(const char*s,char**e,int b){return strtoll(s,e,b);} double SDL_strtod(const char*s,char**e){return strtod(s,e);}
float SDL_floorf(float x){return floorf(x);}
SDL_Window *SDL_CreateWindow(const char*t,int x,int y,int w,int h,Uint32 f){(void)t;(void)x;(void)y;(void)w;(void)h;(void)f; return calloc(1,sizeof(SDL_Window));}
void SDL_SetWindowMinimumSize(SDL_Window*w,int a,int b){(void)w;(void)a;(void)b;} void SDL_DestroyWindow(SDL_Window*w){free(w);}
int SDL_SetWindowFullscreen(SDL_Window*w,Uint32 f){w->fs=(int)f;return 0;}
SDL_bool SDL_SetHint(const char*a,const char*b){(void)a;(void)b;return SDL_TRUE;}
SDL_Renderer *SDL_CreateRenderer(SDL_Window*w,int i,Uint32 f){(void)w;(void)i;(void)f;return calloc(1,sizeof(SDL_Renderer));}
void SDL_DestroyRenderer(SDL_Renderer*r){free(r);}
int SDL_RenderSetLogicalSize(SDL_Renderer*r,int w,int h){(void)r;(void)w;(void)h;return 0;}
int SDL_RenderSetIntegerScale(SDL_Renderer*r,SDL_bool b){(void)r;(void)b;return 0;}
void SDL_RenderGetScale(SDL_Renderer*r,float*x,float*y){(void)r;*x=3;*y=3;}
int SDL_SetRenderDrawBlendMode(SDL_Renderer*r,SDL_BlendMode m){(void)r;(void)m;return 0;}
int SDL_SetRenderDrawColor(SDL_Renderer*r,Uint8 a,Uint8 b,Uint8 c,Uint8 d){(void)r;dr=a;dg=b;db=c;da=d;return 0;}
int SDL_RenderClear(SDL_Renderer*r){(void)r; if(fake_trace) fprintf(fake_trace,"clear %d %d %d\n",dr,dg,db); return 0;} void SDL_RenderPresent(SDL_Renderer*r){(void)r;}
int SDL_RenderFillRect(SDL_Renderer*r,const SDL_Rect*x){(void)r;fake_draws++; if(fake_trace) fprintf(fake_trace,"fill %d %d %d %d %d %d %d %d\n",x->x,x->y,x->w,x->h,dr,dg,db,da); return 0;}
int SDL_RenderDrawRect(SDL_Renderer*r,const SDL_Rect*x){(void)r;fake_draws++; if(fake_trace) fprintf(fake_trace,"rect %d %d %d %d %d %d %d %d\n",x->x,x->y,x->w,x->h,dr,dg,db,da); return 0;}
static void chk(SDL_Texture*t){ if(!t){printf("  ERRO: textura NULL desenhada\n"); fake_errors++;} }
static void tr(SDL_Texture*t,const SDL_Rect*s,float dx,float dy,float dw,float dh,double a,int f){ if(!fake_trace||!t) return; int sx=0,sy=0,sw=t->w,sh=t->h; if(s){sx=s->x;sy=s->y;sw=s->w;sh=s->h;} fprintf(fake_trace,"copy %d %d %d %d %.3f %.3f %.3f %.3f %.1f %d %d %d %d %d %s\n",sx,sy,sw,sh,dx,dy,dw,dh,a,f,t->mr,t->mg,t->mb,t->ma,t->tag); }
int SDL_RenderCopy(SDL_Renderer*r,SDL_Texture*t,const SDL_Rect*s,const SDL_Rect*d){(void)r;chk(t);fake_draws++; if(d) tr(t,s,d->x,d->y,d->w,d->h,0,0); else tr(t,s,0,0,480,270,0,0); return 0;}
int SDL_RenderCopyEx(SDL_Renderer*r,SDL_Texture*t,const SDL_Rect*s,const SDL_Rect*d,const double a,const SDL_Point*c,const SDL_RendererFlip f){(void)r;(void)c;chk(t);fake_draws++; tr(t,s,d->x,d->y,d->w,d->h,a,(int)f); return 0;}
int SDL_RenderCopyF(SDL_Renderer*r,SDL_Texture*t,const SDL_Rect*s,const SDL_FRect*d){(void)r;chk(t);fake_draws++; tr(t,s,d->x,d->y,d->w,d->h,0,0); return 0;}
static SDL_PixelFormat fmt = { SDL_PIXELFORMAT_RGBA32 };
SDL_Surface *SDL_CreateRGBSurfaceWithFormat(Uint32 fl,int w,int h,int dp,Uint32 f){(void)fl;(void)dp;(void)f; SDL_Surface*s=calloc(1,sizeof *s); s->w=w;s->h=h;s->pitch=w*4;s->pixels=calloc((size_t)w*h,4);s->format=&fmt;return s;}
void SDL_FreeSurface(SDL_Surface*s){ if(s){free(s->pixels);free(s);} }
Uint32 SDL_MapRGBA(const SDL_PixelFormat*f,Uint8 r,Uint8 g,Uint8 b,Uint8 a){(void)f;return (Uint32)r|((Uint32)g<<8)|((Uint32)b<<16)|((Uint32)a<<24);}
SDL_Texture *SDL_CreateTextureFromSurface(SDL_Renderer*r,SDL_Surface*s){(void)r; SDL_Texture*t=newtex(s->w,s->h); if(s->fake_tag[0]) strcpy(t->tag,s->fake_tag); else snprintf(t->tag,sizeof t->tag,"surface:%dx%d",s->w,s->h); return t;}
void SDL_DestroyTexture(SDL_Texture*t){ if(t){free(t);fake_textures_alive--;} }
int SDL_SetTextureColorMod(SDL_Texture*t,Uint8 a,Uint8 b,Uint8 c){chk(t); if(t){t->mr=a;t->mg=b;t->mb=c;} return 0;}
int SDL_SetTextureAlphaMod(SDL_Texture*t,Uint8 a){chk(t); if(t) t->ma=a; return 0;}
int SDL_SetTextureBlendMode(SDL_Texture*t,SDL_BlendMode m){(void)m;chk(t);return 0;}
SDL_RWops *SDL_RWFromFile(const char*p,const char*m){ FILE*f=fopen(p,m); if(!f){exists(p);return NULL;} SDL_RWops*r=malloc(sizeof *r); r->f=f; return r;}
Sint64 SDL_RWsize(SDL_RWops*r){ long c=ftell(r->f); fseek(r->f,0,SEEK_END); long s=ftell(r->f); fseek(r->f,c,SEEK_SET); return s;}
size_t SDL_RWread(SDL_RWops*r,void*p,size_t a,size_t b){return fread(p,a,b,r->f);} int SDL_RWclose(SDL_RWops*r){fclose(r->f);free(r);return 0;}
int SDL_PollEvent(SDL_Event*e){ if(qh==qt) return 0; *e=q[qh++%256]; return 1; }
const Uint8 *SDL_GetKeyboardState(int*n){ if(n)*n=SDL_NUM_SCANCODES; return fake_keys; }
const char *SDL_GetScancodeName(SDL_Scancode s){ static char b[8]; snprintf(b,8,"K%d",(int)s); return b; }
Uint32 SDL_GetTicks(void){ return (Uint32)(fake_clock/1000); } Uint64 SDL_GetPerformanceCounter(void){ fake_clock += 16667; return fake_clock; }
Uint64 SDL_GetPerformanceFrequency(void){ return 1000000; } void SDL_Delay(Uint32 ms){(void)ms;}
int SDL_ShowSimpleMessageBox(Uint32 f,const char*t,const char*m,SDL_Window*w){(void)f;(void)t;(void)w;printf("MSGBOX: %s\n",m);return 0;}
int IMG_Init(int f){return f;} void IMG_Quit(void){}
SDL_Texture *IMG_LoadTexture(SDL_Renderer*r,const char*p){(void)r; if(!exists(p)) return NULL; SDL_Texture*t=newtex(64,64); snprintf(t->tag,sizeof t->tag,"img:%s",p); return t;}
int TTF_Init(void){return 0;} void TTF_Quit(void){}
TTF_Font *TTF_OpenFont(const char*p,int s){ if(!exists(p)) return NULL; TTF_Font*f=malloc(sizeof *f); f->size=s; snprintf(f->path,sizeof f->path,"%s",p); return f;}
void TTF_CloseFont(TTF_Font*f){free(f);} void TTF_SetFontHinting(TTF_Font*f,int h){(void)f;(void)h;}
int TTF_FontLineSkip(const TTF_Font*f){return f->size*5/4;}
int TTF_SizeUTF8(TTF_Font*f,const char*s,int*w,int*h){ int n=0; for(const unsigned char*p=(const unsigned char*)s;*p;p++) if((*p&0xC0)!=0x80) n++; if(w)*w=n*f->size*55/100; if(h)*h=f->size*5/4; return 0;}
SDL_Surface *TTF_RenderUTF8_Blended(TTF_Font*f,const char*s,SDL_Color c){ int w,h; TTF_SizeUTF8(f,s,&w,&h); SDL_Surface*su=calloc(1,sizeof *su); su->w=w; su->h=h; snprintf(su->fake_tag,sizeof su->fake_tag,"text|%s|%d|%d,%d,%d|%s",f->path,f->size,c.r,c.g,c.b,s); return su;}
int Mix_Init(int f){return f;} void Mix_Quit(void){} int Mix_OpenAudio(int a,Uint16 b,int c,int d){(void)a;(void)b;(void)c;(void)d;return 0;} void Mix_CloseAudio(void){}
int Mix_AllocateChannels(int n){return n;}
Mix_Chunk *Mix_LoadWAV(const char*p){ return exists(p)? malloc(sizeof(Mix_Chunk)):NULL; } Mix_Music *Mix_LoadMUS(const char*p){ return exists(p)? malloc(sizeof(Mix_Music)):NULL; }
void Mix_FreeChunk(Mix_Chunk*c){free(c);} void Mix_FreeMusic(Mix_Music*m){free(m);}
int fake_sfx_played=0, fake_music_changes=0;
int Mix_PlayChannel(int c,Mix_Chunk*k,int l){(void)c;(void)l; if(!k) return -1; fake_sfx_played++; return 0;}
int Mix_FadeInMusic(Mix_Music*m,int l,int ms){(void)m;(void)l;(void)ms;fake_music_changes++;return 0;}
int Mix_FadeOutMusic(int ms){(void)ms;return 0;} int Mix_HaltMusic(void){return 0;} int Mix_HaltChannel(int c){(void)c;return 0;}
int Mix_VolumeMusic(int v){return v;} int Mix_Volume(int c,int v){(void)c;return v;}
