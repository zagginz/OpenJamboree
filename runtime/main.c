/* SwitchRecomp - Copyright 2026 MZ Labs
   Licensed under the GNU Affero General Public License v3.0, see LICENSE.txt and NOTICE.txt.
   Forks and derived works have to keep the credit to SwitchRecomp by MZ Labs and the startup screen. */
#define _GNU_SOURCE
/* startup: load GAME_code.dll/.so, set up memory, services and the main thread, then run the frontend loop
   (window, input, vsync) */
/* the runtime version goes in every log, so you can tell a crash report from an old or third party build by the
   first line */
#ifndef SWR_RUNTIME_VERSION
#define SWR_RUNTIME_VERSION "0.4.1"
#endif
const char* g_runtime_version=SWR_RUNTIME_VERSION;
#include "rt.h"
#include "audio.h"
#include <sys/stat.h>
#include <time.h>
#include <math.h>
static int g_opt_null_trap;   /* null_trap= in the ini */

const SwrModule* g_mod;
GuestFn* g_disp;
GuestFn swr_interp_entry;
char g_datadir[1024], g_dumpdir[1024], g_exename[256], g_exedir[1024];
volatile int g_quit;
int g_frames;
int g_opt_diag=0;
int g_opt_docked=0, g_opt_lang=1, g_opt_res=1, g_opt_fps=1, g_opt_vsync=0, g_opt_drs=0;
int g_opt_crash_dump=0;   /* crash_dump=1: write crash_*.dmp on a crash (plat_crash_dump) */
float g_opt_resf=1.0f; int g_opt_shadows=1; int g_opt_cmp_low=1; int g_opt_shader_thread=1; int g_opt_drv_excl=-1; int g_opt_shader_proc=-1; u32 g_loop_limit=16384; int g_opt_resdyn=0; int g_opt_prof=0; float g_opt_resmin=0.6f; int g_opt_aniso=0; int g_opt_show_fps=0;
static char g_hints_path[1200];

/* ============================================================ exports for the generated code */
static PMutex g_hint_lock; static u64* g_hints; static int g_nhints, g_caphints, g_hints_dirty;

static void rt_note_hint(u64 pc){
  pm_lock(&g_hint_lock);
  for(int i=g_nhints-1;i>=0 && i>=g_nhints-64;i--) if(g_hints[i]==pc){ pm_unlock(&g_hint_lock); return; }
  int found=0; for(int i=0;i<g_nhints;i++) if(g_hints[i]==pc){ found=1; break; }
  if(!found){ if(g_nhints==g_caphints){ g_caphints=g_caphints?g_caphints*2:256; g_hints=realloc(g_hints,8*g_caphints); } g_hints[g_nhints++]=pc; g_hints_dirty=1;
    LOGV("interpreter: entering %llx (not recompiled)\n",(unsigned long long)pc); }
  pm_unlock(&g_hint_lock); }

void save_hints(void){
  if(!g_hints_dirty) return; FILE* f=fopen(g_hints_path,"w"); if(!f) return;
  pm_lock(&g_hint_lock); for(int i=0;i<g_nhints;i++) fprintf(f,"%llx\n",(unsigned long long)g_hints[i]); g_hints_dirty=0; pm_unlock(&g_hint_lock); fclose(f); }

static void load_hints(void){ FILE* f=fopen(g_hints_path,"r"); if(!f) return; char ln[64]; while(fgets(ln,sizeof ln,f)){ u64 v=strtoull(ln,NULL,16); if(v){ if(g_nhints==g_caphints){ g_caphints=g_caphints?g_caphints*2:256; g_hints=realloc(g_hints,8*g_caphints);} g_hints[g_nhints++]=v; } } fclose(f); }

void kernel_dump_regs(CPU* c);

static void rt_undef(CPU* c, u64 pc, u32 w){
  WARN("\nUnsupported instruction %08x at %llx\n",w,(unsigned long long)pc); c->pc=pc; kernel_dump_regs(c);
  save_hints(); fatal("Unsupported instruction %08x at %llx",w,(unsigned long long)pc); }

static void rt_brk(CPU* c, u64 pc, u32 imm){ WARN("\nBRK #%u at %llx\n",imm,(unsigned long long)pc); c->pc=pc; kernel_dump_regs(c); save_hints(); fatal("The game executed BRK at %llx",(unsigned long long)pc); }

static u64 g_t0;

u64 g_t0_ns(void){ return g_t0; }

/* guest clock. normally it's the same as real time. in smooth recording mode (F6) it runs slower so every frame
   takes about 1/recording_fps of guest time, that way the video stays smooth even when the PC can't keep up. it
   never stops so guest timeouts still fire, and vsync follows it too */
static int g_vt_on, g_rec_active;
int g_opt_rec_smooth=1, g_opt_rec_fps=60;
static PMutex g_vt_m; static int g_vt_mi;
static int g_speed=1, g_speed_available=1;
static u64 g_speed_ar, g_speed_av;   /* guest waits follow fast-forward, including across speed changes */
static u64 g_vt_ar, g_vt_av, g_vt_lastfr; static double g_vt_s=1.0, g_vt_fr=0;   /* anchor + rate */
static volatile u64 g_vt_max;

static u64 guest_ns_raw(u64 r){ return g_vt_av+(u64)((double)(r-g_vt_ar)*g_vt_s); }

u64 guest_ns(void){
  u64 v;
  if(!g_vt_mi){ v=plat_ns()-g_t0; } else { pm_lock(&g_vt_m); v=guest_ns_raw(plat_ns()-g_t0); pm_unlock(&g_vt_m); }
  u64 m=__atomic_load_n(&g_vt_max,__ATOMIC_RELAXED);
  while(v>m){ if(__atomic_compare_exchange_n(&g_vt_max,&m,v,0,__ATOMIC_RELAXED,__ATOMIC_RELAXED)) return v; }
  return m; }

static void vt_rebase(u64 r, double s){ g_vt_av=guest_ns_raw(r); g_vt_ar=r; g_vt_s=s; }

int swr_speed(void){ return __atomic_load_n(&g_speed,__ATOMIC_RELAXED); }

int swr_smooth_clock(void){ return __atomic_load_n(&g_vt_on,__ATOMIC_RELAXED); }

int swr_speed_available(void){ return g_speed_available; }

static u64 speed_clock_raw(u64 r){ return g_speed_av+(r-g_speed_ar)*(u64)swr_speed(); }

u64 swr_wait_clock(void){
  pm_lock(&g_vt_m);
  u64 now=speed_clock_raw(plat_ns()-g_t0);
  pm_unlock(&g_vt_m);
  return now;
}

/* Caller holds the clock lock. Rebase both clocks before publishing a new speed. */
static void speed_set_locked(int speed){
  u64 r=plat_ns()-g_t0;
  g_speed_av=speed_clock_raw(r);
  g_speed_ar=r;
  vt_rebase(r,(double)speed);
  __atomic_store_n(&g_speed,speed,__ATOMIC_RELAXED);
  g_vt_fr=0;
  g_vt_lastfr=0;
}

int swr_speed_cycle(void){
  if(!swr_speed_available()) return 0;
  pm_lock(&g_vt_m);
  if(g_rec_active){ pm_unlock(&g_vt_m); return 0; }
  int speed=swr_speed();
  speed=speed==4? 1 : speed*2;
  __atomic_store_n(&g_vt_on,0,__ATOMIC_RELAXED);
  speed_set_locked(speed);
  pm_unlock(&g_vt_m);
  kernel_speed_changed();
  LOG("fast-forward: %dx\n",speed);
  return speed;
}

/* the normal speed hotkey (F10): back to 1x from fast-forward. 0 when nothing changed */
int swr_speed_normal(void){
  if(!swr_speed_available()) return 0;
  pm_lock(&g_vt_m);
  if(g_rec_active || swr_speed()==1){ pm_unlock(&g_vt_m); return 0; }
  __atomic_store_n(&g_vt_on,0,__ATOMIC_RELAXED);
  speed_set_locked(1);
  pm_unlock(&g_vt_m);
  kernel_speed_changed();
  LOG("fast-forward: 1x\n");
  return 1;
}

static void vt_frame(void);
void swr_vt_frame(void){ vt_frame(); }
static void vt_frame(void){
  if(!swr_smooth_clock()) return;
  pm_lock(&g_vt_m);
  if(!g_vt_on){ pm_unlock(&g_vt_m); return; }
  u64 r=plat_ns()-g_t0;
  /* count CPU work too: a CPU bound game can take 50ms per frame while the GPU thread only needs 8ms. wall clock
     frame times include the game's own waits (30fps games mostly), so those don't go in */
  { extern u64 gpu_busy_ns(void); u64 b=gpu_busy_ns(),cpu=plat_thread_cpu_ns(); static u64 lb; static __thread u64 last_cpu;
    if(g_vt_lastfr){ double d=(double)(b-lb); double cd=last_cpu && cpu>=last_cpu?(double)(cpu-last_cpu):0; if(cd>d) d=cd; if(d>2e9) d=2e9;
      /* attack fast, release slow */
      if(g_vt_fr<=0 || d>g_vt_fr) g_vt_fr=d; else g_vt_fr=g_vt_fr*0.92+d*0.08; } lb=b; last_cpu=cpu; }
  g_vt_lastfr=r;
  double s=1.0; if(g_vt_fr>0){ s=(1e9/(double)g_opt_rec_fps)/(g_vt_fr*1.25); if(s>1) s=1; if(s<0.02) s=0.02; }
  { static double fs=-1; if(fs<0){ const char* e=getenv("SWR_VT_SCALE"); fs= e? atof(e) : 0; } if(fs>0) s=fs; }   /* test hook: force the clock rate */
  vt_rebase(r,s); pm_unlock(&g_vt_m); }

static void vt_set_locked(int on){
  vt_rebase(plat_ns()-g_t0,(double)swr_speed());
  g_vt_fr=0;
  g_vt_lastfr=0;
  __atomic_store_n(&g_vt_on,on && g_opt_rec_smooth && swr_speed()==1,__ATOMIC_RELAXED);
}

static void vt_set(int on){
  pm_lock(&g_vt_m);
  vt_set_locked(on);
  pm_unlock(&g_vt_m);
}

void swr_record_clock(int on){
  pm_lock(&g_vt_m);
  int changed=on && swr_speed()!=1;
  if(changed) speed_set_locked(1);
  __atomic_store_n(&g_rec_active,on,__ATOMIC_RELAXED);
  vt_set_locked(on);
  pm_unlock(&g_vt_m);
  if(changed){
    kernel_speed_changed();
    LOG("fast-forward: 1x (recording)\n");
  }
}

/* vsync ticks on guest time */
static void vsync_tick_vt(void){
  static u64 next; if(!swr_smooth_clock()){ next=0; vi_vsync_tick(); return; }
  u64 v=guest_ns(); if(!next) next=v;
  if(v>=next){ vi_vsync_tick(); next+=16666667ull; if(v>next+50000000ull) next=v; } }

static u64 rt_ticks(void){ return (u64)((double)guest_ns()*0.0192); }

void swr_fpcr_apply(CPU* c){
#if defined(__aarch64__)
  /* arm64 host: just load the guest FPCR (FZ, rounding, DN, AHP) */
  u64 v=(u64)(c->fpcr&0x07C00000u); __asm__ __volatile__("msr fpcr, %0"::"r"(v));
#elif defined(__x86_64__) || defined(_M_X64)
  u32 mx; __asm__ __volatile__("stmxcsr %0":"=m"(mx));
  mx&=~(0x8040u|0x6000u);
  if(c->fpcr&(1u<<24)) mx|=0x8040;                        /* FZ -> FTZ+DAZ */
  static const u32 rm[4]={0,0x4000,0x2000,0x6000}; mx|=rm[(c->fpcr>>22)&3];
  __asm__ __volatile__("ldmxcsr %0"::"m"(mx));
#else
  (void)c;
#endif
}

static void rt_fpcr(CPU* c){ swr_fpcr_apply(c); }

static void rt_sev(void){}

static void rt_wfe(CPU* c){ (void)c; plat_yield(); }

/* values the recompiled code reads or fills in (nxloader TUNE_SITES): [0] aspect ratio (float bits, tagged, see
   swr_aspect_frame), [2..3] address of the HUD camera */
volatile u32 g_swr_tune[32]={0x3FE38E3Au};
/* aspect_ratio= / F1: 0 = follow the window. The game draws its usual 16:9 image with a wider camera (the tune sites
   above) and the image is stretched to this shape when it's shown, like the emulator mod with "stretch to window".
   swr_aspect_frame() runs at every present and returns the shape to show (0 = the image's own) */
float g_opt_aspect=16.0f/9.0f; int g_opt_wide_hud=1;
/* The HUD and menus are drawn with one orthographic camera the game makes at boot (address in tune[2..3], see
   nxloader TUNE_SITES): +-960 x +-540 for its 1920x1080 layouts. Widening it to +-h makes the 16:9 image hold a
   wider 2D space, so after the stretch to the aspect ratio the HUD has its own shape, centred. Camera (same class as
   the 3D ones): projection +192, inverse +256 and +384 (4x4 each), view x projection +320, left/right/bottom/top
   +448..+460, aspect +472, kind +480 (3 = orthographic). Only values that are the current half-width (or its
   inverse) are changed, and only while the camera still looks like that, so anything unexpected is left alone. */
static void swr_hud_camera(float h){
  u64 ga=(u64)g_swr_tune[2]|(u64)g_swr_tune[3]<<32;
  if(!ga || !g_mem) return;
  volatile float* f=(volatile float*)(g_mem+ga); volatile u32* u=(volatile u32*)(g_mem+ga);
  float m=f[48];   /* projection x scale = 1/half-width (read from it, not the rect, so a half-written camera is caught) */
  if(!(m>0) || u[120]!=3 || f[112]!=-f[113] || f[114]!=-540.0f || f[115]!=540.0f) return;
  float r=1.0f/m;
  if(r<500.0f || r>2400.0f || (fabsf(r-h)<0.01f && fabsf(f[113]-h)<0.01f)) return;
  for(int i=48;i<112;i++){ float v=f[i], a=fabsf(v); if(a==0) continue;
    if(fabsf(a/r-1.0f)<1e-4f) f[i]= v<0? -h : h;
    else if(fabsf(a*r-1.0f)<1e-4f) f[i]= v<0? -1.0f/h : 1.0f/h; }
  f[112]=-h; f[113]=h; f[118]=h/540.0f;
  LOG("HUD camera: %g -> %g wide\n",2*r,2*h); }
void swr_aspect_ini(const char* v){
  int a=0, b=0; float f=0;
  if(!strcmp(v,"window") || !strcmp(v,"0")) f=0;
  else if(sscanf(v,"%d:%d",&a,&b)==2 && a>0 && b>0) f=(float)a/b;
  else { f=(float)atof(v); if(f<=0) f=16.0f/9.0f; }
  if(f && f<1.25f) f=1.25f;
  if(f>4) f=4;
  g_opt_aspect=f; }
float swr_aspect_frame(int ww, int wh){
  float ar= g_opt_aspect>0? g_opt_aspect : (ww>0 && wh>0? (float)ww/wh : 16.0f/9.0f);
  if(ar<1.25f) ar=1.25f;
  if(ar>4) ar=4;
  int native= ar>1.7728f && ar<1.7828f;
  u32 bits; memcpy(&bits,&ar,4);
  if(native) bits=0x3FE38E39u;
  g_swr_tune[0]= (bits&~3u)|2u;   /* tag (under 1e-7 off): cameras built from it get rebuilt when it changes (nxloader) */
  swr_hud_camera(native || !g_opt_wide_hud? 960.0f : 540.0f*ar);
  return native? 0 : ar; }
const RtAPI g_rtapi={swr_svc,rt_undef,rt_note_hint,rt_ticks,rt_brk,rt_fpcr,rt_sev,rt_wfe,g_swr_tune};

/* ============================================================ system errors */
void crash_report(void* host_pc, void* fault, int sig){
  KThread* t=kthread_cur();
  u64 ga=(u64)((u8*)fault-g_mem);
  logf_(0,"\n*** Crash (signal %d) at host pc=%p, access to %p (game address %llx) ***\n",sig,host_pc,fault,(unsigned long long)ga);
  { extern void mem_report(char*,int); char mr[200]; mem_report(mr,sizeof mr); logf_(0,"  memory: %s\n",mr);
#ifdef _WIN32
    { extern char __ImageBase; u64 b=(u64)(size_t)&__ImageBase, p=(u64)(size_t)host_pc; if(p>=b && p<b+0x10000000ull) logf_(0,"  in the runtime itself (exe offset +%llx), thread %s\n",(unsigned long long)(p-b), kthread_cur()? "of the game" : "of the runtime (GPU, audio or window)"); }
#endif
    if(ga && ga<0x1000000ull) logf_(0,"  the address is a null pointer plus an offset: the game probably got NULL from its allocator (out of memory?). If the game needs more memory than the console's 3.2 GB (Tears of the Kingdom), try memory_gb=6 in the .ini; older games can break with it, so leave it at 0 for those\n"); }
  if(g_mod){ /* closest recompiled fn below host pc */
    u64 best=0, ga2=0; for(u32 i=0;i<g_mod->nentries;i++){ u64 f=(u64)(size_t)g_mod->entry_fn[i]; if(f<=(u64)(size_t)host_pc && f>best){ best=f; ga2=g_mod->entry_addr[i]; } }
    if(best && (u64)(size_t)host_pc-best<0x100000) logf_(0,"  inside the recompiled code of game function %llx (+%llx on the host)\n",(unsigned long long)ga2,(unsigned long long)((u64)(size_t)host_pc-best)); }
  if(t){ logf_(0,"  thread %llu (%s)\n",(unsigned long long)t->id,t->name); kernel_dump_regs(&t->cpu); }
  /* which program file the crash is in, and what the OpenGL thread was running: a crash outside the game and the
     runtime is usually in the video driver (issue #32: an AMD RX 9070 crashed 3 s in with only the bare address) */
  char mod[64]=""; u64 moff=0;
  if(plat_addr_module((u64)(size_t)host_pc,mod,sizeof mod,&moff))
    logf_(0,"  in %s +%llx, %s\n",mod,(unsigned long long)moff,t? "on a game thread" : "on a runtime thread (GPU, audio or window)");
  { extern void glq_stall_report(char*,size_t); char g[256]; glq_stall_report(g,sizeof g); logf_(0,"  OpenGL thread: %s\n",g); }
  { extern void gl_driver_messages(char*,size_t); char g[400]; gl_driver_messages(g,sizeof g); logf_(0,"  video driver messages: %s\n",g); }
  /* the fallback when the log can't explain a crash: a small crash dump, only when the player turned it on */
  if(g_opt_crash_dump){ char dp[1300]; time_t now=time(NULL); struct tm* lt=localtime(&now); char ts[32]="";
    if(lt) strftime(ts,sizeof ts,"%Y%m%d_%H%M%S",lt);
    snprintf(dp,sizeof dp,"%scrash_%s.dmp",g_exedir,ts);
    if(plat_crash_dump(dp)) logf_(0,"  crash dump written: crash_%s.dmp (attach it with this log)\n",ts);
    else logf_(0,"  the crash dump could not be written\n"); }
  else logf_(0,"  if this log doesn't explain the crash: set crash_dump=1 under [Debug] in %s.ini, make it crash again, and attach the crash_*.dmp it writes next to this log\n",g_exename);
  save_hints();
  { static const char* const drv[]={"atio","atig","amdx","amdvlk","nvogl","nvoglv","ig9icd","ig11icd","ig12icd","igxelp","iglhx","opengl32"};
    for(size_t i=0;mod[0] && i<sizeof drv/sizeof drv[0];i++) if(!strncasecmp(mod,drv[i],strlen(drv[i])))
      fatal("The game crashed inside the graphics driver (%s).\n\nUpdate the graphics driver. If it keeps happening, "
            "report it with the .log (Tools > Report a problem).",mod); }
  fatal("The game crashed (invalid memory access). See the .log.");
}

/* ============================================================ options */
/* legacy (spanish) key names -> current ones */
static const char* const INI_ALIAS[][2]={
  {"modo_tv","docked"},{"idioma","language"},{"resolucion","resolution"},{"resolucion_dinamica","dynamic_resolution"},
  {"resolucion_minima","dynamic_resolution_min"},{"resolucion_dinamica_del_juego","game_dynamic_resolution"},{"sombras","shadows"},
  {"perfil","profile"},{"compilador_prioridad_baja","low_priority_shader_compiler"},{"vsync_forzado","forced_vsync"},
  {"grabacion_fluida","smooth_recording"},{"grabacion_fps","recording_fps"},{"lsfg_objetivo","lsfg_target"},
  {"lsfg_multiplicador","lsfg_multiplier"},{"lsfg_flujo","lsfg_flow"},{"lsfg_resolucion","lsfg_resolution"},
  {"lossless_ruta","lossless_path"},{"controles","touch_controls"},{"controles_opacidad","touch_controls_opacity"},{NULL,NULL}};

static const char* ini_norm(const char* k){ for(int i=0;INI_ALIAS[i][0];i++) if(!strcmp(k,INI_ALIAS[i][0])) return INI_ALIAS[i][1]; return k; }

/* everything we read, so the rewrite keeps unknown keys */
#define INI_MAXK 128
static char g_ini_k[INI_MAXK][64], g_ini_v[INI_MAXK][1024]; static int g_ini_n;

static void ini_store(const char* k, const char* v){ for(int i=0;i<g_ini_n;i++) if(!strcmp(g_ini_k[i],k)){ strncpy(g_ini_v[i],v,1023); return; }
  if(g_ini_n<INI_MAXK){ strncpy(g_ini_k[g_ini_n],k,63); strncpy(g_ini_v[g_ini_n],v,1023); g_ini_n++; } }

static const char* ini_get(const char* k, const char* def){ for(int i=0;i<g_ini_n;i++) if(!strcmp(g_ini_k[i],k)) return g_ini_v[i]; return def; }

static void ini_apply(const char* k, const char* v){
    if(!strcmp(k,"docked")) g_opt_docked=atoi(v);
    else if(!strcmp(k,"language")) g_opt_lang=atoi(v);
    else if(!strcmp(k,"keyboard_text")){ extern char g_opt_swkbd[64]; snprintf(g_opt_swkbd,sizeof g_opt_swkbd,"%s",v); }
    else if(!strcmp(k,"log")) g_verbose=atoi(v);
    else if(!strcmp(k,"diag")) g_opt_diag=atoi(v);
    else if(!strcmp(k,"audio_slowdown")) g_opt_audio_slowdown=atoi(v)!=0;
    else if(!strcmp(k,"smooth_recording")) g_opt_rec_smooth=atoi(v);
    else if(!strcmp(k,"recording_fps")){ g_opt_rec_fps=atoi(v); if(g_opt_rec_fps<15) g_opt_rec_fps=15; if(g_opt_rec_fps>60) g_opt_rec_fps=60; }
    else if(!strcmp(k,"fps_limit")){ g_opt_fps=atoi(v); if(g_opt_fps!=30 && g_opt_fps<60 && g_opt_fps!=0) g_opt_fps=60; }
    else if(!strcmp(k,"resolution")){ g_opt_resf=(float)atof(v); if(g_opt_resf<0.25f) g_opt_resf=0.25f; if(g_opt_resf>4) g_opt_resf=4; }
    else if(!strcmp(k,"shadows")) g_opt_shadows=atoi(v);
    else if(!strcmp(k,"crash_dump")) g_opt_crash_dump=atoi(v)!=0;
    else if(!strcmp(k,"anisotropic_filtering")){ int a=atoi(v); g_opt_aniso= a>=16? 16 : a>=8? 8 : a>=4? 4 : a>=2? 2 : 0; }
    else if(!strcmp(k,"show_fps")) g_opt_show_fps=atoi(v)!=0;
    else if(!strcmp(k,"aspect_ratio")){ swr_aspect_ini(v); swr_aspect_frame(0,0); }   /* before the game reads it */
    else if(!strcmp(k,"wide_hud")){ g_opt_wide_hud=atoi(v)!=0; swr_aspect_frame(0,0); }
    else if(!strcmp(k,"fps_target")){ /* 30/20: draw every 2nd/3rd frame at normal game speed, 120: frame generation x2 */
      extern int g_opt_frame_skip; extern void lsfg_ini(const char*, const char*); int t=atoi(v);
      g_opt_frame_skip= t==30? 1 : t==20? 2 : 0;
      if(t==120){ lsfg_ini("lsfg","1"); lsfg_ini("lsfg_multiplier","2"); lsfg_ini("lsfg_target","120"); } }
    else if(!strcmp(k,"profile")) g_opt_prof=atoi(v);
    else if(!strcmp(k,"low_priority_shader_compiler")) g_opt_cmp_low=atoi(v);
    else if(!strcmp(k,"dynamic_resolution")) g_opt_resdyn=atoi(v);
    else if(!strcmp(k,"dynamic_resolution_min")){ g_opt_resmin=(float)atof(v); if(g_opt_resmin<0.25f) g_opt_resmin=0.25f; if(g_opt_resmin>1) g_opt_resmin=1; }
    else if(!strcmp(k,"forced_vsync")) g_opt_vsync=atoi(v);
    else if(!strcmp(k,"game_dynamic_resolution")) g_opt_drs=atoi(v);   /* 1 = let the game's own DRS work */
    else if(!strcmp(k,"shader_thread")){ extern int g_opt_shader_thread; g_opt_shader_thread=atoi(v); }
    else if(!strcmp(k,"driver_exclusive")){ g_opt_drv_excl= !strcmp(v,"auto")? -1 : atoi(v); }
    else if(!strcmp(k,"show_game_rt")){ extern int g_opt_show_rt; g_opt_show_rt=atoi(v); }
    else if(!strcmp(k,"loop_limit")){ int n=atoi(v); if(n>=64) g_loop_limit=(u32)n; }   /* shader loop guard, see shader.c */
    else if(!strcmp(k,"shader_process")){ g_opt_shader_proc= !strcmp(v,"auto")? -1 : atoi(v); }   /* 1: compile shaders in a helper process */
    /* null_trap=1: writes through a NULL pointer crash right there (like on the console) instead of landing in the
       zeroed page 0, so the log shows where the bad pointer gets used. mario kart 8 wrote -1.0f at 0x98 and
       crashed way later reading it back */
    else if(!strcmp(k,"null_trap")){ g_opt_null_trap=atoi(v)==1; if(g_opt_null_trap && g_mem) plat_vm_readonly(g_mem,0x10000); }
    else if(!strcmp(k,"memory_gb")){ extern int g_opt_mem_gb; g_opt_mem_gb=atoi(v); }
    else if(!strcmp(k,"heap_max_mb")){ extern u64 g_heap_max; g_heap_max=(u64)atoi(v)<<20; }
    else if(!strncmp(k,"key_",4)){ extern void hk_ini(const char*, const char*); hk_ini(k,v); }   /* [Hotkeys] */
    { extern void lsfg_ini(const char*, const char*); lsfg_ini(k,v); }
    backend_ini(k,v); }

void ini_load(const char* path){
  FILE* f=fopen(path,"r"); if(!f) return; char ln[1200];
  while(fgets(ln,sizeof ln,f)){ char* eq=strchr(ln,'='); if(!eq||ln[0]==';'||ln[0]=='#'||ln[0]=='[') continue; *eq=0; char* v=eq+1; char* nl=strpbrk(v,"\r\n"); if(nl) *nl=0;
    char* k=ln; while(*k==' '||*k=='\t') k++; char* ke=k+strlen(k); while(ke>k && (ke[-1]==' '||ke[-1]=='\t')) *--ke=0; while(*v==' '||*v=='\t') v++;
    { char* ve=v+strlen(v); while(ve>v && (ve[-1]==' '||ve[-1]=='\t')) *--ve=0; }
    if(!strcmp(k,"vsync")) continue;   /* removed option */
    if(!strcmp(k,"fps_limit") && atoi(v)>0 && atoi(v)<30) v="60";   /* old files wrote 1 for 60: written as 60, like the menus */
    const char* kn=ini_norm(k); ini_store(kn,v); ini_apply(kn,v); }
  fclose(f); }

/* rewrite the ini on every start: sorted, all keys, with help text */
typedef struct { const char* key; const char* def; const char* help; } IniOpt;

typedef struct { const char* title; const IniOpt* o; } IniSec;

static const IniOpt INI_DISPLAY[]={
  {"docked","0","1 = TV mode (1920x1080 / 1600x900 games), 0 = handheld mode (1280x720)"},
  {"fullscreen","1","1 = start in fullscreen (F11 or Alt+Enter toggles it in game)"},
  {"language","1","Game language: 0 Japanese, 1 English (US), 2 French, 3 German, 4 Italian, 5 Spanish,\n;   6 Chinese, 7 Korean, 8 Dutch, 9 Portuguese, 10 Russian, 11 Taiwanese, 12 English (UK),\n;   13 French (Canada), 14 Spanish (Latin America)"},
  {"keyboard_text","Player","What the on-screen keyboard answers when a game asks you to type something (names...)"},
  {NULL,NULL,NULL}};

static const IniOpt INI_INPUT[]={
  {"mouse_right_stick","0","Right stick: 0 = IJKL, 1 = mouse (F1 in game)"},
  {"mouse_sensitivity","1.00","Mouse sensitivity: F1 10%..500% goes from 5x to 1250x speed, on a curve so 100% stays close to before"},
  {"mouse_invert","0","Mouse inversion: 0 = normal, 1 = horizontal, 2 = vertical, 3 = both"},
  {"pad_buttons","0","Face button layout: 0 = follow the active controller (Xbox A or Nintendo A confirms),\n;   1 = use Switch positions on any controller (the right button confirms)"},
  {"multi_controller","1","Controllers: 1 = one player per controller (local multiplayer: the first is player 1, with the\n;   keyboard, the next player 2...), 0 = every controller plays as player 1"},
  {NULL,NULL,NULL}};

static const IniOpt INI_HOTKEYS[]={   /* the defaults match g_hk in settings_ui.c */
  {"key_screenshot","F3","Hotkeys, also on the Hotkeys tab of F1 in game. Keys: F2 to F12, Insert, Delete, Home, End,\n;   Page Up, Page Down, Pause, Scroll Lock, or none. F1 always opens the settings menu.\n; Screenshot"},
  {"key_fps_limit","F4","FPS limit on / off (60 or unlimited)"},
  {"key_trace","F5","Diagnostic trace"},
  {"key_record","F6","Record video (Windows)"},
  {"key_capture","F7","Full resolution capture"},
  {"key_fast_forward","F8","Fast-forward: 1x, 2x, 4x (OpenGL)"},
  {"key_normal_speed","F10","Back to normal speed (1x)"},
  {"key_controller_mode","F9","Player 1: Pro Controller / one Joy-Con (motion minigames)"},
  {"key_fullscreen","F11","Fullscreen (Alt+Enter works too)"},
  {NULL,NULL,NULL}};

static const IniOpt INI_GRAPHICS[]={
  {"resolution","1","Internal 3D resolution: 1 = native, 2 = double, 0.75 / 0.5 = faster (applies live, also in game with F1)"},
  {"dynamic_resolution","0","1 = lower the resolution automatically when the GPU can't keep up (down to dynamic_resolution_min)"},
  {"dynamic_resolution_min","0.6","Lowest internal resolution allowed by dynamic_resolution"},
  {"game_dynamic_resolution","0","1 = let the game lower its own resolution like on the console (0 = always full resolution)"},
  {"shadows","1","0 = disable shadow maps (more FPS)"},
  {"anisotropic_filtering","0","Texture sharpness at an angle: 0 = the game's own setting, 2 / 4 / 8 / 16 = force that level (F1 in game)"},
  {"show_fps","0","1 = FPS counter in the top-left corner (F1 in game)"},
  {"aspect_ratio","16:9","Picture shape: 16:9 (the console's), 16:10, 21:9, 32:9 or window (fills the window). Wider shows more\n;   of the scene at the sides (F1 in game)"},
  {"wide_hud","1","With a wide aspect_ratio: 1 = HUD and menus at their normal shape, centred, 0 = stretched to the screen (F1 in game)"},
  {NULL,NULL,NULL}};

static const IniOpt INI_PERF[]={
  {"fps_target","60","Experimental: 30 or 20 = draw only every 2nd / 3rd frame, the game keeps its normal speed (less GPU work,\n;   effects updated on skipped frames can flicker). 120 = frame generation x2 (needs Lossless.dll, see lsfg). 60 = normal"},
  {"fps_limit","60","60 = 60 FPS, 30 = cap displayed frames at 30 while the game keeps its 60 Hz update rate, 90 or 120 = higher caps, 0 = unlimited. the FPS limit hotkey (F4) toggles between 60 and unlimited"},
  {"forced_vsync","0","1 = always wait for vsync (can lower FPS a lot on slow PCs)"},
  {"null_trap","0","1 = a write through a NULL pointer stops the game with a precise log (diagnostics; 0 = normal)"},
  {"memory_gb","0","Memory the game sees: 0 = automatic (3.2 GB like the console, more for games that need it,\n;   e.g. Tears of the Kingdom), 4 = console (3.2 GB), 6 or 8 = extended (like yuzu's extended memory layout)"},
  {"driver_exclusive","auto","auto = on for intel on windows (its driver crashes when compiling and drawing at the same time),\n;   1 = always, 0 = never"},
  {"shader_thread","1","1 = compile shaders on a separate thread (no freezes), 0 = on the GPU thread (short freezes;\n;   try it if the game crashes inside the video driver)"},
  {"shader_process","auto","auto = isolate large shader jobs on NVIDIA on Windows and recover from recorded driver crashes in exclusive mode,\n;   1 = always use the helper for source compilation, 0 = compile in the game process"},
  {"low_priority_shader_compiler","1","1 = compile shaders at low priority (less stutter on weak CPUs)"},
  {NULL,NULL,NULL}};

static const IniOpt INI_FG[]={
  {"lsfg","1","In-game frame generation (LSFG). Uses the Lossless.dll from YOUR Lossless Scaling\n;   (copy it into this folder or set lsfg_dll). Only generates frames when the game is below lsfg_target"},
  {"lsfg_target","60","Target FPS for frame generation"},
  {"lsfg_multiplier","2","2 = x2, 3 = x3, 4 = x4"},
  {"lsfg_flow","0.5","Flow scale: 1 = best quality, 0.5 = faster (recommended on integrated GPUs)"},
  {"lsfg_resolution","720","Resolution (height) used for frame generation"},
  {"lsfg_dll","","Path to Lossless.dll (empty = search automatically)"},
  {"lossless_scaling","0","1 = also launch the Lossless Scaling app with the game (not needed when using lsfg)"},
  {"lossless_path","","Path to LosslessScaling.exe (empty = search in Steam)"},
  {NULL,NULL,NULL}};

static const IniOpt INI_AUDIO[]={
  {"audio_slowdown","1","1 = slow live audio smoothly when the PC cannot keep up; retain every queued sample (F1)"},
  {NULL,NULL,NULL}};
static const IniOpt INI_REC[]={
  {"smooth_recording","1","1 = F6 recordings are always smooth: the game runs in slow motion while recording\n;   if the PC can't keep up, but the exported video plays at normal speed with no stutter"},
  {"recording_fps","60","FPS of the exported video (constant)"},
  {NULL,NULL,NULL}};

static const IniOpt INI_DBG[]={
  {"log","1","Log detail: 1 = normal, 2 = everything (slow)"},
  {"diag","0","1 = automatic diagnostic dumps (F5 always works)"},
  {"profile","0","1 = write profile.txt every 10 seconds (CPU profiler)"},
  {"crash_dump","0","1 = when the game crashes, also write a small crash dump (crash_*.dmp: call stacks and the program files\n;   loaded, none of the game's memory). Only for a bug report the .log alone can't explain; attach it with the .log"},
  {NULL,NULL,NULL}};

static const IniOpt INI_GAME[]={
  {"game_dump","","Folder with YOUR OWN dump of the game: the one with exefs and romfs inside (nothing is copied).\n;   Empty = the <name>_data folder next to this program. If neither has the game, you are asked for the folder"},
  {NULL,NULL,NULL}};

static const IniSec INI_SECS[]={{"Game",INI_GAME},{"Display",INI_DISPLAY},{"Controls",INI_INPUT},{"Hotkeys",INI_HOTKEYS},{"Graphics",INI_GRAPHICS},{"Performance",INI_PERF},{"Frame generation",INI_FG},{"Audio",INI_AUDIO},{"Recording",INI_REC},{"Debug",INI_DBG},{NULL,NULL}};

static char g_ini_path[1400]; static u64 g_ini_mtime;

static u64 file_mtime(const char* p){ struct stat st; if(stat(p,&st)) return 0; return (u64)st.st_mtime; }

static int ini_known(const char* k){ for(int s=0;INI_SECS[s].title;s++) for(const IniOpt* o=INI_SECS[s].o;o->key;o++) if(!strcmp(o->key,k)) return 1; return 0; }

void ini_write(void){
  if(!g_ini_path[0]) return;
  char tmp[1450]; snprintf(tmp,sizeof tmp,"%s.tmp",g_ini_path); FILE* f=fopen(tmp,"w"); if(!f) return;
  fprintf(f,"; =====================================================================\n");
  fprintf(f,";  %s - SwitchRecomp settings\n",g_mod && g_mod->title? g_mod->title : g_exename);
  fprintf(f,";  Edit a value and save: most settings apply live while the game runs\n");
  fprintf(f,";  (docked, language, fullscreen and frame generation apply on restart).\n");
  fprintf(f,";  Keys in game: F1 settings. The other keys are in [Hotkeys] and on the\n");
  fprintf(f,";  Hotkeys tab of F1. Defaults: F3 screenshot, F4 FPS limit, F5 trace,\n");
  fprintf(f,";  F6 record video, F7 full-res screenshot, F8 fast-forward, F9 one Joy-Con,\n");
  fprintf(f,";  F10 normal speed, F11 fullscreen.\n");
  fprintf(f,"; =====================================================================\n");
  for(int s=0;INI_SECS[s].title;s++){
    fprintf(f,"\n[%s]\n",INI_SECS[s].title);
    for(const IniOpt* o=INI_SECS[s].o;o->key;o++) fprintf(f,"; %s\n%s=%s\n",o->help,o->key,ini_get(o->key,o->def)); }
  int other=0; for(int i=0;i<g_ini_n;i++) if(!ini_known(g_ini_k[i])){ if(!other){ fprintf(f,"\n[Other]\n"); other=1; } fprintf(f,"%s=%s\n",g_ini_k[i],g_ini_v[i]); }
  fclose(f);
  remove(g_ini_path); if(rename(tmp,g_ini_path)) { remove(tmp); return; }
  g_ini_mtime=file_mtime(g_ini_path); }

/* in-game toggles (F4) get persisted */
volatile int g_ini_dirty;

void ini_set(const char* k, const char* v){ ini_store(k,v); g_ini_dirty=1; }

void ini_open(const char* path){ strncpy(g_ini_path,path,sizeof g_ini_path-1); ini_load(path); ini_write(); }

/* ini edited while running: reload and apply what we can live */
void ini_poll(void){
  if(!g_ini_path[0]) return; if(g_ini_dirty){ g_ini_dirty=0; ini_write(); return; } u64 m=file_mtime(g_ini_path); if(!m || m==g_ini_mtime) return;
  g_ini_mtime=m; g_ini_n=0; ini_load(g_ini_path); LOG("settings: %s reloaded\n",g_ini_path); ini_write(); }

/* ============================================================ present */
static u32* g_frame; static int g_fw, g_fh; static PMutex g_flock;
static u64 g_last_present;

void vi_convert_cpu(u64 a, u32 w, u32 h, u32 pitch, u32 layout, u32 bhl, u32 fmt, u32* out){
  u32 bpp= (fmt==4||fmt==6||fmt==7)? 2 : 4;
  u8* lin=malloc((size_t)w*h*bpp); if(!lin) return;
  if(layout==3 || layout==2){
    extern void deswizzle(u8* dst, u32 dst_pitch, const u8* src, u32 w_bytes, u32 h, u32 bh_log2);
    deswizzle(lin,w*bpp,GP(a),w*bpp,h,bhl);
  } else { for(u32 y=0;y<h;y++) memcpy(lin+(size_t)y*w*bpp,GP(a+(u64)y*pitch),w*bpp); }
  if(bpp==4){ if(fmt==5){ for(size_t i=0;i<(size_t)w*h;i++){ u32 p=((u32*)lin)[i]; out[i]=(p&0xFF00FF00u)|((p>>16)&0xFF)|((p&0xFF)<<16); } } else memcpy(out,lin,(size_t)w*h*4); }
  else { u16* s=(u16*)lin; for(size_t i=0;i<(size_t)w*h;i++){ u32 p=s[i], r,g,b;
      if(fmt==4){ r=(p>>11)&31; g=(p>>5)&63; b=p&31; r=(r<<3)|(r>>2); g=(g<<2)|(g>>4); b=(b<<3)|(b>>2); }
      else if(fmt==6){ r=(p>>11)&31; g=(p>>6)&31; b=(p>>1)&31; r=(r<<3)|(r>>2); g=(g<<3)|(g>>2); b=(b<<3)|(b>>2); }
      else { r=((p>>12)&15)*17; g=((p>>8)&15)*17; b=((p>>4)&15)*17; }
      out[i]=r|(g<<8)|(b<<16)|0xFF000000u; } }
  free(lin);
}

void vi_show_addr(u64 a, u32 w, u32 h, u32 pitch, u32 layout, u32 bhl, u32 fmt);
void vi_show_buffer(u32 nvmap_id, u32 offset, u32 w, u32 h, u32 pitch, u32 layout, u32 bhl, u32 fmt){
  extern u64 nvmap_addr_by_id(u32 id);
  u64 a=nvmap_addr_by_id(nvmap_id); if(!a){ WARN("vi: buffer without memory (nvmap %u)\n",nvmap_id); return; }
  vi_show_addr(a+offset,w,h,pitch,layout,bhl,fmt); }

/* a presented image by its guest address (Switch 2's vi2 sessions present native images, svc_ns2.c) */
void vi_show_addr(u64 a, u32 w, u32 h, u32 pitch, u32 layout, u32 bhl, u32 fmt){
  extern int g_gl;
  if(g_gl){ extern void gpu_gl_present_buffer(u64,u32,u32,u32,u32,u32,u32); gpu_gl_present_buffer(a,w,h,pitch,layout,bhl,fmt); }
  else {
    pm_lock(&g_flock);
    if(g_fw!=(int)w || g_fh!=(int)h){ free(g_frame); g_frame=malloc((size_t)w*h*4); g_fw=(int)w; g_fh=(int)h; }
    vi_convert_cpu(a,w,h,pitch,layout,bhl,fmt,g_frame);
    video_present_rgba(g_frame,(int)w,(int)h,(int)w);
    pm_unlock(&g_flock);
  }
  { static int once; if(!once){ once=1; if(getenv("SWR_VT")) vt_set(1); } }   /* test smooth clock w/o recording */
  g_frames++; vt_frame();
  /* fps_limit: 1 = 60, 30 = every other image skipped (the game still runs 60 steps a second) */
  /* in smooth recording the limiter has to count guest time and not real time, if not games that tick once per
     frame run sped up in the video */
  if(swr_smooth_clock()){ u64 per= g_opt_fps>=60 && g_opt_fps<=240? 1000000000ull/(u64)g_opt_fps : 16666667ull;
    static u64 last_g; u64 g=guest_ns(), next=last_g+per, t0=plat_ns();
    if(last_g && g<next && next-g<per*2){ while(g<next && plat_ns()-t0<1000000000ull){ plat_sleep_ns(500000); g=guest_ns(); } }
    g=guest_ns(); last_g= (last_g && g-last_g<2*per)? next : g; g_last_present=plat_ns(); return; }
  /* while recording keep at least the 60 cap, uncapped + per frame logic = sped up video */
  int speed=swr_speed();
  if(g_opt_fps || __atomic_load_n(&g_rec_active,__ATOMIC_RELAXED) || speed>1){ u64 per= g_opt_fps>=60 && g_opt_fps<=240? 1000000000ull/(u64)g_opt_fps : 16666667ull;
    if(g_opt_fps>=10 && g_opt_fps<60 && g_opt_fps!=30){ static int said; if(!said){ said=1; WARN("fps_limit=%d would run the game at %d%% speed (one game step per image): using 60\n",g_opt_fps,g_opt_fps*100/60); } }
    static int last_speed=1;
    if(speed!=last_speed){ g_last_present=0; last_speed=speed; }
    per/=(u64)speed;
    u64 now=plat_ns(); u64 next=g_last_present+per;
    if(g_last_present && now<next) plat_sleep_ns((i64)(next-now));
    now=plat_ns(); g_last_present= (g_last_present && now-g_last_present<2*per)? next : now; }
}

/* ============================================================ code module */
typedef const SwrModule* (*ModFn)(void);
#if !defined(_WIN32)
__attribute__((weak)) const SwrModule* swr_module_static(void);
#else
const SwrModule* swr_module_static(void) __attribute__((weak));
#endif
int g_code_tcc;

static int load_code(void){
  if(swr_module_static){ g_mod=swr_module_static(); return g_mod? 0 : -1; }
  char p[1200];
#if defined(_WIN32)
  snprintf(p,sizeof p,"%s%s_code.dll",g_exedir,g_exename);
#else
  snprintf(p,sizeof p,"%s%s_code.so",g_exedir,g_exename);
#endif
  void* h=plat_dl_open(p);
  if(!h){
#if !defined(_WIN32)
    extern char* dlerror(void); WARN("dlopen: %s\n",dlerror());
#endif
    WARN("Cannot find the recompiled code: %s\n",p); return -1; }
  ModFn f=(ModFn)plat_dl_sym(h,"swr_module"); if(!f){ WARN("%s is not a SwitchRecomp module\n",p); return -1; }
#if defined(_WIN32)
  { /* tell gcc builds from tcc builds by the PE linker version (ld 2.x vs tcc 6.0). tcc code is a lot slower */
    const u8* b=(const u8*)h; u32 lf; memcpy(&lf,b+0x3C,4); u8 mj=b[lf+24+2], mn=b[lf+24+3];
    g_code_tcc= mj==6 && mn==0;
    if(g_code_tcc) LOG("code: %s_code.dll was compiled with TCC. It runs several times slower than with GCC: recompile with GCC (SwitchRecomp, compiler GCC) for much better performance\n",g_exename);
    else LOG("code: %s_code.dll compiled with GCC (linker %u.%u)\n",g_exename,mj,mn); }
#endif
  g_mod=f(); return 0; }

static void build_dispatch(void){
  g_code_lo=g_mod->code_lo; g_code_hi=g_mod->code_hi;
  { extern u64 nvn_hook_reserve(u64); g_code_hi=nvn_hook_reserve(g_code_hi); }   /* synthetic NVN entry addresses after the code, see nvn_hook.c */
  u64 n=(g_code_hi-g_code_lo)/4;
  g_disp=calloc(n?n:1,sizeof(GuestFn));
  for(u32 i=0;i<g_mod->nentries;i++){ u64 a=g_mod->entry_addr[i]; if(a>=g_code_lo && a<g_code_hi) g_disp[(a-g_code_lo)/4]=g_mod->entry_fn[i]; }
  swr_interp_entry=g_mod->interp;
}

void services_init(void){
  extern void svc_core_init(void), svc_hid_init(void), svc_fs_init(void), svc_vi_init(void), svc_pl_init(void);
  svc_core_init(); svc_hid_init(); svc_fs_init(); svc_vi_init(); nv_init(); svc_pl_init();
}

#if defined(__APPLE__)
#include <mach-o/dyld.h>
#include <limits.h>
#include <stdlib.h>
#endif
static void split_path(const char* argv0){
  char p[1024]; strncpy(p,argv0?argv0:"",1023); p[1023]=0;
#if defined(__APPLE__)
  { /* macOS: the real path of the executable, so it works from any folder and inside an .app */
    char e[1024]; uint32_t n=sizeof e; char r[PATH_MAX];
    if(!_NSGetExecutablePath(e,&n) && realpath(e,r)){ strncpy(p,r,1023); p[1023]=0; } }
#endif
  char* s1=strrchr(p,'/'), *s2=strrchr(p,'\\'), *s=s1>s2? s1 : s2;
  const char* base= s? s+1 : p;
  strncpy(g_exename,base,255); char* dot=strrchr(g_exename,'.'); if(dot && (!strcmp(dot,".exe")||!strcmp(dot,".EXE"))) *dot=0;
  if(s){ s[1]=0; strncpy(g_exedir,p,1023); } else g_exedir[0]=0;
}

/* where exefs/ and romfs/ are read from: game_dump= in the ini (the user's own extracted dump, read in place) or
   <name>_data/. saves, sdmc and fonts always stay in <name>_data/, so a dump folder can be read-only */
static int has_exefs(const char* d){ char q[1200]; snprintf(q,sizeof q,"%sexefs/main",d); if(plat_file_size(q)) return 1; snprintf(q,sizeof q,"%sexefs/main.nro",d); return plat_file_size(q)!=0; }
static void dir_slash(char* d, size_t n){ size_t L=strlen(d); while(L && (d[L-1]==' ')) d[--L]=0; if(L && d[L-1]!='/' && d[L-1]!='\\' && L+1<n){ d[L]='/'; d[L+1]=0; } }
static u64 npdm_program_id(const char* dir){ char q[1200]; snprintf(q,sizeof q,"%sexefs/main.npdm",dir); FILE* f=fopen(q,"rb"); if(!f) return 0;
  u8 h[0x80]; u64 id=0; u32 aci=0; if(fread(h,1,0x80,f)==0x80 && !memcmp(h,"META",4)){ memcpy(&aci,h+0x70,4); u8 a[0x18];
    if(!fseek(f,aci,SEEK_SET) && fread(a,1,0x18,f)==0x18 && !memcmp(a,"ACI0",4)) memcpy(&id,a+0x10,8); }
  fclose(f); return id; }
static int dump_ok(const char* d, char* why, size_t n){
  if(!has_exefs(d)){ snprintf(why,n,"%s has no exefs/main in it.",d); return 0; }
  u64 id=npdm_program_id(d);
  if(id && g_mod && g_mod->title_id && id!=g_mod->title_id){ snprintf(why,n,"%s is a different game (title %016llx, this build is for %016llx).",d,(unsigned long long)id,(unsigned long long)g_mod->title_id); return 0; }
  char q[1200]; snprintf(q,sizeof q,"%sromfs",d); snprintf(why,n,"%s",""); if(!plat_is_dir(q)){ snprintf(q,sizeof q,"%sromfs.bin",d); if(!plat_file_size(q)) snprintf(why,n,"%sromfs is missing: the game will stop when it reads its data.",d); }
  return 1; }
static void resolve_dump(void){
  extern void ini_write(void); extern void ini_set(const char*, const char*); extern int backend_pick_folder(const char* title, char* out, int n);
  char why[1400]="";
  const char* v=ini_get("game_dump","");
  if(v[0]){ snprintf(g_dumpdir,sizeof g_dumpdir,"%s",v); dir_slash(g_dumpdir,sizeof g_dumpdir);
    if(dump_ok(g_dumpdir,why,sizeof why)){ LOG("dump: %s\n",g_dumpdir); if(why[0]) WARN("dump: %s\n",why); return; }
    WARN("dump: game_dump=%s can't be used: %s\n",v,why); }
  snprintf(g_dumpdir,sizeof g_dumpdir,"%s",g_datadir);
  if(dump_ok(g_dumpdir,why,sizeof why)) return;
  for(int tries=0;tries<3;tries++){
    char pick[1024]="";
    if(!backend_pick_folder("Select the folder with YOUR dump of the game (it has exefs and romfs inside)",pick,sizeof pick)) break;
    dir_slash(pick,sizeof pick);
    if(dump_ok(pick,why,sizeof why)){ snprintf(g_dumpdir,sizeof g_dumpdir,"%s",pick); ini_set("game_dump",pick); ini_write(); LOG("dump: linked %s\n",pick); return; }
    { extern void win_fatal_box(const char*); char m[1600]; snprintf(m,sizeof m,"That folder can't be used:\n%s",why); WARN("dump: %s\n",m);
#if defined(_WIN32)
      win_fatal_box(m);
#endif
    } }
  fatal("No game dump found.\n\nThis program has no game data of its own. Extract YOUR copy of the game (exefs and romfs, see README.md) and "
        "pick that folder when asked, or set game_dump= in %s.ini.",g_exename); }

/* a "key": "value" string from a small JSON file, or "" */
static void json_str(const char* js, const char* key, char* o, size_t n){
  o[0]=0; char k[64]; snprintf(k,sizeof k,"\"%s\"",key); const char* p=strstr(js,k); if(!p) return;
  p=strchr(p+strlen(k),':'); if(!p) return; p++; while(*p==' ') p++; if(*p!='"') return; p++;
  size_t i=0; while(*p && *p!='"' && i+1<n) o[i++]=*p++; o[i]=0; }

/* the log header: the PC, what was built from which copy, who started it and the settings that differ from the
   defaults. Bug reports start from the .log, so everything needed to tell setups apart is in its first lines */
static void log_header(void){
  { char si[320]; plat_system_info(si,sizeof si); LOG("system: %s\n",si); }
  { char p[1300]; snprintf(p,sizeof p,"%sopenjamboree_build.json",g_exedir); FILE* f=fopen(p,"rb");
    if(f){ char js[4096]; size_t n=fread(js,1,sizeof js-1,f); js[n]=0; fclose(f);
      char rel[64], ver[32], code[80]; json_str(js,"release",rel,sizeof rel); json_str(js,"version",ver,sizeof ver); json_str(js,"main_sha256",code,sizeof code);
      LOG("build: OpenJamboree %s, game %s (code %.16s)\n",rel[0]? rel : "?",ver[0]? ver : "?",code[0]? code : "?"); } }
  { const char* rl=getenv("RECOMPLAUNCHER"); const char* rv=getenv("RECOMPLAUNCHER_VERSION"); int by_rl= rl && !strcmp(rl,"1");
    LOG("started by: %s%s\n",by_rl? "RecompLauncher " : "the start screen or directly",by_rl? (rv? rv : "(version not given)") : ""); }
  { char ch[1024]=""; size_t L=0; int nc=0;
    for(int s=0;INI_SECS[s].title;s++) for(const IniOpt* o=INI_SECS[s].o;o->key;o++){
      if(!strcmp(o->key,"game_dump") || !strcmp(o->key,"keyboard_text") || strstr(o->key,"path")) continue;   /* paths and names */
      const char* v=ini_get(o->key,o->def); if(!strcmp(v,o->def)) continue;
      if(L<sizeof ch-80) L+=snprintf(ch+L,sizeof ch-L,"%s%s=%s",nc? ", " : "",o->key,v);
      nc++; }
    LOG("settings changed from the defaults: %s\n",nc? ch : "none"); } }

int swr_main(int argc, char** argv){
  split_path(argv[0]);
  char ini[1400];
  snprintf(ini,sizeof ini,"%s%s.ini",g_exedir,g_exename); ini_open(ini);
  for(int i=1;i<argc;i++){ if(!strcmp(argv[i],"-v")) g_verbose=2; else if(!strncmp(argv[i],"--",2) && strchr(argv[i],'=')){ char k[256]; snprintf(k,sizeof k,"%s",argv[i]+2); char* e=strchr(k,'='); if(!e) continue; *e=0; backend_ini(k,e+1); if(!strcmp(k,"docked")) g_opt_docked=atoi(e+1); if(!strcmp(k,"fps_limit")){ g_opt_fps=atoi(e+1); if(g_opt_fps!=30 && g_opt_fps<60 && g_opt_fps!=0) g_opt_fps=60; } } }
  { extern int plat_identity_early(void); plat_identity_early(); }   /* before anything can land in the game's address range */
  snprintf(g_datadir,sizeof g_datadir,"%s%s_data/",g_exedir,g_exename);
  snprintf(g_hints_path,sizeof g_hints_path,"%s%s.hints",g_exedir,g_exename);
  pm_init(&g_hint_lock); pm_init(&g_flock);
  plat_install_crash_handler();
  g_t0=plat_ns();
  pm_init(&g_vt_m);
  g_vt_mi=1;
  LOG("SwitchRecomp - %s (runtime %s, built %s)\n",g_exename,SWR_RUNTIME_VERSION,__DATE__);
  log_header();
  extern int g_edenvk_want, gpu_nvn_wanted(void);
  g_speed_available=!g_edenvk_want && !gpu_nvn_wanted();
  const char* speed_option=getenv("SWR_SPEED");
  if(speed_option && (!strcmp(speed_option,"2") || !strcmp(speed_option,"4"))){
    if(swr_speed_available()){
      pm_lock(&g_vt_m);
      speed_set_locked(speed_option[0]-'0');
      pm_unlock(&g_vt_m);
      LOG("fast-forward: %dx\n",swr_speed());
    } else WARN("fast-forward: SWR_SPEED requires the OpenGL renderer; using 1x\n");
  } else if(speed_option && strcmp(speed_option,"1")) WARN("fast-forward: SWR_SPEED must be 1, 2, or 4; using 1x\n");
  if(load_code()) fatal("Could not load the game's recompiled code.");
  if(g_mod->abi!=2) fatal("The recompiled code is from another SwitchRecomp version.");
  g_title_id=g_mod->title_id;
  resolve_dump();
  { /* npdm MMU flags: bits 1-3 = address space type, 1 = the old 36-bit one */
    char q[1200]; snprintf(q,sizeof q,"%sexefs/main.npdm",g_dumpdir); FILE* f=fopen(q,"rb");
    if(f){ u8 h[0x10]; if(fread(h,1,0x10,f)==0x10 && !memcmp(h,"META",4) && ((h[0x0C]>>1)&7)==1){ mem_layout_36bit(); LOG("npdm: 36-bit address space (stack and TLS kept below 64 GB)\n"); } fclose(f); } }
  if((g_title_id>>56)==0x04 && !getenv("SWR_HEAP8")){ mem_layout_nx2(); LOG("memory: Switch 2 layout, 12 GB heap region\n"); }
  mem_init(); if(g_opt_null_trap){ plat_vm_readonly(g_mem,0x10000); LOG("null_trap: writes to page 0 crash with a log\n"); }
  kernel_init(); build_dispatch();
  if(g_mod->init) g_mod->init(&g_rtapi);
  load_hints();
  if(loader_load()) fatal("Could not load the game executables from %sexefs/",g_dumpdir);
  { /* npdm SystemResourceSize; newer SDKs only init their VM allocator when > 0 */
    extern u64 g_sysres_size; char q[1200]; snprintf(q,sizeof q,"%sexefs/main.npdm",g_dumpdir); FILE* f=fopen(q,"rb");
    if(f){ u8 h[0x20]; if(fread(h,1,0x20,f)==0x20 && !memcmp(h,"META",4)){ u32 v; memcpy(&v,h+0x14,4); g_sysres_size=v; } fclose(f); }
    LOG("npdm: system resource %.1f MB\n",g_sysres_size/1048576.0); }
  services_init(); romfs_init(); gpu_init();
  { extern void hle_install(void); hle_install(); }
  video_init(g_mod->title? g_mod->title : g_exename);
  { extern void plat_prof_start(int); if(g_opt_prof){ plat_prof_start(0); LOG("profile: active (profile.txt every 10 s)\n"); } }
  kernel_run_main(g_mod->mods[0].base+g_mod->mods[0].text_off,g_mod->main_stack?g_mod->main_stack:0x100000,(int)g_mod->main_prio,(int)g_mod->main_core);
  /* Accelerate display events while keeping frontend maintenance at 60 Hz wall time. */
  const u64 frontend_period=16666667ull;
  u64 next=plat_ns(), next_frontend=next;
  int tick=0, last_speed=swr_speed();
  while(!g_quit){
    u64 now=plat_ns();
    int speed=swr_speed();
    if(speed!=last_speed){ next=now; last_speed=speed; }
    if(now>=next){
      video_poll(); hid_update(); vsync_tick_vt();
      next+=frontend_period/(u64)speed;
      if(next<now) next=now+frontend_period/(u64)speed;
    }
    if(now>=next_frontend){
      next_frontend+=frontend_period;
      if(now>next_frontend && now-next_frontend>100000000ull) next_frontend=now+frontend_period;
#if defined(SWR_RECORD_AUDIO)
      {extern void rec_watchdog(void); rec_watchdog(); }
#endif
      {extern void swr_audout_tick(void); swr_audout_tick(); }
      if(tick%60==0){ ini_poll(); { extern void nvn_census_tick(void); nvn_census_tick(); } }
      { extern void kernel_heal_mutexes(void); kernel_heal_mutexes(); }
      /* bail out of the slow clock if nothing was presented for 3s */
      { static int lf=-1, still; if(swr_smooth_clock() && !__atomic_load_n(&g_rec_active,__ATOMIC_RELAXED)){ if(g_frames!=lf){ lf=g_frames; still=0; } else if(++still==180){ vt_set(0); WARN("smooth recording: the game stopped presenting images; back to the normal clock\n"); } } else { lf=-1; still=0; } }
      frontend_frame();
      if(++tick%300==0) save_hints();
      /* dump thread states to threads.txt every 15s, useful when something hangs */
      if(tick%900==0){ extern __thread FILE* g_log_redirect; extern void kernel_dump_threads(void); char p[1200]; snprintf(p,sizeof p,"%sthreads.txt",g_exedir);
        FILE* f=fopen(p,"w"); if(f){ extern void gpu_gl_stall_report(void); fprintf(f,"second %d, frames %d\n",tick/60,g_frames); g_log_redirect=f; gpu_gl_stall_report(); kernel_dump_threads(); g_log_redirect=NULL; fclose(f); } }
      /* auto diag only with diag=1, F5 always works */
      { extern int g_opt_diag; if(g_opt_diag && (tick==60*20 || tick==60*40)){ extern void gpu_gl_dump_rts(void); gpu_gl_dump_rts(); } }
      /* after jumping out of a driver crash the driver can keep a lock it never lets go of, and the game just stops
         with no image. the shader is on the skip list already, so close with a message instead of hanging forever */
      { extern volatile int g_driver_recovered; static int lf=-1, still; if(!g_driver_recovered || g_frames!=lf){ lf=g_frames; still=0; }
        else if(++still==60*8) fatal("The video driver crashed while compiling a shader and stopped responding.\nThat shader is on the skip list now, open the game again: from now on this game compiles\nits shaders in a separate process, so a driver crash can't stop it.\n(if it keeps happening, update the video driver)"); }
      { static int last_frames=-1, still=0, dumps=0; if(g_frames!=last_frames){ last_frames=g_frames; still=0; }
        /* the first dump after 6 s: people close a frozen game before 15 */
        else if(++still==60*(dumps? 15 : 6) && dumps<4){ int sec= dumps? 15 : 6; dumps++; still=0; extern void kernel_dump_threads_stall(void);
          LOG("warning: %d s without a new image (frames=%d, GPU submits=%llu)\n",sec,g_frames,(unsigned long long)g_gpu_submits); kernel_dump_threads_stall(); } }
    }
    u64 wake=next<next_frontend? next : next_frontend;
    now=plat_ns();
    if(wake>now) plat_sleep_ns((i64)(wake-now));
  }
  save_hints(); { extern void gpu_gl_rec_finish(void); gpu_gl_rec_finish(); } LOG("Exit.\n"); fflush(NULL);
#if defined(_WIN32)
  TerminateProcess(GetCurrentProcess(),0);   /* don't join the guest threads */
#endif
  _exit(0);
}

#if !defined(_WIN32)
#include <dlfcn.h>

int dladdr_name(void* pc, char* out, int n){ Dl_info i; if(dladdr(pc,&i) && i.dli_sname){ snprintf(out,n,"%s+%lx",i.dli_sname,(unsigned long)((u8*)pc-(u8*)i.dli_saddr)); return 1; } return 0; }
#endif

/* ============================================================ audio */
#include "audio.h"
/* audren RequestUpdate: check the sections, mix the voices and send back the playback state */

/* RequestUpdate layout like yuzu's InfoUpdater. header (in and out): revision, behaviour, memory_pools, voices,
   voice_resources, effects, mixes, sinks, performance, splitter, render_info, pad[4], total */
int audren_update(SvcObj* o, IpcCtx* c){
  u64 ia=0,is=0,oa=0,os=0; buf_in(c,0,&ia,&is); buf_out(c,0,&oa,&os);
  if(!ia || !oa || is<0x40 || is>(64ull<<20) || ia>=AS_SIZE || is>AS_SIZE-ia || oa>=AS_SIZE || os>AS_SIZE-oa) return RC(153,4);
  u8* in=GP(ia); u8* out=GP(oa);
  u32 ih[16]; memcpy(ih,in,64);
  u64 sections=0; for(int k=1;k<=10;k++) sections+=ih[k];
  if(sections>is-0x40) return RC(153,4);
  u32 rev=ih[0]; int revn=(int)((rev>>24)&0xFF)-'0'; if(revn<0) revn=0;
  u32 behav=ih[1], mp=ih[2], vo=ih[3], vr=ih[4], ef=ih[5];
  u32 npools=mp/0x20, nvoices=vo/0x170, neff=ef/0xC0, nsinks=ih[7]/0x140;
  /* the game sizes the output from the counts it opened the renderer with (voices @0x10, sinks @0x14, effects
     @0x18 of AudioRendererParameter), not from the input sizes. newer SDKs make some input structs bigger, so the
     counts come from there and the input stride from size/count */
  u32 vstride=0x170, estride=0xC0;
  if(o->data){ u32 pv, ps, pe; memcpy(&pv,(u8*)o->data+0x10,4); memcpy(&ps,(u8*)o->data+0x14,4); memcpy(&pe,(u8*)o->data+0x18,4);
    if(pv && pv<=4096 && vo && vo%pv==0 && vo/pv>=0x170){ nvoices=pv; vstride=vo/pv; }
    if(pe && pe<=4096 && ef && ef%pe==0 && ef/pe>=0xC0){ neff=pe; estride=ef/pe; }
    if(ps<=64 && ih[7]%(ps? ps : 1)==0) nsinks=ps;
    static int said; if(!said && (vstride!=0x170 || estride!=0xC0 || nsinks!=ih[7]/0x140)){ said=1;
      LOG("audren: input strides voice %#x effect %#x, sinks %u (input %u bytes)\n",vstride,estride,nsinks,ih[7]); } }
  u8* p=in+0x40+behav;
  u8* pools_in=p; p+=mp; u8* resources_in=p; p+=vr; u8* voices_in=p; p+=vo; u8* eff_in=p;
  if(nvoices>4096 || npools>4096 || neff>4096 || nsinks>64) return RC(153,4);
  int eff_v2 = revn>=9;
  u32 o_mp=npools*0x10, o_vo=nvoices*0x10, o_ef=neff*(eff_v2? 0x90 : 0x10), o_sk=nsinks*0x20, o_pf=0x10, o_bh=0xB0, o_ri= revn>=5? 0x10 : 0;
  u32 oh[16]; memset(oh,0,sizeof oh);
  oh[0]=rev; oh[1]=o_bh; oh[2]=o_mp; oh[3]=o_vo; oh[4]=0; oh[5]=o_ef; oh[6]=0; oh[7]=o_sk; oh[8]=o_pf; oh[9]=0; oh[10]=o_ri;
  oh[15]=0x40+o_mp+o_vo+o_ef+o_sk+o_pf+o_bh+o_ri;
  if(oh[15]>os){ WARN("audren: output buffer too small (%u > %llu)\n",oh[15],(unsigned long long)os);
    LOG("audren: REV%d header in: %x %x %x %x %x %x %x %x %x %x %x  counts: pools %u voices %u effects %u sinks %u\n",revn,ih[0],ih[1],ih[2],ih[3],ih[4],ih[5],ih[6],ih[7],ih[8],ih[9],ih[10],npools,nvoices,neff,nsinks);
    if(o->data){ const u32* pp=(const u32*)o->data; LOG("audren: params %x %x %x %x %x %x %x %x %x %x %x %x %x\n",pp[0],pp[1],pp[2],pp[3],pp[4],pp[5],pp[6],pp[7],pp[8],pp[9],pp[10],pp[11],pp[12]); }
    return RC(153,4); }
  static int said; if(!said){ said=1; LOG("audren: REV%d, %u pools, %u voices, %u effects, %u sinks\n",revn,npools,nvoices,neff,nsinks); }
  memset(out,0,oh[15]); memcpy(out,oh,64);
  u8* q=out+0x40;
  /* pools: RequestAttach(4)->Attached(5), RequestDetach(2)->Detached(3) */
  for(u32 i=0;i<npools;i++){ u32 st; memcpy(&st,pools_in+i*0x20+0x10,4);
    u32 ns= st==4? 5 : st==2? 3 : st; memcpy(q+i*0x10,&ns,4); }
  q+=o_mp;
  /* render every 5ms quantum that went by, even when renderer events get merged. one IPC per wakeup loses audio
     time when the PC is busy, and counting those shorter samples at 48k makes the music run ahead of the video */
  unsigned blocks=1; u64 block_end=0;
  int guest_dsp=0; unsigned aux_lap=0;   /* quanta in the smallest AUX ring */
  for(u32 i=0;i<neff;i++){ const u8* e=eff_in+i*estride; if(e[0]!=2 || !e[2]) continue;
    u32 ch,cap; memcpy(&ch,e+0x50,4); memcpy(&cap,e+0x58,4); unsigned lap= ch? cap/(ch*SWR_AUDIO_FRAMES) : 0;
    guest_dsp=1; if(!aux_lap || lap<aux_lap) aux_lap=lap; }
  if(o->u[3]==0){
    u64 now=guest_ns();
    int starts_voice=0;
    for(u32 i=0;i<nvoices;i++){ const u8* v=voices_in+i*vstride; if(v[8] && v[9] && v[10]==0){ starts_voice=1; break; } }
    /* a sound that comes after an idle or loading gap starts now, don't burn the idle time playing that short
       sound all at once */
    if(!o->u[6] || (!o->u[7] && starts_voice && now>o->u[6])) o->u[6]=now;
    while(now<o->u[6]){
      u64 left=o->u[6]-now; plat_sleep_ns((i64)(left>1000000?1000000:left)); now=guest_ns();
    }
    u64 due=(now-o->u[6])/5000000ull+1;
    /* AUX needs a guest turn to read the send ring and fill the return ring. a ring holds a few quanta, so a late IPC
       renders up to a lap minus one and the game catches up on its next turn. one quantum per IPC played SMO's
       title voice at half speed and an octave down on a 2 core PC. past 250ms of debt start over from now */
    if(guest_dsp && due>50){ o->u[6]=now; due=1; }
    { unsigned most= !guest_dsp? 200 : aux_lap>5? 4 : aux_lap>1? aux_lap-1 : 1; blocks=(unsigned)(due>most?most:due); }
    block_end=o->u[6]+5000000ull;
  } else o->u[6]=0;
  u8* continuation=NULL;
  if(blocks>1 && vo){
    continuation=malloc(vo);
    if(!continuation) return RC(153,4);
    memcpy(continuation,voices_in,vo);
    /* new voice setup and buffer drops happen once per IPC, not once per catch up quantum. the guest's input
       buffer is never touched */
    for(u32 i=0;i<nvoices;i++){ continuation[i*vstride+8]=0; continuation[i*vstride+0x159]=0; }
  }
  swr_audio_configure_effects(o,eff_in,neff,estride);
  /* a new voice only waits out the catch up quanta of this same IPC. with AUX that's one quantum per IPC, making it
     wait for the whole debt across IPCs kept SMO's title voice and music silent on slow PCs */
  swr_audio_begin_update(o,blocks);
  float pcm[SWR_AUDIO_FRAMES*2];
  for(unsigned block=0;block<blocks;block++){
    int active=swr_audio_mix(o,block && continuation?continuation:voices_in,nvoices,vstride,resources_in,vr,
        eff_in+ef,ih[6],eff_in+ef+ih[6],ih[7],q,pcm);
    o->u[7]=(u64)active;
    if(o->u[3]==0){ swr_audio_submit_at(pcm,SWR_AUDIO_FRAMES,block_end); o->u[6]+=5000000ull; block_end+=5000000ull; }
  }
  free(continuation);
  {extern void audren_signal_ready(int); audren_signal_ready(o->u[3]==0 && o->u[6]<=guest_ns()); }
  q+=o_vo;
  /* effects: Enabled(3) / Disabled(4) */
  for(u32 i=0;i<neff;i++){ u8 en=eff_in[i*estride+2]; q[i*(eff_v2?0x90:0x10)]= en? 3 : 4; }
  q+=o_ef; q+=o_sk; q+=o_pf; q+=o_bh;
  if(o_ri){ u64 frames=o->u[5]++; memcpy(q,&frames,8); }
  return 0;
}

/* pl:u shared fonts. we don't ship nintendo's, so we use GAME_data/fonts/<Name>.bfttf|.ttf if it's there, if not a
   system ttf (Arial, Segoe UI, DejaVu) wrapped in BFTTF */
static const char* g_font_names[6]={"FontStandard","FontChineseSimplified","FontExtendedChineseSimplified","FontChineseTraditional","FontKorean","FontNintendoExtended"};

static u32 g_font_off[6], g_font_size[6]; static int g_fonts_ready;

static u8* read_file_all(const char* path, u64* size){
  FILE* f=fopen(path,"rb"); if(!f) return NULL; fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET);
  if(n<=0){ fclose(f); return NULL; } u8* d=malloc((size_t)n+4); memset(d+n,0,4); if(fread(d,1,(size_t)n,f)!=(size_t)n){ fclose(f); free(d); return NULL; } fclose(f); *size=(u64)n; return d; }

static u32 bswap32_(u32 v){ return (v>>24)|((v>>8)&0xFF00)|((v<<8)&0xFF0000)|(v<<24); }

static u8* font_fallback(u64* size){
  const char* cands[8]; int n=0; char w1[512], w2[512], w3[512];
#if defined(_WIN32)
  const char* wd=getenv("WINDIR"); if(!wd) wd="C:\\Windows";
  snprintf(w1,sizeof w1,"%s\\Fonts\\arial.ttf",wd); snprintf(w2,sizeof w2,"%s\\Fonts\\segoeui.ttf",wd); snprintf(w3,sizeof w3,"%s\\Fonts\\tahoma.ttf",wd);
  cands[n++]=w1; cands[n++]=w2; cands[n++]=w3;
#else
  (void)w1; (void)w2; (void)w3;
  cands[n++]="/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"; cands[n++]="/usr/share/fonts/TTF/DejaVuSans.ttf"; cands[n++]="/usr/share/fonts/truetype/freefont/FreeSans.ttf";
#endif
  for(int i=0;i<n;i++){ u8* d=read_file_all(cands[i],size); if(d){ LOG("pl: system font -> %s\n",cands[i]); return d; } }
  return NULL; }

static void fonts_fill(u8* shm, u64 cap){
  if(g_fonts_ready) return; g_fonts_ready=1;
  const u32 RESULT=0x7f9a0218u, MAGIC=0x36f81a1eu; u32 key=bswap32_(RESULT^MAGIC);
  u64 off=0; u8* fb=NULL; u64 fbs=0; u32 fb_off=0, fb_size=0;
  for(int i=0;i<6;i++){
    char p[1200]; u64 sz=0; u8* d=NULL; int is_bfttf=0;
    snprintf(p,sizeof p,"%sfonts/%s.bfttf",g_datadir,g_font_names[i]); d=read_file_all(p,&sz); if(d) is_bfttf=1;
    if(!d){ snprintf(p,sizeof p,"%sfonts/%s.ttf",g_datadir,g_font_names[i]); d=read_file_all(p,&sz); }
    if(!d){ /* one fallback font for every slot */
      if(fb_size){ g_font_off[i]=fb_off; g_font_size[i]=fb_size; continue; }
      if(!fb) fb=font_fallback(&fbs); if(!fb){ WARN("pl: no TTF font found; system text will not be shown\n"); return; }
      d=fb; sz=fbs; }
    else LOG("pl: %s <- %s\n",g_font_names[i],p);
    u64 words=(sz+3)/4;
    if(off+8+words*4>cap){ WARN("pl: font %s does not fit\n",g_font_names[i]); if(d!=fb) free(d); continue; }
    u32 h0=bswap32_(MAGIC), h1=bswap32_((u32)(words*4))^key; memcpy(shm+off,&h0,4); memcpy(shm+off+4,&h1,4);
    if(is_bfttf){ /* bfttf -> decrypt, shmem holds plain ttf */
      u32 w0, w1; memcpy(&w0,d,4); memcpy(&w1,d+4,4); u32 k2=w0^RESULT; u32 tsz=bswap32_(w1^k2); if(tsz>sz-8) tsz=(u32)(sz-8);
      for(u64 k=0;k+8<sz;k+=4){ u32 w; memcpy(&w,d+8+k,4); w=bswap32_(w^k2); memcpy(shm+off+8+k,&w,4); }
      g_font_off[i]=(u32)off+8; g_font_size[i]=tsz; }
    else { memcpy(shm+off+8,d,sz); g_font_off[i]=(u32)off+8; g_font_size[i]=(u32)sz; }
    if(d==fb){ fb_off=g_font_off[i]; fb_size=g_font_size[i]; }
    off=(off+8+words*4+0xF)&~0xFull;
    if(d!=fb) free(d);
  }
  if(fb) free(fb);
}

static int pl_disp(SvcObj* o, IpcCtx* c){
  static KShmem* shm; extern KShmem* kshmem_new(u64,const char*); extern u8* kshmem_ptr(KShmem*);
  if(!shm){ shm=kshmem_new(0x1100000,"font"); kobj_ref(&shm->o); fonts_fill(kshmem_ptr(shm),0x1100000); }
  u32 id=in32(c,0); if(id>5) id=0;
  switch(c->cmd){
    case 0: return 0;                                                       /* RequestLoad */
    case 1: out32(c,1); return 0;                                           /* GetLoadState: loaded */
    case 2: out32(c,g_font_size[id]); return 0;                             /* GetSize */
    case 3: out32(c,g_font_off[id]); return 0;                              /* GetSharedMemoryAddressOffset */
    case 4: out_copy_h(c,h_new(&shm->o)); return 0;
    case 5: case 6: {                                                       /* GetSharedFontInOrderOfPriority */
      u64 a0,s0,a1,s1,a2,s2; buf_out(c,0,&a0,&s0); buf_out(c,1,&a1,&s1); buf_out(c,2,&a2,&s2);
      u32 n=6; for(u32 i=0;i<n;i++){ if(a0 && (i+1)*4<=s0) gw32(a0+i*4,i); if(a1 && (i+1)*4<=s1) gw32(a1+i*4,g_font_off[i]); if(a2 && (i+1)*4<=s2) gw32(a2+i*4,g_font_size[i]); }
      out8(c,1); c->out_size=4; out32(c,n); return 0; }
  }
  return stub_ok(o,c); }

static SvcObj* new_pl(void){ return svcobj_new("pl:u",pl_disp,0); }

void svc_pl_init(void){ svc_register("pl:u",new_pl); svc_register("pl:s",new_pl); }
