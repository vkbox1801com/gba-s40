#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdbool.h>
#include "libretro.h"
#include "s40/runtime.h"
#include "s40/audio.h"
extern uint32_t s40_arm_cpsr_mode(void);
extern uint32_t gba_rgb(unsigned,unsigned,unsigned);
extern void gba_fill(uint32_t*,unsigned,unsigned,int,int,int,int,uint32_t);
extern void gba_rrect(uint32_t*,unsigned,unsigned,int,int,int,int,uint32_t,uint32_t);
extern void gba_icon(uint32_t*,unsigned,unsigned,int,int,int,uint32_t);
extern void gba_tx(uint32_t*,unsigned,unsigned,int,int,const char*,uint32_t,int);
extern void gba_txc(uint32_t*,unsigned,unsigned,int,const char*,uint32_t,int);
extern void gba_chrome(uint32_t*,unsigned,unsigned);
extern void gba_play_intro3d(uint32_t*,unsigned,unsigned);
typedef struct{uint32_t magic;uint8_t ver,lang,fskip,scale,bright,hud,intro,bios,cache_idx,turbo,rewind,pad_rot,potato,fps_lim,audio,vol_idx,night;}GbaCfg;
static const uint8_t CACHE_OPTS[12]={0,2,4,6,8,10,12,16,18,20,24,32};
static const uint8_t TURBO_MUL[5]={2,3,4,6,8};
static const char* TURBO_LBL[5]={"2X","3X","4X","6X","MAX"};
static const uint8_t VOL_OPTS[10]={0,2,5,10,15,25,40,60,80,100};
static const char* CFG_PATHS[5]={"C:/predefgallery/gba/gba_s40.cfg","C:/predefgallery/gba_s40.cfg","C:/gba/gba_s40.cfg","D:/gba/gba_s40.cfg","D:/gba_s40.cfg"};
static GbaCfg cfg={0x47533430u,7,0,2,0,0,1,1,0,0,0,0,0,0,1,1,4,0};
uint32_t s40_rom_cache_limit_mb=8u;
static uint32_t* fb=NULL; static unsigned dw=0,dh=0,free_ram_mb=0;
static int vp_y=46,vp_h=160,vp_w=240,pause_req=0,exit_game=0,var_dirty=0,ff_on=0,ff_skip_draw=0,cfg_ok=0;
static unsigned pad_mask=0,frames_done=0,fps_val=0,fps_cnt=0,emu_val=0,emu_cnt=0,lim_n=0;
static uint32_t fps_t0=0,lim_t0=0,lut_r[32],lut_g[64],lut_b[32],rot_off[240];
static uint16_t row_lut[320],col_lut[240],rot_sx[320],rot_sy[240];
static size_t rot_pitch_cached=0;
static char rom_status[40]="",cur_rom[160]="";
static int snd_ok=0,snd_rc=0; static unsigned snd_src=32768u,snd_dst=22050u; static uint32_t snd_phase=0,snd_step=0;
static int16_t snd_out[2048];
static void* rew_buf[4]={0,0,0,0}; static size_t rew_sz=0; static unsigned rew_hd=0,rew_n=0; static uint32_t rew_t0=0;
static unsigned probe_ram(void){static void* bp[32];unsigned n=0;while(n<32){void* p=malloc(1048576u);if(!p)break;((volatile uint8_t*)p)[0]=0xA5;bp[n++]=p;}for(unsigned i=n;i>0;--i)free(bp[i-1]);return n;}
static unsigned active_cache_mb(void){if(cfg.cache_idx)return CACHE_OPTS[cfg.cache_idx%12];unsigned a=free_ram_mb>8u?(free_ram_mb-8u):2u;return a>24u?24u:a;}
static void snd_close(void){if(snd_ok){s40_audio_close();snd_ok=0;}}
static void snd_init(void){snd_close();snd_rc=0;if(!cfg.audio)return;
 snd_dst=(cfg.audio==2)?11025u:22050u;
 struct retro_system_av_info av;memset(&av,0,sizeof(av));retro_get_system_av_info(&av);
 snd_src=(av.timing.sample_rate>8000.0)?(unsigned)av.timing.sample_rate:32768u;
 snd_step=(uint32_t)(((uint64_t)snd_src<<16)/snd_dst);snd_phase=0;
 int rc=s40_audio_bind_device();if(rc<0){snd_rc=rc;return;}
 s40_audio_format fmt;fmt.rate=snd_dst;fmt.channels=2;fmt.volume=VOL_OPTS[cfg.vol_idx%10];fmt.buffer_ms=200;
 rc=s40_audio_open(&fmt);if(rc<0){snd_rc=rc;s40_audio_close();return;}
 snd_ok=1;snd_rc=1;}
static void draw_header(void){gba_chrome(fb,dw,dh);char rb[16];snprintf(rb,16,"RAM:%uM",free_ram_mb);gba_rrect(fb,dw,dh,(int)dw-62,8,54,17,gba_rgb(18,52,44),gba_rgb(48,215,155));gba_tx(fb,dw,dh,(int)dw-56,13,rb,gba_rgb(100,255,195),1);}
static void cfg_apply_luts(void){
 for(unsigned i=0;i<32;++i){unsigned v=i<<3;if(cfg.bright){v=(v*5u)/4u+18u;if(v>255u)v=255u;}if(cfg.night)v=(v*3u)/5u;lut_r[i]=0xFF000000u|(v<<16);lut_b[i]=v;}
 for(unsigned i=0;i<64;++i){unsigned v=i<<2;if(cfg.bright){v=(v*5u)/4u+18u;if(v>255u)v=255u;}if(cfg.night)v=(v*3u)/5u;lut_g[i]=v<<8;}
 vp_w=(int)(dw<240u?dw:240u);
 if(cfg.scale==0){vp_h=(int)(dh<160u?dh:160u);vp_y=(dh>=300u)?46:((int)dh-vp_h)/2;}
 else{vp_h=(int)(dh<=320u?dh:320u);vp_y=0;}
 for(int y=0;y<vp_h&&y<320;++y)row_lut[y]=(uint16_t)(((unsigned)y*160u)/(unsigned)(vp_h?vp_h:1));
 for(int x=0;x<vp_w&&x<240;++x)col_lut[x]=(uint16_t)(((unsigned)x*240u)/(unsigned)(vp_w?vp_w:1));
 unsigned rw=dw<=240u?dw:240u,rh=dh<=320u?dh:320u;
 for(unsigned y=0;y<rh;++y)rot_sx[y]=(uint16_t)((cfg.scale==2)?((y*240u)/rh):(((rh-1u-y)*240u)/rh));
 for(unsigned x=0;x<rw;++x)rot_sy[x]=(uint16_t)((cfg.scale==2)?(((rw-1u-x)*160u)/rw):((x*160u)/rw));
 rot_pitch_cached=0;}
static void cfg_load(void){cfg_ok=0;for(int i=0;i<5;++i){FILE* f=fopen(CFG_PATHS[i],"rb");if(f){GbaCfg t;size_t r=fread(&t,1,sizeof(t),f);fclose(f);if(r==sizeof(t)&&t.magic==0x47533430u&&t.ver==7){t.lang&=1;if(t.fskip>6)t.fskip=2;t.scale&=3;t.bright&=1;t.hud&=1;t.intro&=1;t.bios&=1;if(t.cache_idx>=12)t.cache_idx=0;if(t.turbo>=5)t.turbo=0;t.rewind&=1;t.pad_rot&=1;if(t.potato>2)t.potato=0;t.fps_lim&=1;if(t.audio>2)t.audio=1;if(t.vol_idx>9)t.vol_idx=4;t.night&=1;cfg=t;cfg_ok=1;break;}}}cfg_apply_luts();}
static int cfg_save(void){cfg.magic=0x47533430u;cfg.ver=7;cfg_ok=0;
 for(int i=0;i<5;++i){FILE* f=fopen(CFG_PATHS[i],"wb");if(f){size_t w=fwrite(&cfg,1,sizeof(cfg),f);fclose(f);if(w==sizeof(cfg)){cfg_ok=1;return 1;}}}
 if(cur_rom[0]){char cp[170];strncpy(cp,cur_rom,159);cp[159]=0;char* sl=cp;for(char* p=cp;*p;++p)if(*p==47||*p==92)sl=p;if(sl!=cp){*sl=0;char cf[180];snprintf(cf,180,"%s/gba_s40.cfg",cp);FILE* f=fopen(cf,"wb");if(f){size_t w=fwrite(&cfg,1,sizeof(cfg),f);fclose(f);if(w==sizeof(cfg)){cfg_ok=1;return 1;}}}}
 return 0;}
static void rew_free(void){for(int i=0;i<4;++i){if(rew_buf[i]){free(rew_buf[i]);rew_buf[i]=0;}}rew_sz=0;rew_hd=0;rew_n=0;}
static void rew_init(void){rew_free();if(!cfg.rewind)return;size_t sz=retro_serialize_size();if(!sz)return;rew_sz=sz;for(int i=0;i<4;++i){rew_buf[i]=malloc(sz);if(!rew_buf[i])break;}rew_t0=s40_uptime_ms();}
static void rew_tick(void){if(!cfg.rewind||!rew_sz)return;uint32_t now=s40_uptime_ms();if(now-rew_t0<2500u)return;rew_t0=now;if(rew_buf[rew_hd]&&retro_serialize(rew_buf[rew_hd],rew_sz)){rew_hd=(rew_hd+1u)&3u;if(rew_n<4u)++rew_n;}}
static void rew_pop(void){if(!rew_n||!rew_sz)return;rew_hd=(rew_hd+3u)&3u;--rew_n;if(rew_buf[rew_hd])retro_unserialize(rew_buf[rew_hd],rew_sz);rew_t0=s40_uptime_ms();}
static void retro_log(enum retro_log_level l,const char* f,...){(void)l;(void)f;}
static bool env_cb(unsigned cmd,void* d){
 switch(cmd){
  case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: return d&&*(enum retro_pixel_format*)d==RETRO_PIXEL_FORMAT_RGB565;
  case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY: case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY: *(const char**)d="C:/predefgallery/gba";return true;
  case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: ((struct retro_log_callback*)d)->log=retro_log;return true;
  case RETRO_ENVIRONMENT_GET_INPUT_BITMASKS: return true;
  case RETRO_ENVIRONMENT_GET_VARIABLE:{
   struct retro_variable* v=(struct retro_variable*)d;if(!v||!v->key)return false;
   if(!strcmp(v->key,"gpsp_bios")){v->value=cfg.bios?"original":"builtin";return true;}
   if(!strcmp(v->key,"gpsp_frameskip")){v->value=cfg.fskip?"fixed_interval":"auto";return true;}
   if(!strcmp(v->key,"gpsp_frameskip_threshold")){v->value="33";return true;}
   if(!strcmp(v->key,"gpsp_frameskip_interval")){static char fsb[2];fsb[0]=(char)(48+(cfg.fskip?cfg.fskip-1:1));fsb[1]=0;v->value=fsb;return true;}
   return false;}
  case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE: if(d){*(bool*)d=var_dirty!=0;var_dirty=0;}return true;
  default: return false;}
}
static void draw_game_hud(void){
 if(cfg.scale!=0)return;
 int hy=vp_y+vp_h+8,hh=(int)dh-hy-6;if(hh<20)return;
 gba_rrect(fb,dw,dh,6,hy,(int)dw-12,hh,gba_rgb(18,16,32),gba_rgb(70,62,130));
 char b[40];if(cfg.fskip)snprintf(b,40,"FPS:%u/%u FS:%u %s",fps_val,emu_val,(unsigned)(cfg.fskip-1),ff_on?TURBO_LBL[cfg.turbo%5]:(cfg.fps_lim?"60H":""));
 else snprintf(b,40,"FPS:%u/%u FS:A %s",fps_val,emu_val,ff_on?TURBO_LBL[cfg.turbo%5]:(cfg.fps_lim?"60H":""));
 if(cfg.hud)gba_tx(fb,dw,dh,14,hy+8,b,ff_on?gba_rgb(255,216,80):gba_rgb(80,255,175),1);
 if(hh>=58){char r2[40],sb[10];if(!cfg.audio)snprintf(sb,10,"OFF");else if(snd_ok)snprintf(sb,10,"OK");else snprintf(sb,10,"E%d",snd_rc);
  snprintf(r2,40,"JIT:%02X C:%uM SND:%s",(unsigned)s40_arm_cpsr_mode(),active_cache_mb(),sb);
  gba_tx(fb,dw,dh,14,hy+24,r2,snd_ok?gba_rgb(152,238,196):gba_rgb(152,188,238),1);
  gba_tx(fb,dw,dh,14,hy+42,"2468:DIR 5:A 0:B 1/3:LR",gba_rgb(214,222,248),1);
  gba_tx(fb,dw,dh,14,hy+56,"LS:FF RS:REW #:FS *:MN",gba_rgb(138,150,206),1);}}
static void video_cb(const void* data,unsigned w,unsigned h,size_t pitch){
 if(ff_skip_draw||!data||!fb)return;
 const uint8_t* base=(const uint8_t*)data;const uint32_t* lr=lut_r;const uint32_t* lg=lut_g;const uint32_t* lb=lut_b;
 if(cfg.scale==0){
  unsigned cw=w<240u?w:240u,ch=h<160u?h:160u,ox=(dw-cw)/2u;
  for(unsigned y=0;y<ch;++y){const uint16_t* s=(const uint16_t*)(base+y*pitch);uint32_t* d=fb+((unsigned)vp_y+y)*dw+ox;
   if(cfg.potato){for(unsigned x=0;x+1u<cw;x+=2u){uint32_t p=s[x];uint32_t c=lr[(p>>11)&31u]|lg[(p>>5)&63u]|lb[p&31u];d[x]=c;d[x+1u]=c;}}
   else{for(unsigned x=0;x+1u<cw;x+=2u){uint32_t p0=s[x],p1=s[x+1u];d[x]=lr[(p0>>11)&31u]|lg[(p0>>5)&63u]|lb[p0&31u];d[x+1u]=lr[(p1>>11)&31u]|lg[(p1>>5)&63u]|lb[p1&31u];}}}
 }else if(cfg.scale==1){
  if(dw==240u&&dh==320u&&w>=240u&&h>=160u){
   for(unsigned y=0;y<160u;++y){const uint16_t* s=(const uint16_t*)(base+y*pitch);uint32_t* d0=fb+(y*2u)*240u;
    if(cfg.potato){for(unsigned x=0;x<240u;x+=2u){uint32_t p=s[x];uint32_t c=lr[(p>>11)&31u]|lg[(p>>5)&63u]|lb[p&31u];d0[x]=c;d0[x+1u]=c;}}
    else{for(unsigned x=0;x<240u;x+=2u){uint32_t p0=s[x],p1=s[x+1u];d0[x]=lr[(p0>>11)&31u]|lg[(p0>>5)&63u]|lb[p0&31u];d0[x+1u]=lr[(p1>>11)&31u]|lg[(p1>>5)&63u]|lb[p1&31u];}}
    if(cfg.potato<2)memcpy(d0+240u,d0,240u*4u);}
  }else{unsigned cw=dw<=240u?dw:240u,ch=dh<=320u?dh:320u,st=(cfg.potato==2)?2u:1u;
   for(unsigned y=0;y<ch;y+=st){const uint16_t* s=(const uint16_t*)(base+row_lut[y]*pitch);uint32_t* d=fb+y*dw;
    for(unsigned x=0;x<cw;++x){uint32_t p=s[col_lut[x]];d[x]=lr[(p>>11)&31u]|lg[(p>>5)&63u]|lb[p&31u];}}}
 }else{
  unsigned cw=dw<=240u?dw:240u,ch=dh<=320u?dh:320u,pw=(unsigned)(pitch>>1),st=(cfg.potato==2)?2u:1u;
  if(rot_pitch_cached!=pitch){for(unsigned x=0;x<cw;++x)rot_off[x]=(uint32_t)rot_sy[x]*pw;rot_pitch_cached=pitch;}
  const uint16_t* sb=(const uint16_t*)data;
  for(unsigned y=0;y<ch;y+=st){unsigned sx=rot_sx[y];uint32_t* d=fb+y*dw;
   if(cfg.potato){for(unsigned x=0;x+1u<cw;x+=2u){uint32_t p=sb[rot_off[x]+sx];uint32_t c=lr[(p>>11)&31u]|lg[(p>>5)&63u]|lb[p&31u];d[x]=c;d[x+1u]=c;}}
   else{for(unsigned x=0;x<cw;++x){uint32_t p=sb[rot_off[x]+sx];d[x]=lr[(p>>11)&31u]|lg[(p>>5)&63u]|lb[p&31u];}}}}
 ++frames_done;++fps_cnt;uint32_t now=s40_uptime_ms();
 if(now-fps_t0>=1000u){fps_val=fps_cnt;emu_val=emu_cnt;fps_cnt=0;emu_cnt=0;fps_t0=now;draw_game_hud();}
 if(cfg.scale!=0&&cfg.hud){char mb[18];snprintf(mb,18,"%u/%u%s",fps_val,emu_val,ff_on?"F":"");int lw=0;while(mb[lw])++lw;gba_rrect(fb,dw,dh,2,2,lw*6+8,13,gba_rgb(10,12,24),gba_rgb(64,196,154));gba_tx(fb,dw,dh,6,5,mb,ff_on?gba_rgb(255,216,80):gba_rgb(80,255,175),1);}
 s40_display_present();}
static void audio_cb(int16_t l,int16_t r){(void)l;(void)r;}
static size_t audio_batch_cb(const int16_t* d,size_t n){
 if(!snd_ok||ff_on||!d||!n)return n;
 if(s40_audio_queued()>snd_dst/3u)return n;
 uint32_t g=((uint32_t)VOL_OPTS[cfg.vol_idx%10]*256u)/100u;if(cfg.night)g>>=2;if(!g)return n;
 unsigned out=0;uint32_t pos=snd_phase,lim=(uint32_t)(n<<16);
 while(pos<lim&&out<1024u){unsigned i=(pos>>16)<<1;snd_out[out*2u]=(int16_t)(((int32_t)d[i]*(int32_t)g)>>8);snd_out[out*2u+1u]=(int16_t)(((int32_t)d[i+1u]*(int32_t)g)>>8);++out;pos+=snd_step;}
 snd_phase=(pos>=lim)?(pos-lim):0u;if(out)s40_audio_write(snd_out,out);return n;}
static int state_io(int save){size_t sz=retro_serialize_size();if(!sz)return 0;void* buf=malloc(sz);if(!buf)return 0;char sp[170];snprintf(sp,170,"%s.s0",cur_rom);int ok=0;
 if(save){if(retro_serialize(buf,sz)){FILE* f=fopen(sp,"wb");if(f){ok=(fwrite(buf,1,sz,f)==sz);fclose(f);}}}
 else{FILE* f=fopen(sp,"rb");if(f){if(fread(buf,1,sz,f)==sz)ok=retro_unserialize(buf,sz);fclose(f);}}free(buf);return ok;}
static unsigned map_bit(int k){
 int r=(!cfg.pad_rot&&cfg.scale>=2)?cfg.scale:0;
 int u=RETRO_DEVICE_ID_JOYPAD_UP,dn=RETRO_DEVICE_ID_JOYPAD_DOWN,lf=RETRO_DEVICE_ID_JOYPAD_LEFT,rt=RETRO_DEVICE_ID_JOYPAD_RIGHT;
 if(r==2){u=RETRO_DEVICE_ID_JOYPAD_LEFT;dn=RETRO_DEVICE_ID_JOYPAD_RIGHT;lf=RETRO_DEVICE_ID_JOYPAD_DOWN;rt=RETRO_DEVICE_ID_JOYPAD_UP;}
 else if(r==3){u=RETRO_DEVICE_ID_JOYPAD_RIGHT;dn=RETRO_DEVICE_ID_JOYPAD_LEFT;lf=RETRO_DEVICE_ID_JOYPAD_UP;rt=RETRO_DEVICE_ID_JOYPAD_DOWN;}
 switch(k){case S40_KEYCODE_UP:case 50:return 1u<<u;case S40_KEYCODE_DOWN:case 56:return 1u<<dn;
  case S40_KEYCODE_LEFT:case 52:return 1u<<lf;case S40_KEYCODE_RIGHT:case 54:return 1u<<rt;
  case S40_KEYCODE_SELECT:case 53:return 1u<<RETRO_DEVICE_ID_JOYPAD_A;case 48:return 1u<<RETRO_DEVICE_ID_JOYPAD_B;
  case 49:return 1u<<RETRO_DEVICE_ID_JOYPAD_L;case 51:return 1u<<RETRO_DEVICE_ID_JOYPAD_R;
  case 55:return 1u<<RETRO_DEVICE_ID_JOYPAD_SELECT;case 57:return 1u<<RETRO_DEVICE_ID_JOYPAD_START;default:return 0;}}
static void input_poll_cb(void){s40_pump();s40_event ev;
 for(unsigned b=0;b<32u&&s40_poll_event(&ev);++b){int k=s40_event_key(&ev);
  if(ev.type==S40_FOCUS_LOST){pad_mask=0;continue;}
  if(ev.type==S40_KEY_DOWN||ev.type==S40_KEY_REPEAT){
   if(k==42){pause_req=1;continue;}
   if(k==35&&ev.type==S40_KEY_DOWN){cfg.fskip=(uint8_t)((cfg.fskip+1)%7);var_dirty=1;cfg_save();draw_game_hud();continue;}
   if(k==S40_KEYCODE_SOFT_LEFT&&ev.type==S40_KEY_DOWN){ff_on^=1;lim_t0=s40_uptime_ms();lim_n=0;draw_game_hud();continue;}
   if(k==S40_KEYCODE_SOFT_RIGHT&&ev.type==S40_KEY_DOWN){rew_pop();continue;}
   pad_mask|=map_bit(k);
  }else if(ev.type==S40_KEY_UP)pad_mask&=~map_bit(k);}}
static int16_t input_state_cb(unsigned p,unsigned d,unsigned i,unsigned id){(void)i;if(p||d!=RETRO_DEVICE_JOYPAD)return 0;return id==RETRO_DEVICE_ID_JOYPAD_MASK?(int16_t)pad_mask:((pad_mask&(1u<<id))?1:0);}
static int wait_key(void){for(;;){s40_pump();s40_event ev;if(s40_poll_event(&ev)&&(ev.type==S40_KEY_DOWN||ev.type==S40_KEY_REPEAT))return s40_event_key(&ev);s40_sleep_ms(14u);}}
static const char* sc_name(void){static const char* n[4]={"1:1","FULL","ROT-R","ROT-L"};return n[cfg.scale&3];}
static const char* pot_name(void){static const char* n[3]={"OFF","HALF","SCAN"};return n[cfg.potato%3];}
static const char* aud_name(void){static const char* n[3]={"OFF","22K","11K"};return n[cfg.audio%3];}
static void draw_kv(int ry,const char* k,const char* v,int act,uint32_t vc){
 if(act){gba_rrect(fb,dw,dh,10,ry-6,(int)dw-20,22,gba_rgb(44,38,94),gba_rgb(104,92,232));gba_fill(fb,dw,dh,12,ry-3,3,16,gba_rgb(72,240,192));}
 else gba_fill(fb,dw,dh,10,ry-6,(int)dw-20,22,gba_rgb(19,18,34));
 gba_tx(fb,dw,dh,20,ry,k,act?gba_rgb(255,255,255):gba_rgb(184,192,226),1);
 if(v[0]){int vl=0;while(v[vl])++vl;int px=(int)dw-18-vl*6;gba_rrect(fb,dw,dh,px-5,ry-4,vl*6+10,15,act?gba_rgb(24,52,74):gba_rgb(28,28,50),act?vc:gba_rgb(56,56,94));gba_tx(fb,dw,dh,px,ry,v,vc,1);}}
static void settings_menu(void){int sel=0;draw_header();for(;;){gba_rrect(fb,dw,dh,6,42,(int)dw-12,248,gba_rgb(16,16,30),gba_rgb(56,52,108));
 gba_tx(fb,dw,dh,16,50,cfg.lang?"SETTINGS":"HACTPOjKi",gba_rgb(80,248,188),1);
 gba_tx(fb,dw,dh,(int)dw-62,50,cfg_ok?"SAVED":"NO CFG",cfg_ok?gba_rgb(80,248,188):gba_rgb(255,140,110),1);
 const char* ks[16]={"AUDIO","VOLUME",cfg.lang?"NIGHT":"HOcv","60HZ LIM",cfg.lang?"LANG":"rsyK",cfg.lang?"FRAMESKIP":"pPOpuCK",cfg.lang?"POTATO":"KAPTOwKA",cfg.lang?"SCREEN":"eKPAH",cfg.lang?"PAD ROT":"pOBOPOT",cfg.lang?"GAMMA":"rPKOCTv",cfg.lang?"TURBO":"uCKOPEHiE",cfg.lang?"REWIND":"OTKAT",cfg.lang?"FPS HUD":"CcETciK",cfg.lang?"INTRO 3D":"sACTABKA","BIOS",cfg.lang?"ROM CACHE":"Kew ROM"};
 char vs[16][10];uint32_t vc[16];
 snprintf(vs[0],10,"%s",aud_name());vc[0]=cfg.audio?gba_rgb(88,248,190):gba_rgb(140,152,190);
 snprintf(vs[1],10,"%u",(unsigned)VOL_OPTS[cfg.vol_idx%10]);vc[1]=gba_rgb(255,216,80);
 snprintf(vs[2],10,"%s",cfg.night?"ON":"OFF");vc[2]=cfg.night?gba_rgb(176,140,255):gba_rgb(140,152,190);
 snprintf(vs[4],10,"%s",cfg.fps_lim?"ON":"OFF");vc[4]=cfg.fps_lim?gba_rgb(88,248,190):gba_rgb(140,152,190);
 snprintf(vs[4],10,"%s",cfg.lang?"EN":"RU");vc[4]=gba_rgb(142,208,255);
 if(!cfg.fskip)snprintf(vs[5],10,"AUTO");else snprintf(vs[5],10,"%u",(unsigned)(cfg.fskip-1));vc[5]=gba_rgb(88,248,190);
 snprintf(vs[6],10,"%s",pot_name());vc[6]=cfg.potato?gba_rgb(255,216,80):gba_rgb(140,152,190);
 snprintf(vs[7],10,"%s",sc_name());vc[7]=gba_rgb(120,230,255);
 snprintf(vs[8],10,"%s",cfg.pad_rot?"NORM":"AUTO");vc[8]=gba_rgb(188,176,255);
 snprintf(vs[9],10,"%s",cfg.bright?"HIGH":"NORM");vc[9]=cfg.bright?gba_rgb(255,222,110):gba_rgb(140,152,190);
 snprintf(vs[10],10,"%s",TURBO_LBL[cfg.turbo%5]);vc[10]=gba_rgb(255,196,86);
 snprintf(vs[11],10,"%s",cfg.rewind?"ON":"OFF");vc[11]=cfg.rewind?gba_rgb(88,248,190):gba_rgb(140,152,190);
 snprintf(vs[12],10,"%s",cfg.hud?"ON":"OFF");vc[12]=cfg.hud?gba_rgb(88,248,190):gba_rgb(140,152,190);
 snprintf(vs[13],10,"%s",cfg.intro?"ON":"OFF");vc[13]=cfg.intro?gba_rgb(88,248,190):gba_rgb(140,152,190);
 snprintf(vs[14],10,"%s",cfg.bios?"FILE":"HLE");vc[14]=gba_rgb(176,192,240);
 if(!cfg.cache_idx)snprintf(vs[15],10,"%uM*",active_cache_mb());else snprintf(vs[15],10,"%uM",(unsigned)CACHE_OPTS[cfg.cache_idx%12]);vc[15]=gba_rgb(88,248,190);
 int st=sel>5?sel-5:0;for(int i=0;i<7&&st+i<16;++i){int id=st+i;draw_kv(74+i*27,ks[id],vs[id],id==sel,vc[id]);}
 gba_fill(fb,dw,dh,0,296,(int)dw,24,gba_rgb(12,12,22));gba_txc(fb,dw,dh,304,"5:CHANGE   RS:BACK",gba_rgb(152,166,220),1);
 s40_display_present();int k=wait_key();
 if(k==S40_KEYCODE_UP||k==50)sel=sel>0?sel-1:15;else if(k==S40_KEYCODE_DOWN||k==56)sel=(sel+1)&15;
 else if(k==S40_KEYCODE_SOFT_RIGHT||k==42){cfg_apply_luts();cfg_save();var_dirty=1;return;}
 else if(k==53||k==S40_KEYCODE_SELECT||k==S40_KEYCODE_LEFT||k==S40_KEYCODE_RIGHT||k==52||k==54){
  if(sel==0)cfg.audio=(uint8_t)((cfg.audio+1)%3);else if(sel==1)cfg.vol_idx=(uint8_t)((cfg.vol_idx+1)%10);else if(sel==2)cfg.night^=1;else if(sel==3)cfg.fps_lim^=1;
  else if(sel==4)cfg.lang^=1;else if(sel==5)cfg.fskip=(uint8_t)((cfg.fskip+1)%7);else if(sel==6)cfg.potato=(uint8_t)((cfg.potato+1)%3);
  else if(sel==7)cfg.scale=(uint8_t)((cfg.scale+1)&3);else if(sel==8)cfg.pad_rot^=1;else if(sel==9)cfg.bright^=1;
  else if(sel==10)cfg.turbo=(uint8_t)((cfg.turbo+1)%5);else if(sel==11)cfg.rewind^=1;else if(sel==12)cfg.hud^=1;
  else if(sel==13)cfg.intro^=1;else if(sel==14)cfg.bios^=1;else cfg.cache_idx=(uint8_t)((cfg.cache_idx+1)%12);
  cfg_apply_luts();cfg_save();var_dirty=1;}}}
static void pause_menu(void){int sel=0;char msg[24]="";for(;;){gba_rrect(fb,dw,dh,8,34,(int)dw-16,256,gba_rgb(16,16,30),gba_rgb(92,84,200));
 gba_txc(fb,dw,dh,44,cfg.lang?"PAUSE":"pAusA",gba_rgb(80,248,188),1);
 char sb[36];snprintf(sb,36,"RAM:%uM JIT:%02X FPS:%u",free_ram_mb,(unsigned)s40_arm_cpsr_mode(),fps_val);gba_txc(fb,dw,dh,58,sb,gba_rgb(142,158,214),1);
 const char* ks[8]={cfg.lang?"RESUME":"pPOdOlziTv",cfg.lang?"SAVE STATE":"COXPAHiTv",cfg.lang?"LOAD STATE":"sAgPusiTv",cfg.lang?"AUDIO":"sBuK",cfg.lang?"VOLUME":"gPOMK",cfg.lang?"NIGHT":"HOcv",cfg.lang?"SCREEN":"eKPAH",cfg.lang?"MAIN MENU":"B MEHq"};
 char vs[9][10];vs[0][0]=0;vs[1][0]=0;vs[2][0]=0;snprintf(vs[4],10,"%s",aud_name());
 if(!cfg.fskip)snprintf(vs[5],10,"AUTO");else snprintf(vs[5],10,"%u",(unsigned)(cfg.fskip-1));snprintf(vs[6],10,"%s",sc_name());snprintf(vs[7],10,"%s",cfg.fps_lim?"ON":"OFF");vs[8][0]=0;
 for(int i=0;i<8;++i)draw_kv(80+i*24,ks[i],vs[i],i==sel,gba_rgb(88,248,190));
 if(msg[0])gba_txc(fb,dw,dh,274,msg,gba_rgb(255,216,86),1);
 s40_display_present();int k=wait_key();
 if(k==S40_KEYCODE_UP||k==50)sel=sel>0?sel-1:7;else if(k==S40_KEYCODE_DOWN||k==56)sel=(sel+1)&7;
 else if(k==42||k==S40_KEYCODE_SOFT_RIGHT){pause_req=0;break;}
 else if(k==53||k==S40_KEYCODE_SELECT||k==S40_KEYCODE_SOFT_LEFT){
  if(sel==0){pause_req=0;break;}
  else if(sel==1)snprintf(msg,24,"%s",state_io(1)?(cfg.lang?"SAVED":"gOTOBO"):(cfg.lang?"ERROR":"OwibKA"));
  else if(sel==2)snprintf(msg,24,"%s",state_io(0)?(cfg.lang?"LOADED":"gOTOBO"):(cfg.lang?"NO SAVE":"OwibKA"));
  else if(sel==3){cfg.audio=(uint8_t)((cfg.audio+1)%3);snd_init();cfg_save();}
  else if(sel==4){cfg.vol_idx=(uint8_t)((cfg.vol_idx+1)%10);snd_init();cfg_save();}
  else if(sel==5){cfg.night^=1;cfg_apply_luts();cfg_save();}
  else if(sel==6){cfg.scale=(uint8_t)((cfg.scale+1)&3);cfg_apply_luts();cfg_save();}
  else{exit_game=1;pause_req=0;break;}}}
 lim_t0=s40_uptime_ms();lim_n=0;
 if(cfg.scale==0){draw_header();gba_fill(fb,dw,dh,0,vp_y-2,(int)dw,2,gba_rgb(90,74,210));gba_fill(fb,dw,dh,0,vp_y+vp_h,(int)dw,2,gba_rgb(90,74,210));draw_game_hud();}
 else gba_fill(fb,dw,dh,0,0,(int)dw,(int)dh,0xFF000000u);pad_mask=0;}
typedef struct{char path[160];char name[40];unsigned kb;}RomEntry;
static RomEntry roms[24];static unsigned rom_count=0;
static void add_full_rom(const char* full){if(!full||!*full||rom_count>=24u)return;for(unsigned i=0;i<rom_count;++i)if(!strcmp(roms[i].path,full))return;FILE* f=fopen(full,"rb");if(!f)return;fseek(f,0,SEEK_END);long sz=ftell(f);fclose(f);if(sz<1024)return;const char* bn=full;for(const char* p=full;*p;++p)if(*p==47||*p==92)bn=p+1;strncpy(roms[rom_count].path,full,159);strncpy(roms[rom_count].name,bn,39);roms[rom_count].kb=(unsigned)(sz/1024L);++rom_count;}
static void scan_roms(void){static const char* dirs[3]={"C:/predefgallery/gba","C:/gba","D:/gba"};static const char* defs[12]={"game.gba","rom.gba","test.gba","pokemon.gba","emerald.gba","firered.gba","mario.gba","zelda.gba","metroid.gba","sonic.gba","1.gba","2.gba"};rom_count=0;for(unsigned d=0;d<3u;++d)for(unsigned k=0;k<12u;++k){char full[160];snprintf(full,160,"%s/%s",dirs[d],defs[k]);add_full_rom(full);}}
static int rom_menu(void){int sel=0;draw_header();for(;;){gba_rrect(fb,dw,dh,6,42,(int)dw-12,248,gba_rgb(16,16,30),gba_rgb(56,52,108));
 if(!rom_count){gba_txc(fb,dw,dh,100,cfg.lang?"NO GBA ROM FOUND":"CpiCOK puCT",gba_rgb(255,204,102),1);gba_txc(fb,dw,dh,128,"USE BROWSE ROM",gba_rgb(80,248,188),1);gba_txc(fb,dw,dh,150,"OR C:/PREDEFGALLERY/GBA/",gba_rgb(168,182,226),1);}
 else{gba_txc(fb,dw,dh,52,cfg.lang?"SELECT ROM":"BybEPi igPu",gba_rgb(80,248,188),1);int st=sel>5?sel-5:0;
  for(int i=0;i<7&&(unsigned)(st+i)<rom_count;++i){int id=st+i;char sz[10];if(roms[id].kb>=1024u)snprintf(sz,10,"%uM",roms[id].kb/1024u);else snprintf(sz,10,"%uK",roms[id].kb);char nm[22];snprintf(nm,22,"%.20s",roms[id].name);draw_kv(76+i*28,nm,sz,id==sel,gba_rgb(88,248,190));}
  if(rom_status[0])gba_txc(fb,dw,dh,266,rom_status,gba_rgb(255,120,120),1);}
 gba_fill(fb,dw,dh,0,296,(int)dw,24,gba_rgb(12,12,22));gba_txc(fb,dw,dh,304,"5:PLAY     RS:BACK",gba_rgb(152,166,220),1);
 s40_display_present();int k=wait_key();if(k==S40_KEYCODE_SOFT_RIGHT||k==42)return -1;
 if(!rom_count){if(k==53||k==S40_KEYCODE_SELECT)scan_roms();}else{if(k==S40_KEYCODE_UP||k==50)sel=sel>0?sel-1:(int)rom_count-1;else if(k==S40_KEYCODE_DOWN||k==56)sel=(sel+1)%(int)rom_count;else if(k==53||k==S40_KEYCODE_SELECT||k==S40_KEYCODE_SOFT_LEFT)return sel;}}}
static void about_screen(void){draw_header();gba_rrect(fb,dw,dh,8,48,(int)dw-16,236,gba_rgb(16,16,30),gba_rgb(76,68,158));
 gba_txc(fb,dw,dh,68,"GBA-S40  V0.8.1",gba_rgb(80,248,188),1);gba_txc(fb,dw,dh,98,cfg.lang?"AUTHOR:":"ABTOP:",gba_rgb(148,158,210),1);
 gba_txc(fb,dw,dh,116,"dAHil KOlECHiK",gba_rgb(255,255,255),1);gba_txc(fb,dw,dh,148,"CORE: GPSP DYNAREC",gba_rgb(142,196,248),1);
 gba_txc(fb,dw,dh,168,"RUNTIME: S40HOMEBREW",gba_rgb(142,196,248),1);
 {char b[36];snprintf(b,36,"JIT:%02X  RAM:%uM  C:%uM",(unsigned)s40_arm_cpsr_mode(),free_ram_mb,active_cache_mb());gba_txc(fb,dw,dh,198,b,gba_rgb(88,248,190),1);}
 gba_txc(fb,dw,dh,224,cfg_ok?"CONFIG: SAVED OK":"CONFIG: NOT SAVED",cfg_ok?gba_rgb(142,232,192):gba_rgb(255,150,120),1);
 gba_txc(fb,dw,dh,254,"RS: BACK",gba_rgb(152,166,220),1);s40_display_present();wait_key();}
int s40_app_main(void){fb=s40_display_open();if(!fb)s40_error("Display open failed");
 dw=s40_display_width();dh=s40_display_height();if(s40_result)s40_result[4]=3;
 free_ram_mb=probe_ram();cfg_load();retro_set_environment(env_cb);retro_set_video_refresh(video_cb);
 retro_set_audio_sample(audio_cb);retro_set_audio_sample_batch(audio_batch_cb);
 retro_set_input_poll(input_poll_cb);retro_set_input_state(input_state_cb);
 if(cfg.intro)gba_play_intro3d(fb,dw,dh);
 const char* larg=s40_launch_argument();int auto_go=0;rom_count=0;
 if(larg&&larg[0]){add_full_rom(larg);if(rom_count>0)auto_go=1;}else scan_roms();int msel=0;draw_header();
 for(;;){if(auto_go){msel=0;goto launch_now;}
  const char* t[4]={cfg.lang?"PLAY":"igPy",cfg.lang?"SETTINGS":"HACTPOjKi",cfg.lang?"ABOUT":"O pPOgPAMME",cfg.lang?"EXIT":"ByXOd"};
  const char* s[4]={cfg.lang?"LAUNCH GBA ROM":"sApuCK igP","AUDIO FPS SCREEN","CREDITS AND STATS","CLOSE APP"};
  for(int i=0;i<4;++i){int cy=52+i*52,act=(i==msel);gba_rrect(fb,dw,dh,10,cy,(int)dw-20,44,act?gba_rgb(44,38,94):gba_rgb(19,18,34),act?gba_rgb(112,96,240):gba_rgb(48,46,82));
   if(act)gba_fill(fb,dw,dh,12,cy+6,4,32,gba_rgb(72,240,192));
   gba_icon(fb,dw,dh,24,cy+15,i,act?gba_rgb(80,248,188):gba_rgb(120,128,180));
   gba_tx(fb,dw,dh,50,cy+10,t[i],act?gba_rgb(255,255,255):gba_rgb(206,214,242),1);
   gba_tx(fb,dw,dh,50,cy+25,s[i],act?gba_rgb(160,208,242):gba_rgb(106,114,158),1);}
  {char st[40];snprintf(st,40,"JIT:%02X C:%uM AUD:%s",(unsigned)s40_arm_cpsr_mode(),active_cache_mb(),aud_name());gba_rrect(fb,dw,dh,10,264,(int)dw-20,24,gba_rgb(16,16,30),gba_rgb(48,46,82));gba_txc(fb,dw,dh,272,st,gba_rgb(126,220,196),1);}
  gba_fill(fb,dw,dh,0,296,(int)dw,24,gba_rgb(12,12,22));gba_txc(fb,dw,dh,304,"5:OPEN     RS:EXIT",gba_rgb(152,166,220),1);
  s40_display_present();int k=wait_key();
  if(k==S40_KEYCODE_UP||k==50)msel=msel>0?msel-1:3;else if(k==S40_KEYCODE_DOWN||k==56)msel=(msel+1)&3;
  else if(k==42||k==S40_KEYCODE_SOFT_RIGHT)break;
  else if(k==53||k==S40_KEYCODE_SELECT||k==S40_KEYCODE_SOFT_LEFT){
   if(msel==3)break;else if(msel==1){settings_menu();draw_header();}else if(msel==2){about_screen();draw_header();}
   else{launch_now:;int idx=auto_go?0:rom_menu();auto_go=0;if(idx<0){draw_header();continue;}rom_status[0]=0;strncpy(cur_rom,roms[idx].path,159);
    draw_header();gba_rrect(fb,dw,dh,36,130,(int)dw-72,44,gba_rgb(19,18,36),gba_rgb(80,248,188));gba_txc(fb,dw,dh,148,cfg.lang?"LOADING...":"sAgPusKA...",gba_rgb(80,248,188),1);s40_display_present();
    s40_rom_cache_limit_mb=active_cache_mb();retro_init();struct retro_game_info info;memset(&info,0,sizeof(info));info.path=cur_rom;
    if(!retro_load_game(&info)){retro_deinit();snprintf(rom_status,40,"%s",cfg.lang?"LOAD ERROR":"OwibKA");draw_header();continue;}
    rew_init();snd_init();cfg_apply_luts();
    if(cfg.scale==0){draw_header();gba_fill(fb,dw,dh,0,vp_y-2,(int)dw,2,gba_rgb(90,74,210));gba_fill(fb,dw,dh,0,vp_y+vp_h,(int)dw,2,gba_rgb(90,74,210));draw_game_hud();}
    else gba_fill(fb,dw,dh,0,0,(int)dw,(int)dh,0xFF000000u);
    pause_req=0;exit_game=0;ff_on=0;ff_skip_draw=0;pad_mask=0;frames_done=0;fps_cnt=0;emu_cnt=0;fps_val=0;emu_val=0;fps_t0=s40_uptime_ms();lim_t0=fps_t0;lim_n=0;if(s40_result)s40_result[4]=6;
    while(!exit_game){int st=ff_on?TURBO_MUL[cfg.turbo%5]:1;for(int q=0;q<st;++q){ff_skip_draw=(q<st-1);retro_run();++emu_cnt;}ff_skip_draw=0;rew_tick();
     if(cfg.fps_lim&&!ff_on){++lim_n;uint32_t now=s40_uptime_ms(),tgt=lim_t0+(lim_n*1000u)/60u;int32_t rem=(int32_t)(tgt-now);if(rem>0&&rem<100)s40_sleep_ms((uint32_t)rem);else if(rem<=-100){lim_t0=now;lim_n=0;}}
     if(pause_req)pause_menu();if(s40_result)s40_result[5]=frames_done;}
    snd_close();rew_free();retro_unload_game();retro_deinit();draw_header();}}}s40_finish(0);}
