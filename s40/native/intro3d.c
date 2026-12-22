#include <stdint.h>
#include "s40/runtime.h"
static int isin(int a){static const int16_t q[17]={0,25,50,74,98,121,142,162,181,198,213,226,237,245,251,255,256};a&=63;if(a<16)return q[a];if(a<32)return q[32-a];if(a<48)return -q[a-32];return -q[64-a];}
static int icos(int a){return isin(a+16);}
uint32_t gba_rgb(unsigned r,unsigned g,unsigned b){return 0xFF000000u|((r&255u)<<16)|((g&255u)<<8)|(b&255u);}
void gba_px(uint32_t* fb,unsigned dw,unsigned dh,int x,int y,uint32_t c){if(x>=0&&y>=0&&(unsigned)x<dw&&(unsigned)y<dh)fb[(unsigned)y*dw+(unsigned)x]=c;}
void gba_fill(uint32_t* fb,unsigned dw,unsigned dh,int x,int y,int w,int h,uint32_t c){for(int j=0;j<h;++j)for(int i=0;i<w;++i)gba_px(fb,dw,dh,x+i,y+j,c);}
void gba_rrect(uint32_t* fb,unsigned dw,unsigned dh,int x,int y,int w,int h,uint32_t bg,uint32_t bd){
 gba_fill(fb,dw,dh,x+2,y,w-4,h,bg);gba_fill(fb,dw,dh,x,y+2,w,h-4,bg);gba_fill(fb,dw,dh,x+1,y+1,w-2,h-2,bg);
 gba_fill(fb,dw,dh,x+2,y,w-4,1,bd);gba_fill(fb,dw,dh,x+2,y+h-1,w-4,1,bd);
 gba_fill(fb,dw,dh,x,y+2,1,h-4,bd);gba_fill(fb,dw,dh,x+w-1,y+2,1,h-4,bd);
 gba_px(fb,dw,dh,x+1,y+1,bd);gba_px(fb,dw,dh,x+w-2,y+1,bd);gba_px(fb,dw,dh,x+1,y+h-2,bd);gba_px(fb,dw,dh,x+w-2,y+h-2,bd);}
void gba_icon(uint32_t* fb,unsigned dw,unsigned dh,int x,int y,int id,uint32_t c){
 static const uint8_t ic[4][7]={{0x3C,0x7E,0xFF,0xD7,0xFF,0x7E,0x24},{0x18,0x3C,0x66,0xC3,0x66,0x3C,0x18},{0x3C,0x42,0x99,0x81,0x99,0x42,0x3C},{0x18,0x5A,0x99,0x99,0x81,0x42,0x3C}};
 const uint8_t* p=ic[id&3];for(int r=0;r<7;++r)for(int i=0;i<8;++i)if((p[r]>>(7-i))&1u)gba_fill(fb,dw,dh,x+i*2,y+r*2,2,2,c);}
static void ln(uint32_t* fb,unsigned dw,unsigned dh,int x0,int y0,int x1,int y1,uint32_t c){int dx=x1>x0?x1-x0:x0-x1,sx=x0<x1?1:-1,dy=y1>y0?y0-y1:y1-y0,sy=y0<y1?1:-1,er=dx+dy;for(;;){gba_px(fb,dw,dh,x0,y0,c);if(x0==x1&&y0==y1)break;int e2=er*2;if(e2>=dy){er+=dy;x0+=sx;}if(e2<=dx){er+=dx;y0+=sy;}}}
static const uint8_t* gl(unsigned char c){
 static const uint8_t D[10][5]={{0x3E,0x51,0x49,0x45,0x3E},{0,0x42,0x7F,0x40,0},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},{0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{1,0x71,9,5,3},{0x36,0x49,0x49,0x49,0x36},{6,0x49,0x49,0x29,0x1E}};
 static const uint8_t A[26][5]={{0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},{0x7F,9,9,9,1},{0x3E,0x41,0x49,0x49,0x7A},{0x7F,8,8,8,0x7F},{0,0x41,0x7F,0x41,0},{0x20,0x40,0x41,0x3F,1},{0x7F,8,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},{0x7F,2,0x0C,2,0x7F},{0x7F,4,8,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},{0x7F,9,9,9,6},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,9,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{1,1,0x7F,1,1},{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,8,0x14,0x63},{7,8,0x70,8,7},{0x61,0x51,0x49,0x45,0x43}};
 static const uint8_t gb[5]={0x7F,0x49,0x49,0x49,0x31},gg[5]={0x7F,1,1,1,1},gd[5]={0x60,0x3E,0x22,0x3E,0x60},gz[5]={0x63,0x14,0x7F,0x14,0x63},gs[5]={0x22,0x41,0x49,0x49,0x36},gi[5]={0x7F,0x10,8,4,0x7F},gj[5]={0x7C,0x11,0x0A,5,0x7C},gl_[5]={0x40,0x3E,2,2,0x7E},gp[5]={0x7F,1,1,1,0x7F},gu[5]={7,0x48,0x48,0x28,0x1F},gf[5]={0x0E,0x11,0x7F,0x11,0x0E},gc[5]={7,8,8,8,0x7F},gw[5]={0x7F,0x40,0x7E,0x40,0x7F},gy[5]={0x7F,0x48,0x30,0,0x7F},gv[5]={0x7F,0x48,0x48,0x48,0x30},ge[5]={0x22,0x41,0x49,0x49,0x3E},gq[5]={0x7F,8,0x3E,0x41,0x3E},gr[5]={0x46,0x29,0x19,9,0x7F};
 static const uint8_t p1[5]={0,0x36,0x36,0,0},p2[5]={8,8,8,8,8},p3[5]={0,0x60,0x60,0,0},p4[5]={0x20,0x10,8,4,2},p5[5]={0,0,0x7F,0,0},p6[5]={0x14,8,0x3E,8,0x14},p7[5]={0x14,0x7F,0x14,0x7F,0x14},p8[5]={0x40,0x40,0x40,0x40,0x40},p9[5]={8,0x14,0x22,0,0},p0[5]={0,0x22,0x14,8,0},pz[5]={0,0,0,0,0};
 if(c>=48&&c<=57)return D[c-48]; if(c>=65&&c<=90)return A[c-65];
 switch(c){case 98:return gb;case 103:return gg;case 100:return gd;case 122:return gz;case 115:return gs;case 105:return gi;case 106:return gj;case 108:return gl_;case 112:return gp;case 117:return gu;case 102:return gf;case 99:return gc;case 119:return gw;case 121:return gy;case 118:return gv;case 101:return ge;case 113:return gq;case 114:return gr;
  case 58:return p1;case 45:return p2;case 46:return p3;case 47:return p4;case 124:return p5;case 42:return p6;case 35:return p7;case 95:return p8;case 60:return p9;case 62:return p0;default:return pz;}
}
void gba_tx(uint32_t* fb,unsigned dw,unsigned dh,int x,int y,const char* s,uint32_t c,int sc){while(*s){const uint8_t* g=gl((unsigned char)*s++);for(int col=0;col<5;++col)for(int r=0;r<7;++r)if((g[col]>>r)&1u)gba_fill(fb,dw,dh,x+col*sc,y+r*sc,sc,sc,c);x+=6*sc;}}
void gba_txc(uint32_t* fb,unsigned dw,unsigned dh,int y,const char* s,uint32_t c,int sc){int n=0;while(s[n])++n;gba_tx(fb,dw,dh,((int)dw-n*6*sc)/2,y,s,c,sc);}
void gba_chrome(uint32_t* fb,unsigned dw,unsigned dh){
 for(unsigned y=0;y<dh;++y){uint32_t c=(y<34u)?gba_rgb(16u,14u,30u):gba_rgb(9u+(y*11u)/dh,10u+(y*7u)/dh,18u+(y*20u)/dh);uint32_t* r=fb+y*dw;for(unsigned x=0;x<dw;++x)r[x]=c;}
 for(unsigned x=0;x<dw;++x)fb[34u*dw+x]=gba_rgb(110u-(x*90u)/dw,78u+(x*130u)/dw,235u);
 gba_tx(fb,dw,dh,22,13,"GBA-S40",gba_rgb(240,244,255),1);
 gba_tx(fb,dw,dh,68,13,"V0.81",gba_rgb(142,130,224),1);}
static void draw_cube(uint32_t* fb,unsigned dw,unsigned dh,int cx,int cy,int ay,int ax,int s,int cz){
 static const uint8_t E[12][2]={{0,1},{1,3},{3,2},{2,0},{4,5},{5,7},{7,6},{6,4},{0,4},{1,5},{2,6},{3,7}};
 int px[8],py[8],sy=isin(ay),cy0=icos(ay),sx=isin(ax),cx0=icos(ax);
 for(int i=0;i<8;++i){int vx=(i&1)?s:-s,vy=(i&2)?s:-s,vz=(i&4)?s:-s;int x1=(vx*cy0+vz*sy)>>8,z1=(vz*cy0-vx*sy)>>8,y2=(vy*cx0-z1*sx)>>8,z2=(vy*sx+z1*cx0)>>8,zp=z2+cz;if(zp<40)zp=40;px[i]=cx+(x1*210)/zp;py[i]=cy+(y2*210)/zp;}
 uint32_t cl=gba_rgb(66,54,132); for(int e=0;e<12;++e)ln(fb,dw,dh,px[E[e][0]],py[E[e][0]],px[E[e][1]],py[E[e][1]],cl);}
static void draw_logo3d(uint32_t* fb,unsigned dw,unsigned dh,int cx,int cy,int ay,int ax,int cz,unsigned t){
 static const char lg[]="GBA-S40"; int sy=isin(ay),cy0=icos(ay),sx=isin(ax),cx0=icos(ax),l0=(cy0>=0)?-2:3,l1=(cy0>=0)?4:-3,ls=(cy0>=0)?1:-1;
 for(int ly=l0;ly!=l1;ly+=ls){int vz=ly*5;unsigned sh=(unsigned)(ly+2);
  for(int ch=0;ch<7;++ch){const uint8_t* g=gl((unsigned char)lg[ch]);for(int col=0;col<5;++col)for(int row=0;row<7;++row){if(!((g[col]>>row)&1u))continue;
   int vx=(ch*6+col-20)*5,vy=(row-3)*6,x1=(vx*cy0+vz*sy)>>8,z1=(vz*cy0-vx*sy)>>8,y2=(vy*cx0-z1*sx)>>8,z2=(vy*sx+z1*cx0)>>8,zp=z2+cz;if(zp<40)continue;
   int p0=cx+(x1*210)/zp,p1=cy+(y2*210)/zp,bs=(210*4)/zp;if(bs<2)bs=2;if(bs>7)bs=7;
   uint32_t cl=(ly==3)?gba_rgb(132u+((unsigned)(ch*20+t*6)&95u),235u,255u):gba_rgb(38u+sh*18u,22u+sh*16u,78u+sh*30u);
   if(ly==3&&(((ch*6+col+(int)(t>>1))&15)==0))cl=gba_rgb(255,255,255); gba_fill(fb,dw,dh,p0-bs/2,p1-bs/2,bs,bs,cl);}}}}
void gba_play_intro3d(uint32_t* fb,unsigned dw,unsigned dh){
 int stx[28],sty[28],stz[28]; unsigned sd=7919u;
 for(int i=0;i<28;++i){sd=sd*1103515245u+12345u;stx[i]=(int)((sd>>16)&255u)-128;sd=sd*1103515245u+12345u;sty[i]=(int)((sd>>16)&255u)-128;stz[i]=40+(i*13)%220;}
 uint32_t t0=s40_uptime_ms(); unsigned f=0;
 for(;;){uint32_t el=s40_uptime_ms()-t0;if(el>4200u)break;
  s40_pump();s40_event ev;int sk=0;while(s40_poll_event(&ev)){if(ev.type==S40_KEY_DOWN){sk=1;break;}}if(sk)break;
  for(unsigned y=0;y<dh;++y){uint32_t c=gba_rgb(9u+(y*12u)/dh,9u+(y*8u)/dh,20u+(y*26u)/dh);uint32_t* r=fb+y*dw;for(unsigned x=0;x<dw;++x)r[x]=c;}
  for(int i=0;i<28;++i){stz[i]-=3;if(stz[i]<24)stz[i]=240;int sx=(int)dw/2+(stx[i]*120)/stz[i],sy=(int)dh/2+(sty[i]*120)/stz[i];unsigned br=(unsigned)(240-stz[i]);gba_fill(fb,dw,dh,sx,sy,br>140?2:1,br>140?2:1,gba_rgb(br/2,br*3/4,br));}
  draw_cube(fb,dw,dh,(int)dw/2,(int)dh/2-18,(int)f,(int)(f/2)+8,62,250);
  int cz=el<1000u?(600-(int)(el*360u/1000u)):(240+isin((int)f)/12);
  int ay=el<1000u?((int)((1000u-el)/32u)):(isin((int)f)/18);
  draw_logo3d(fb,dw,dh,(int)dw/2,(int)dh/2-18,ay,isin((int)f)/32,cz,f);
  gba_fill(fb,dw,dh,44,(int)dh-86,(int)dw-88,1,gba_rgb(80,240,185));
  gba_txc(fb,dw,dh,(int)dh-76,"DANIL KOLESNIK",gba_rgb(235,244,255),1);
  gba_txc(fb,dw,dh,(int)dh-60,"GPSP / S40HOMEBREW",gba_rgb(138,176,225),1);
  s40_display_present();++f;s40_sleep_ms(20u);}}
