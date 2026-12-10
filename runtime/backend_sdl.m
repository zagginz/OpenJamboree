/* SwitchRecomp - Copyright 2026 MZ Labs
   Licensed under the GNU Affero General Public License v3.0, see LICENSE.txt and NOTICE.txt.
   Forks and derived works have to keep the credit to SwitchRecomp by MZ Labs and the startup screen. */
/* macOS backend: an SDL3 window with a Metal layer, keyboard and SDL3 gamepads. The image is shown with Metal
   (CAMetalLayer): video_present_rgba uploads the frame to a texture and draws it letterboxed. The keys are the
   same as on Windows and Linux (backend_x11.c). F1 shows the controls in the log until the renderer can draw the
   settings panel on macOS.
   SWR_BACKGROUND=1 (the test runs): the window is hidden and never focused, and keys and pads are ignored */
#include "rt.h"
#include "settings_ui.h"
#include "splash_img.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_metal.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#include <time.h>

static SDL_Window* win; static SDL_MetalView view; static CAMetalLayer* layer;
static id<MTLDevice> dev; static id<MTLCommandQueue> queue; static id<MTLRenderPipelineState> pipe_, pipe_splash;
static id<MTLTexture> frame_tex; static int tex_w, tex_h;
static PMutex g_draw;
static volatile int g_pw=1280, g_ph=720;   /* drawable size in pixels, set on the main thread */
static int g_fullscreen=0, g_want_fs=1, g_background=0;
static int g_seconds=0, g_maxframes=-1; static char g_shot[1024]; static u64 g_start;
static u64 g_press=0, g_press_at=0, g_press_len=300; static char g_script[8192]; static char g_title[256];
static volatile int g_shot_req; static u64 keys_held; static u64 g_esc_t0;   /* when Esc went down (0 = up): held 1.5 s quits, as on Windows */
static u32* g_last; static int g_lw, g_lh;   /* the last image, for screenshots and the test hash */
extern int g_opt_fps;

void backend_ini(const char* k, const char* v){
  if(!strcmp(k,"fullscreen")) g_want_fs=atoi(v);
  else if(!strcmp(k,"seconds")) g_seconds=atoi(v);
  else if(!strcmp(k,"frames")) g_maxframes=atoi(v);
  else if(!strcmp(k,"shot")) strncpy(g_shot,v,1023);
  else if(!strcmp(k,"press")) g_press=strtoull(v,NULL,16);
  else if(!strcmp(k,"press_at")) g_press_at=strtoull(v,NULL,10);
  else if(!strcmp(k,"press_len")) g_press_len=strtoull(v,NULL,10);
  else if(!strcmp(k,"script")) strncpy(g_script,v,8191);
}

int video_has_gl(void){ return 0; }
int backend_vk_window(void** display, void** surface, int* w, int* h){ (void)display; (void)surface; (void)w; (void)h; return 0; }
void backend_window_size(int* w, int* h){ *w=g_pw; *h=g_ph; }
int backend_glq_ok(void){ return 0; }
int backend_pick_folder(const char* title, char* out, int n){ (void)title; (void)out; (void)n; return 0; }

static void update_size(void){ int w=1, h=1; SDL_GetWindowSizeInPixels(win,&w,&h); g_pw=w>0? w : 1; g_ph=h>0? h : 1; }

/* ---------------------------------------------------------------- Metal presenter */
static const char* SHADERS =
  "#include <metal_stdlib>\nusing namespace metal;\n"
  "struct V { float4 p [[position]]; float2 uv; };\n"
  "vertex V vs(uint i [[vertex_id]], constant float4& r [[buffer(0)]]){\n"
  "  float2 c=float2(i&1,i>>1); V o; o.uv=c;\n"
  "  float2 q=float2(r.x+c.x*r.z, r.y+c.y*r.w); o.p=float4(q.x*2-1, 1-q.y*2, 0, 1); return o; }\n"
  "fragment float4 fs(V v [[stage_in]], texture2d<float> t [[texture(0)]]){\n"
  "  constexpr sampler s(filter::linear, address::clamp_to_edge); return float4(t.sample(s,v.uv).rgb,1); }\n"
  /* the startup screen: coverage texture, k.x = brightness, k.y = scale around the centre */
  "fragment float4 fs_splash(V v [[stage_in]], texture2d<float> t [[texture(0)]], constant float2& k [[buffer(0)]]){\n"
  "  float2 uv=(v.uv-0.5)/k.y+0.5; if(any(uv<0.0) || any(uv>1.0)) return float4(0,0,0,1);\n"
  "  constexpr sampler s(filter::linear, address::clamp_to_edge); return float4(float3(t.sample(s,uv).r*k.x),1); }\n";

static void metal_init(void){
  layer=(__bridge CAMetalLayer*)SDL_Metal_GetLayer(view);
  dev=MTLCreateSystemDefaultDevice(); if(!dev) fatal("No Metal device: OpenJamboree needs a Mac with Metal support.");
  layer.device=dev; layer.pixelFormat=MTLPixelFormatBGRA8Unorm; layer.framebufferOnly=YES;
  queue=[dev newCommandQueue];
  NSError* err=nil; id<MTLLibrary> lib=[dev newLibraryWithSource:[NSString stringWithUTF8String:SHADERS] options:nil error:&err];
  if(!lib) fatal("Metal: the presenter's shaders did not compile: %s",err? [[err localizedDescription] UTF8String] : "?");
  MTLRenderPipelineDescriptor* d=[MTLRenderPipelineDescriptor new];
  d.vertexFunction=[lib newFunctionWithName:@"vs"]; d.fragmentFunction=[lib newFunctionWithName:@"fs"];
  d.colorAttachments[0].pixelFormat=layer.pixelFormat;
  pipe_=[dev newRenderPipelineStateWithDescriptor:d error:&err];
  if(!pipe_) fatal("Metal: the presenter's pipeline failed: %s",err? [[err localizedDescription] UTF8String] : "?");
  d.fragmentFunction=[lib newFunctionWithName:@"fs_splash"]; pipe_splash=[dev newRenderPipelineStateWithDescriptor:d error:&err];
  LOG("video: Metal on %s\n",[[dev name] UTF8String]);
}

/* the frame (RGBA8, R in the low byte) letterboxed into the window. any thread: the game's present calls it */
void video_present_rgba(const u32* px, int w, int h, int stride){
  if(w<=0 || h<=0) return;
  pm_lock(&g_draw);
  @autoreleasepool {
    if(g_lw!=w || g_lh!=h){ free(g_last); g_last=malloc((size_t)w*h*4); g_lw=w; g_lh=h; }
    if(g_last) for(int y=0;y<h;y++) memcpy(g_last+(size_t)y*w,px+(size_t)y*stride,(size_t)w*4);
    if(!frame_tex || tex_w!=w || tex_h!=h){
      MTLTextureDescriptor* td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:NO];
      td.usage=MTLTextureUsageShaderRead; frame_tex=[dev newTextureWithDescriptor:td]; tex_w=w; tex_h=h; }
    [frame_tex replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:px bytesPerRow:(NSUInteger)stride*4];
    int pw=g_pw, ph=g_ph; layer.drawableSize=CGSizeMake(pw,ph);
    id<CAMetalDrawable> dr=[layer nextDrawable];
    if(dr){
      /* fit the image's aspect ratio, black bars on the sides or top and bottom */
      float s= (float)pw/w < (float)ph/h? (float)pw/w : (float)ph/h; float iw=w*s/pw, ih=h*s/ph;
      float r[4]={(1-iw)/2,(1-ih)/2,iw,ih};
      MTLRenderPassDescriptor* rp=[MTLRenderPassDescriptor renderPassDescriptor];
      rp.colorAttachments[0].texture=dr.texture; rp.colorAttachments[0].loadAction=MTLLoadActionClear;
      rp.colorAttachments[0].clearColor=MTLClearColorMake(0,0,0,1); rp.colorAttachments[0].storeAction=MTLStoreActionStore;
      id<MTLCommandBuffer> cb=[queue commandBuffer]; id<MTLRenderCommandEncoder> e=[cb renderCommandEncoderWithDescriptor:rp];
      [e setRenderPipelineState:pipe_]; [e setVertexBytes:r length:sizeof r atIndex:0]; [e setFragmentTexture:frame_tex atIndex:0];
      [e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4]; [e endEncoding];
      [cb presentDrawable:dr]; [cb commit]; }
  }
  pm_unlock(&g_draw);
}

/* ---------------------------------------------------------------- startup screen
   SwitchRECOMP's logo and the copyright notice on black for a second: it fades in, then fades out while it grows a
   little, as the OpenGL renderer draws it (gpu_gl.c splash_play). NOTICE.txt (AGPL section 7 terms) says copies and
   forks keep it */
static void splash_play(double secs){
  if(!pipe_splash) return;
  u8* px=malloc(SPLASH_W*SPLASH_H); if(!px) return; splash_unpack(px);
  MTLTextureDescriptor* td=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR8Unorm width:SPLASH_W height:SPLASH_H mipmapped:NO];
  td.usage=MTLTextureUsageShaderRead; id<MTLTexture> tex=[dev newTextureWithDescriptor:td];
  [tex replaceRegion:MTLRegionMake2D(0,0,SPLASH_W,SPLASH_H) mipmapLevel:0 withBytes:px bytesPerRow:SPLASH_W]; free(px);
  double fin=0.12*secs, vstart=0.55*secs; u64 t0=plat_ns();
  for(;;){ double t=(double)(plat_ns()-t0)/1e9; if(t>=secs) break;
    @autoreleasepool {
      double al=1.0, e=0.0;
      if(t<fin) al=t/fin;
      else if(t>vstart){ e=(t-vstart)/(secs-vstart); e=e*e*(3.0-2.0*e); al=1.0-e; }
      SDL_PumpEvents(); update_size();
      int pw=g_pw, ph=g_ph; layer.drawableSize=CGSizeMake(pw,ph);
      id<CAMetalDrawable> dr=[layer nextDrawable]; if(!dr) continue;
      float s= (float)pw/SPLASH_W < (float)ph/SPLASH_H? (float)pw/SPLASH_W : (float)ph/SPLASH_H; float iw=SPLASH_W*s/pw, ih=SPLASH_H*s/ph;
      float r[4]={(1-iw)/2,(1-ih)/2,iw,ih}; float k[2]={(float)al,(float)(1.0+0.06*e)};
      MTLRenderPassDescriptor* rp=[MTLRenderPassDescriptor renderPassDescriptor];
      rp.colorAttachments[0].texture=dr.texture; rp.colorAttachments[0].loadAction=MTLLoadActionClear;
      rp.colorAttachments[0].clearColor=MTLClearColorMake(0,0,0,1); rp.colorAttachments[0].storeAction=MTLStoreActionStore;
      id<MTLCommandBuffer> cb=[queue commandBuffer]; id<MTLRenderCommandEncoder> en=[cb renderCommandEncoderWithDescriptor:rp];
      [en setRenderPipelineState:pipe_splash]; [en setVertexBytes:r length:sizeof r atIndex:0]; [en setFragmentBytes:k length:sizeof k atIndex:0];
      [en setFragmentTexture:tex atIndex:0]; [en drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4]; [en endEncoding];
      [cb presentDrawable:dr]; [cb commit]; [cb waitUntilScheduled]; } }
}

static void save_ppm(const char* path){
  if(!g_last) return; FILE* f=fopen(path,"wb"); if(!f) return; fprintf(f,"P6\n%d %d\n255\n",g_lw,g_lh);
  for(int i=0;i<g_lw*g_lh;i++){ u32 p=g_last[i]; u8 rgb[3]={(u8)p,(u8)(p>>8),(u8)(p>>16)}; fwrite(rgb,1,3,f); } fclose(f); }

/* ---------------------------------------------------------------- window */
static void set_fullscreen(int on){
  if(on==g_fullscreen || g_background) return;
  SDL_SetWindowFullscreen(win,on); if(on) SDL_HideCursor(); else SDL_ShowCursor(); g_fullscreen=on; }

static void set_title(const char* status){
  char speed[32]="", title[416];
  if(swr_speed_available()) snprintf(speed,sizeof speed,"  |  Speed: %dx",swr_speed());
  snprintf(title,sizeof title,"%s%s%s%s",g_title,speed,status? "  |  " : "",status? status : "");
  SDL_SetWindowTitle(win,title); }

static const char* HELP=
  "SwitchRecomp - controls\n\n"
  "Controller: same as the Switch controller (buttons by position).\n\n"
  "Keyboard:\n"
  "  Arrows = D-Pad     W A S D = Left stick    I J K L = Right stick\n"
  "  X / Space = A    Z = B    C = X    V = Y\n"
  "  Q = L   E = R   1 = ZL   3 = ZR   Enter = +   Backspace = -\n\n"
  "F3 = screenshot   F4 = FPS limit 60 / unlimited   F5 = diagnostic dump (trace)\n"
  "F8 = fast-forward   F10 = normal speed   F9 = one Joy-Con   F11 / Option+Enter = fullscreen   hold Esc = quit\n"
  "(on a Mac keyboard, hold fn for the F keys)";

void video_init(const char* title){
  const char* bg=getenv("SWR_BACKGROUND"); g_background= bg && *bg=='1';
  snprintf(g_title,sizeof g_title,"%s - SwitchRecomp",title);
  pm_init(&g_draw);
  /* buttons by position like on Windows and Linux, and pads keep working while the window isn't in front */
  SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
  if(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMEPAD)) fatal("SDL could not start: %s",SDL_GetError());
  SDL_WindowFlags fl=SDL_WINDOW_METAL|SDL_WINDOW_RESIZABLE|SDL_WINDOW_HIGH_PIXEL_DENSITY;
  if(g_background) fl|=SDL_WINDOW_HIDDEN|SDL_WINDOW_NOT_FOCUSABLE;
  win=SDL_CreateWindow(g_title,1280,720,fl); if(!win) fatal("Could not open the game window: %s",SDL_GetError());
  view=SDL_Metal_CreateView(win); if(!view) fatal("Could not create the Metal view: %s",SDL_GetError());
  metal_init(); update_size(); set_title(NULL);
  if(g_want_fs && !g_background) set_fullscreen(1);
  splash_play(1.0);
  g_start=plat_ns();
}

/* ---------------------------------------------------------------- SDL3 gamepads */
static SDL_Gamepad* g_gp;
static i32 dz(i32 v){ return (v>-7000 && v<7000)? 0 : v; }
static void pad_poll(u64* b, i32* lx, i32* ly, i32* rx, i32* ry){
  if(g_background) return;
  if(g_gp && !SDL_GamepadConnected(g_gp)){ SDL_CloseGamepad(g_gp); g_gp=NULL; LOG("controllers: disconnected\n"); }
  if(!g_gp){ int n=0; SDL_JoystickID* ids=SDL_GetGamepads(&n);
    for(int i=0;i<n && !g_gp;i++) g_gp=SDL_OpenGamepad(ids[i]);
    SDL_free(ids); if(!g_gp) return;
    LOG("controllers: %s\n",SDL_GetGamepadName(g_gp)? SDL_GetGamepadName(g_gp) : "connected"); }
  /* by position: SDL's east button is the Switch's A, south B, north X, west Y */
  static const struct { int sdl, bit; } m[]={{SDL_GAMEPAD_BUTTON_EAST,0},{SDL_GAMEPAD_BUTTON_SOUTH,1},{SDL_GAMEPAD_BUTTON_NORTH,2},{SDL_GAMEPAD_BUTTON_WEST,3},
    {SDL_GAMEPAD_BUTTON_LEFT_STICK,4},{SDL_GAMEPAD_BUTTON_RIGHT_STICK,5},{SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,6},{SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,7},
    {SDL_GAMEPAD_BUTTON_START,10},{SDL_GAMEPAD_BUTTON_BACK,11},{SDL_GAMEPAD_BUTTON_DPAD_LEFT,12},{SDL_GAMEPAD_BUTTON_DPAD_UP,13},
    {SDL_GAMEPAD_BUTTON_DPAD_RIGHT,14},{SDL_GAMEPAD_BUTTON_DPAD_DOWN,15}};
  for(unsigned i=0;i<sizeof m/sizeof m[0];i++) if(SDL_GetGamepadButton(g_gp,(SDL_GamepadButton)m[i].sdl)) *b|=1ull<<m[i].bit;
  if(SDL_GetGamepadAxis(g_gp,SDL_GAMEPAD_AXIS_LEFT_TRIGGER)>7700) *b|=1ull<<8;
  if(SDL_GetGamepadAxis(g_gp,SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)>7700) *b|=1ull<<9;
  /* SDL's Y axes point down, the Switch's up */
  i32 x=SDL_GetGamepadAxis(g_gp,SDL_GAMEPAD_AXIS_LEFTX), y=-(i32)SDL_GetGamepadAxis(g_gp,SDL_GAMEPAD_AXIS_LEFTY);
  i32 x2=SDL_GetGamepadAxis(g_gp,SDL_GAMEPAD_AXIS_RIGHTX), y2=-(i32)SDL_GetGamepadAxis(g_gp,SDL_GAMEPAD_AXIS_RIGHTY);
  if(y>32767) y=32767; if(y2>32767) y2=32767;
  if(!*lx && !*ly){ *lx=dz(x); *ly=dz(y); } if(!*rx && !*ry){ *rx=dz(x2); *ry=dz(y2); }
}

/* ---------------------------------------------------------------- keyboard */
/* keys -> HidNpadButton bits, the same layout as on Windows and Linux */
static u64 keymap(SDL_Keycode k){
  switch(k){ case SDLK_X: case SDLK_SPACE: return 1ull<<0; case SDLK_Z: return 1ull<<1; case SDLK_C: return 1ull<<2; case SDLK_V: return 1ull<<3;
    case SDLK_Q: return 1ull<<6; case SDLK_E: return 1ull<<7; case SDLK_1: return 1ull<<8; case SDLK_3: return 1ull<<9;
    case SDLK_RETURN: case SDLK_KP_ENTER: return 1ull<<10; case SDLK_BACKSPACE: return 1ull<<11;
    case SDLK_LEFT: return 1ull<<12; case SDLK_UP: return 1ull<<13; case SDLK_RIGHT: return 1ull<<14; case SDLK_DOWN: return 1ull<<15;
    case SDLK_A: return 1ull<<40; case SDLK_W: return 1ull<<41; case SDLK_D: return 1ull<<42; case SDLK_S: return 1ull<<43;
    case SDLK_J: return 1ull<<44; case SDLK_I: return 1ull<<45; case SDLK_L: return 1ull<<46; case SDLK_K: return 1ull<<47; }
  return 0; }

/* the keys the hotkeys can use (settings_ui.h HK_*), 0 for the rest */
static int hk_from_key(SDL_Keycode k){
  if(k>=SDLK_F1 && k<=SDLK_F12) return HK_F1+(int)(k-SDLK_F1);
  switch(k){ case SDLK_INSERT: return HK_INSERT; case SDLK_DELETE: return HK_DELETE; case SDLK_HOME: return HK_HOME; case SDLK_END: return HK_END;
    case SDLK_PAGEUP: return HK_PGUP; case SDLK_PAGEDOWN: return HK_PGDN; case SDLK_PAUSE: return HK_PAUSE; case SDLK_SCROLLLOCK: return HK_SCROLL; }
  return 0; }

void backend_ui_changed(int open){ (void)open; keys_held=0; }
int backend_opt_count(void){ return 0; }
const char* backend_opt_name(int i){ (void)i; return ""; }
const char* backend_opt_help(int i){ (void)i; return ""; }
void backend_opt_value(int i, char* o, size_t n){ (void)i; if(n) o[0]=0; }
void backend_opt_change(int i, int dir){ (void)i; (void)dir; }

static void key_down(const SDL_KeyboardEvent* e){
  SDL_Keycode k=e->key; int once=!e->repeat, hk=hk_from_key(k);
  if(k==SDLK_RETURN && (e->mod&SDL_KMOD_ALT)){ if(once) set_fullscreen(!g_fullscreen); return; }
  if(k==SDLK_ESCAPE){ if(once){ g_esc_t0=plat_ns(); set_title("Hold Esc to quit"); } return; }
  if(hk==HK_F1){ if(once) LOG("%s\n",HELP); return; }   /* the settings panel needs the renderer, not on macOS yet */
  switch(hk_action(hk)){   /* as set on the Hotkeys tab */
    case ACT_FULLSCREEN: if(once) set_fullscreen(!g_fullscreen); return;
    case ACT_SHOT: case ACT_CAPTURE: if(once) g_shot_req=1; return;
    case ACT_RECORD: if(once) LOG("video recording is only available on Windows\n"); return;
    case ACT_FASTFWD: if(once && swr_speed_cycle()) set_title(NULL); return;
    case ACT_SPEED1: if(once && swr_speed_normal()) set_title(NULL); return;
    case ACT_PAD: if(once){ extern int hid_get_single(void); extern void hid_set_single(int); extern void ini_set(const char*, const char*);
        int on=!hid_get_single(); hid_set_single(on); ini_set("single_joycon",on? "1" : "0");
        set_title(on? "Controller: one Joy-Con (motion: right stick tilts, O shakes)" : "Controller: Pro Controller"); } return;
    case ACT_TRACE: if(once){ extern void kernel_dump_threads(void); extern __thread FILE* g_log_redirect;
        plat_mkdir("captures"); FILE* f=fopen("captures/threads.txt","w");
        if(f){ g_log_redirect=f; kernel_dump_threads(); g_log_redirect=NULL; fclose(f); }
        kernel_dump_threads(); } return;
    case ACT_FPS: if(once){ g_opt_fps= g_opt_fps==0? 60 : 0; char t[300]; snprintf(t,sizeof t,"FPS limit: %s",g_opt_fps==0? "unlimited" : "60"); set_title(t);
        extern void ini_set(const char*, const char*); char v[8]; snprintf(v,sizeof v,"%d",g_opt_fps); ini_set("fps_limit",v); } return;
  }
  if(hk) return;
  keys_held|=keymap(k); }

static i32 axis(u64 b, int neg, int pos){ return ((b>>pos)&1? 32767:0) - ((b>>neg)&1? 32767:0); }

void video_poll(void){
  SDL_Event e;
  while(SDL_PollEvent(&e)){
    switch(e.type){
      case SDL_EVENT_QUIT: case SDL_EVENT_WINDOW_CLOSE_REQUESTED: LOG("window: closed by the user\n"); g_quit=1; break;
      case SDL_EVENT_KEY_DOWN: if(!g_background) key_down(&e.key); break;
      case SDL_EVENT_KEY_UP: if(e.key.key==SDLK_ESCAPE && g_esc_t0){ g_esc_t0=0; set_title(NULL); } keys_held&=~keymap(e.key.key); break;
      case SDL_EVENT_WINDOW_FOCUS_LOST: keys_held=0; g_esc_t0=0; break;
      case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: case SDL_EVENT_WINDOW_RESIZED: update_size(); break;
      case SDL_EVENT_WINDOW_ENTER_FULLSCREEN: g_fullscreen=1; break;
      case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN: g_fullscreen=0; break;
    } }
  if(g_esc_t0 && plat_ns()-g_esc_t0>=1500000000ull){ g_esc_t0=0; LOG("window: Esc held, quitting\n"); g_quit=1; }
  u64 k=keys_held, b=k&0xFFFFull;
  i32 lx=axis(k,40,42), ly=axis(k,43,41), rx=axis(k,44,46), ry=axis(k,47,45);
  pad_poll(&b,&lx,&ly,&rx,&ry);
  /* stick-as-button bits 16..23 */
  if(lx<-16000) b|=1ull<<16; if(ly>16000) b|=1ull<<17; if(lx>16000) b|=1ull<<18; if(ly<-16000) b|=1ull<<19;
  if(rx<-16000) b|=1ull<<20; if(ry>16000) b|=1ull<<21; if(rx>16000) b|=1ull<<22; if(ry<-16000) b|=1ull<<23;
  /* test input: --press=hex --press_at=ms, or --script=ms:hex,ms:hex,... */
  u64 el=(plat_ns()-g_start)/1000000ull;
  if(g_press && el>=g_press_at && el<g_press_at+g_press_len) b|=g_press;
  if(g_script[0]){ const char* p=g_script; while(*p){ u64 t=strtoull(p,(char**)&p,10); if(*p!=':') break; p++; u64 m=strtoull(p,(char**)&p,16); if(el>=t && el<t+g_press_len) b|=m; if(*p==',') p++; } }
  g_pad.buttons=b; g_pad.lx=lx; g_pad.ly=ly; g_pad.rx=rx; g_pad.ry=ry;
}

static u64 last_hash(void){ u64 h=1469598103934665603ull; if(g_last) for(int i=0;i<g_lw*g_lh;i++){ h^=g_last[i]; h*=1099511628211ull; } return h; }

void frontend_frame(void){
  if(g_shot_req){ g_shot_req=0; char p[300]; time_t now=time(NULL); struct tm t; localtime_r(&now,&t); plat_mkdir("captures");
    snprintf(p,sizeof p,"captures/screenshot_%04d%02d%02d_%02d%02d%02d.ppm",t.tm_year+1900,t.tm_mon+1,t.tm_mday,t.tm_hour,t.tm_min,t.tm_sec);
    pm_lock(&g_draw); save_ppm(p); pm_unlock(&g_draw); LOG("screenshot: %s\n",p); }
  u64 el=plat_ns()-g_start;
  if((g_maxframes>=0 && g_frames>=g_maxframes) || (g_seconds && el>=(u64)g_seconds*1000000000ull)){
    pm_lock(&g_draw); if(g_shot[0]){ char p[1100]; snprintf(p,sizeof p,"%s.ppm",g_shot); save_ppm(p); }
    fprintf(stderr,"\nframes=%d hash=%016llx %dx%d\n",g_frames,(unsigned long long)last_hash(),g_lw,g_lh); pm_unlock(&g_draw);
    extern void save_hints(void); save_hints(); fflush(NULL); _exit(0); }
}
