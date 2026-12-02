/* Native DOS text (default) or CGA/Hercules/EGA/VGA (LW_GUI), 8088. */
#include <dos.h>
#include <conio.h>
#include <malloc.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <stddef.h>
#include <fcntl.h>
#include <sys/stat.h>
#ifndef __WATCOMC__
#include <unistd.h>
#ifndef O_BINARY
#define O_BINARY 0
#endif
#ifndef S_IREAD
#define S_IREAD 0400
#define S_IWRITE 0200
#endif
extern FILE *fdopen(int,const char*);
#endif
#include "../SHARED/LLWEB.H"
#include "WEBNET.H"
#ifdef LW_GUI
#define URLROW 0
#define APPNAME "LLDWEBG"
#define PROMPT_STYLE 0
#else
#define URLROW 0
#define APPNAME "LLDWEB"
#define PROMPT_STYLE 4
#endif
#define BODY_Y 24U
#define BODY_END ((screenrows-2U)*8U)
#define VROWS ((int)((BODY_END-BODY_Y)/pitch))
#define NOFOCUS (~0UL)
#define CGA 0
#define HERC 1
#define EGA 2
#define VGA 3
#define VBE 4
#define VBE400 5
#define FAR __far
#define FA(p) ((void FAR *)(p))
#include "WEBSTORE.H"
static WS page,urls,raw,spans;
static unsigned long rows,links,top;
static int mouse,oldmode,adapter=CGA;
static int painted;
static unsigned long painted_top,focus=NOFOCUS,painted_focus=NOFOCUS;
static char painted_status[81];
static unsigned screenrows=25,screenheight=200,xmargin=0,pitch=8;
static unsigned textrows=25,oldrows=25;
static int textmono=0,textmda=0,monoplain=0;
static unsigned focuscol,painted_col;
static unsigned char savedchar;
static unsigned long download_ms,format_ms,draw_ms;
static unsigned long elapsed(clock_t start){clock_t d=clock()-start;return d<0?0:(unsigned long)d/CLOCKS_PER_SEC*1000UL+((unsigned long)d%CLOCKS_PER_SEC)*1000UL/CLOCKS_PER_SEC;}
/* Separate browser settings; LL.INI networking is never changed. */
static unsigned spacing=0,linkcolour=1,headcolour=4,formcolour=2,theme=0;
static unsigned cursize=1,speed=1,cachemode=0,netlog=0;
static const char *cachenames[]={"RAM first / disk fallback","RAM only","Disk only"};
static const char *speednames[]={"Slow","Normal","Fast"};
#define PREF_FILE APPNAME ".INI"
static const char *spacename[]={"Auto","Compact (8 px)","Normal (10 px)","Loose (12 px)"};
static const char *colourname[]={"Black","Blue","Green","Cyan","Red","Magenta","Brown","Light grey","Dark grey","Light blue","Light green","Light cyan","Light red","Light magenta","Yellow","White"};
static void applyprefs(void){
#ifndef LW_GUI
pitch=8;
#else
pitch=spacing==1?8:spacing==2?10:spacing==3?12:(adapter>=EGA?10:8);
#endif
}
static void readprefs(void){FILE*f=fopen(PREF_FILE,"rt");unsigned a,b,c,d,e,g,h,i,j;char ver[8];if(!f)return;if(fscanf(f,"%7s %u %u %u %u %u",ver,&a,&b,&c,&d,&e)==6&&(!strcmp(ver,"LW06")||!strcmp(ver,"LW07"))&&a<4&&b<16&&c<16&&d<16&&e<2){spacing=a;linkcolour=b;headcolour=c;formcolour=d;theme=e;if(!strcmp(ver,"LW07")&&fscanf(f,"%u %u %u %u",&g,&h,&i,&j)==4&&g<2&&h<3&&i<3&&j<2){cursize=g;speed=h;cachemode=i;netlog=j;}}fclose(f);}
static int saveprefs(void){FILE*f=fopen(PREF_FILE,"wt");int ok;if(!f)return 0;ok=fprintf(f,"LW07 %u %u %u %u %u %u %u %u %u\n",spacing,linkcolour,headcolour,formcolour,theme,cursize,speed,cachemode,netlog)>0;if(fclose(f))ok=0;return ok;}

static int mx=320,my=100,cursor=0,busy=0;
static int modal,drawshape,drawsize;
static unsigned long hoverrow=NOFOCUS;
static LWRow hoverdata;
static int remx,remy;
#ifdef LW_GUI
static unsigned long biosfont(void);
#pragma aux biosfont = "push bp" "push es" "xor ax,ax" "mov es,ax" "xor bp,bp" "mov ax,1130h" "mov bh,3" "int 10h" "mov ax,bp" "mov dx,es" "pop es" "pop bp" value [dx ax] modify [ax bx cx dx];
#endif
static unsigned char FAR *video;
#ifdef LW_GUI
static unsigned char FAR *font;
#endif
static char address[LW_URL],status[81],back[LW_URL],forward[LW_URL];
static void mode(int m){union REGS r;r.h.ah=0;r.h.al=(unsigned char)m;int86(0x10,&r,&r);}
static unsigned querymode(void){union REGS r;r.h.ah=15;int86(0x10,&r,&r);return r.h.al&127;}
static void mousecall(unsigned a,union REGS*r){r->x.ax=a;int86(0x33,r,r);}
/* HGC four-bank, CGA two-bank, EGA/VGA planar (all planes same bits). */
#ifdef LW_GUI
static unsigned voff(unsigned x,unsigned y){if(adapter==HERC)return (y&3)*8192U+(y>>2)*90U+x+xmargin;if(adapter==CGA)return (y&1)*8192U+(y>>1)*80U+x;return y*80U+x;}
#endif
#ifdef LW_GUI
#define GUI_PAPER 32
/* Standard BIOS 16-colour palette. No palette programming or framebuffer.
 * Bits in a span select the background (1) or foreground (0). Plane groups
 * share bytes, so ordinary black-on-white text is a single far copy. */
/* VBE experimental packed 8-bit mode. Logical offsets remain in 8-pixel
 * units; translate to BIOS pitch only here. One small scan buffer, not a
 * framebuffer. Only accept a single readable/writable window <=64 KiB.
 * BIOS bank numbers are in granularity units, NOT necessarily 64 KiB. */
#ifdef LW_VBE
static unsigned vbstride,vbseg,vbwin,vbgran,vbwhich;
static unsigned long vbbase=~0UL,vbsize;
static int vbfault;
static unsigned char vbscan[640];
static int packed(void){return adapter==VBE||adapter==VBE400;}
static unsigned vbword(const unsigned char *p){return p[0]|((unsigned)p[1]<<8);}
static int vbinfo(const unsigned char *m,unsigned height){unsigned attr=vbword(m),a=m[2],b=m[3];if((attr&0x19)!=0x19||(attr&0x60)||vbword(m+18)!=640||vbword(m+20)!=height||m[24]!=1||m[25]!=8||m[27]!=4)return 0;vbgran=vbword(m+4);vbwin=vbword(m+6);vbstride=vbword(m+16);if(!vbgran||vbwin>64||vbwin<vbgran||vbwin%vbgran||vbstride<640)return 0;vbwhich=(a&7)==7?0:(b&7)==7?1:2;if(vbwhich>1)return 0;vbseg=vbword(m+8+2*vbwhich);if(vbseg<0xa000||vbseg>0xb000||(unsigned long)vbseg*16UL+(unsigned long)vbwin*1024UL>0xc0000UL)return 0;vbsize=(unsigned long)vbwin*1024UL;vbbase=~0UL;vbfault=0;return 1;}
static int vbbank(unsigned long pos){union REGS r;unsigned long base;if(vbfault)return 0;if(vbbase!=~0UL&&pos>=vbbase&&pos-vbbase<vbsize)return 1;base=pos/vbsize*vbsize;r.x.ax=0x4f05;r.x.bx=vbwhich;r.x.dx=(unsigned)(base/1024UL/vbgran);int86(0x10,&r,&r);if(r.x.ax!=0x004f){vbfault=1;return 0;}vbbase=base;return 1;}
static int vbtransfer(unsigned long pos,unsigned char *buf,unsigned n,int write){unsigned k,off;unsigned long avail;while(n){if(!vbbank(pos))return 0;off=(unsigned)(pos-vbbase);avail=vbsize-(pos-vbbase);k=avail<n?(unsigned)avail:n;
#ifdef __WATCOMC__
if(write)_fmemcpy(video+off,FA(buf),k);else _fmemcpy(FA(buf),video+off,k);
#else
/* Host tests use a flat representation of the banked aperture. */
if(write)_fmemcpy(video+pos,FA(buf),k);else _fmemcpy(FA(buf),video+pos,k);
#endif
pos+=k;buf+=k;n-=k;}return 1;}
static unsigned long vbpos(unsigned off){return (unsigned long)(off/80U)*vbstride+(off%80U)*8U;}
static void vbspan(unsigned off,const unsigned char *bits,unsigned n,unsigned fg,unsigned bg){unsigned i,j,k=0;for(i=0;i<n;i++)for(j=0;j<8;j++)vbscan[k++]=(unsigned char)((bits[i]&(128U>>j))?bg:fg);vbtransfer(vbpos(off),vbscan,k,1);}
static void vbsolid(unsigned off,unsigned n,unsigned c){memset(vbscan,c,n*8U);vbtransfer(vbpos(off),vbscan,n*8U,1);}
static int vbmode(void){
#ifdef __WATCOMC__
union REGS r;struct SREGS sr;static unsigned char mi[256];unsigned want=adapter==VBE400?0x100:0x101;memset(mi,0,sizeof mi);memset(&r,0,sizeof r);segread(&sr);sr.es=FP_SEG((void FAR*)mi);r.x.di=FP_OFF((void FAR*)mi);r.x.ax=0x4f01;r.x.cx=want;int86x(0x10,&r,&r,&sr);if(r.x.ax!=0x004f||!vbinfo(mi,adapter==VBE400?400:480))return 0;r.x.ax=0x4f02;r.x.bx=want;int86(0x10,&r,&r);if(r.x.ax!=0x004f)return 0;video=(unsigned char FAR*)MK_FP(vbseg,0);screenheight=adapter==VBE400?400:480;screenrows=screenheight/8;/* Standard 16 RGB colours in first DAC slots. */{unsigned i;static const unsigned char pal[48]={0,0,0,0,0,42,0,42,0,0,42,42,42,0,0,42,0,42,42,21,0,42,42,42,21,21,21,21,21,63,21,63,21,21,63,63,63,21,21,63,21,63,63,63,21,63,63,63};outp(0x3c8,0);for(i=0;i<48;i++)outp(0x3c9,pal[i]);}return vbbank(0);
#else
return 0;
#endif
}
#endif
static int colour(void){return adapter>=EGA;}
static void planes(unsigned mask){outp(0x3c4,2);outp(0x3c5,mask);}
static void gc(unsigned index,unsigned value){outp(0x3ce,index);outp(0x3cf,value);}
static void colourspan(unsigned off,const unsigned char *bits,unsigned n,unsigned fg,unsigned bg){
 unsigned mask,i;unsigned char inv[80];
#ifdef LW_VBE
 if(packed()){vbspan(off,bits,n,fg,bg);return;}
#endif
 if(!colour()){_fmemcpy(video+off,FA(bits),n);return;}
 if(fg==0&&bg==15){_fmemcpy(video+off,FA(bits),n);return;}
 mask=fg&bg;if(mask){planes(mask);_fmemset(video+off,255,n);}
 mask=15&~(fg|bg);if(mask){planes(mask);_fmemset(video+off,0,n);}
 mask=bg&~fg;if(mask){planes(mask);_fmemcpy(video+off,FA(bits),n);}
 mask=fg&~bg;if(mask){for(i=0;i<n;i++)inv[i]=(unsigned char)~bits[i];planes(mask);_fmemcpy(video+off,FA(inv),n);}
 planes(15);
}
static void solidspan(unsigned off,unsigned n,unsigned c){
#ifdef LW_VBE
 if(packed()){vbsolid(off,n,c);return;}
#endif
 if(c==0||c==15){_fmemset(video+off,c?255:0,n);return;}
 planes(c);_fmemset(video+off,255,n);planes(15&~c);_fmemset(video+off,0,n);planes(15);
}
static void textcol(unsigned style,unsigned *fg,unsigned *bg){
 if(style&GUI_PAPER){*fg=0;*bg=15;}else if(style&4){*fg=0;*bg=7;}else{*fg=15;*bg=1;}
}
#endif
static int getrow(unsigned long,LWRow*);
/* Cache the hit-test for the current logical row, avoiding repeated disk I/O
 * on pointer movement. The actual pixel coordinate is the click hotspot. */
static int linkhit(int x,int y){unsigned long n;unsigned c;if(modal||busy||x<8||x>=632||y<(int)BODY_Y||y>=(int)(BODY_Y+(unsigned)VROWS*pitch))return 0;n=top+(unsigned)(y-BODY_Y)/pitch;if(n!=hoverrow){hoverrow=n;if(!getrow(n,&hoverdata))hoverdata.text[0]=0;}c=(unsigned)x/8-1;return c<strlen(hoverdata.text)&&lw_at(&hoverdata,c).link!=0;}
#ifdef LW_GUI
static unsigned maskrow(unsigned shape,unsigned i,unsigned size){static const unsigned arrows[16]={0x8000,0xc000,0xe000,0xf000,0xf800,0xfc00,0xfe00,0xff00,0xff80,0xf800,0xdc00,0x8e00,0x0600,0x0300,0x0300,0};static const unsigned hands[16]={0x3000,0x4800,0x4800,0x4800,0x4f00,0x4880,0x4fb0,0xc888,0x8888,0x8808,0x4008,0x2008,0x1008,0x1008,0x1ff8,0};static const unsigned glasses[16]={0x7ffe,0x4002,0x2004,0x1008,0x0810,0x0420,0x0240,0x0180,0x0180,0x0240,0x0420,0x0810,0x1008,0x2004,0x4002,0x7ffe};static const unsigned char small[3][8]={{128,192,224,240,248,224,144,16},{0x30,0x48,0x4e,0xca,0x8a,0x44,0x24,0x3c},{0x7e,0x42,0x24,0x18,0x18,0x24,0x42,0x7e}};if(size==8)return (unsigned)small[shape][i]<<8;return shape==2?glasses[i]:shape==1?hands[i]:arrows[i];}
#endif
static void cursorflip(void){
#ifndef LW_GUI
unsigned off=((unsigned)my/8*80+(unsigned)mx/8)*2+1;if(monoplain){if(cursor)video[off-1]=savedchar;else{savedchar=video[off-1];video[off-1]=drawshape==1?16:drawshape==2?15:254;}}else video[off]^=0x77;
#else
unsigned i,j,x=(unsigned)mx/8,y=(unsigned)my,shift=(unsigned)mx&7,off;unsigned long bits;unsigned char b;
#ifdef LW_GUI
#ifdef LW_VBE
if(packed()){unsigned k,n;unsigned char scan[16];for(i=0;i<(unsigned)drawsize&&y+i<screenrows*8;i++){unsigned m=maskrow(drawshape,i,drawsize);n=640U-(unsigned)mx;if(n>(unsigned)drawsize)n=drawsize;if(!vbtransfer((unsigned long)(y+i)*vbstride+(unsigned)mx,scan,n,0))return;for(k=0;k<n;k++)if(m&(0x8000U>>k))scan[k]^=15;vbtransfer((unsigned long)(y+i)*vbstride+(unsigned)mx,scan,n,1);}return;}
#endif
if(colour())gc(3,0x18);
#endif
for(i=0;i<(unsigned)drawsize&&y+i<screenrows*8;i++){bits=((unsigned long)maskrow(drawshape,i,drawsize)<<8)>>shift;for(j=0;j<3&&x+j<80;j++){b=(unsigned char)(bits>>(16-8*j));if(!b)continue;off=voff(x+j,y+i);
#ifdef LW_GUI
if(colour()){
#ifdef __WATCOMC__
volatile unsigned char FAR *v=video;unsigned char dummy=v[off];(void)dummy;v[off]=b;
#else
/* Host stub lacks graphics-controller latches; simulate one plane. */
video[off]^=b;
#endif
continue;}
#endif
video[off]^=b;}}
#ifdef LW_GUI
if(colour())gc(3,0);
#endif
#endif
}
static void mousehide(void){if(cursor){cursorflip();cursor=0;}}
static void mouseshow(void){if(mouse&&!cursor){drawshape=busy?2:linkhit(mx,my)?1:0;drawsize=cursize?16:8;cursorflip();cursor=1;}}
static int moveaxis(int value,int delta,int *rem,int max){long d=(long)delta*(speed==2?4:speed==1?2:1)+*rem,n=(long)value+d/2;*rem=(int)(d%2);if(n<0){n=0;*rem=0;}if(n>max){n=max;*rem=0;}return (int)n;}
static void mousemove(union REGS*r){int nx,ny;mousecall(11,r);nx=moveaxis(mx,(int)(short)r->x.cx,&remx,639);ny=moveaxis(my,(int)(short)r->x.dx,&remy,(int)(screenrows*8)-1);if(nx!=mx||ny!=my){
#ifndef LW_GUI
if(nx/8==mx/8&&ny/8==my/8){mx=nx;my=ny;return;}
#endif
mousehide();mx=nx;my=ny;mouseshow();}}
#ifdef LW_GUI
static int herc_detect(void){unsigned i;int a=inp(0x3ba)&128;for(i=0;i<65535U;i++)if((inp(0x3ba)&128)!=a)return 1;return 0;}
static void herc_mode(void){static unsigned char regs[]={0x35,0x2d,0x2e,7,0x5b,2,0x57,0x57,2,3,0,0,0,0,0,0};unsigned i;outp(0x3b8,0);outp(0x3bf,1);for(i=0;i<16;i++){outp(0x3b4,i);outp(0x3b5,regs[i]);}outp(0x3b8,0x0a);}
#endif
static void scanlines(unsigned n){union REGS r;r.x.ax=0x1200+(n==350?1:2);r.x.bx=0x0030;int86(0x10,&r,&r);}
static int isvga(void){union REGS r;r.x.ax=0x1a00;int86(0x10,&r,&r);return r.h.al==0x1a;}
#ifdef LW_GUI
/* VGA display combination first; EGA configuration call second. Only
 * probe Hercules sync when BIOS reports an active monochrome adapter. */
static int autodetect(void){union REGS r;memset(&r,0,sizeof r);r.x.ax=0x1a00;int86(0x10,&r,&r);if(r.h.al==0x1a){unsigned a=r.x.bx&255;if(a==7||a==8)return VGA;if(a==4||a==5)return EGA;if(a==2||a==10||a==11||a==12)return CGA;if(a==1)return herc_detect()?HERC:-1;}memset(&r,0,sizeof r);r.x.ax=0x1200;r.x.bx=0xff10;int86(0x10,&r,&r);if((r.x.bx&255)<=3&&(r.x.bx>>8)<=1)return EGA;if(oldmode==7)return herc_detect()?HERC:-1;return CGA;}
#endif
static void textfont(unsigned fn){union REGS r;r.x.ax=fn;r.x.bx=0;int86(0x10,&r,&r);}
static unsigned biosrows(void){unsigned char FAR *p=(unsigned char FAR*)MK_FP(0x40,0x84);unsigned n=*p+1;return n>=25&&n<=60?n:25;}
static void restore(void){mousehide();
#ifdef LW_GUI
if(adapter==HERC){outp(0x3b8,0);outp(0x3bf,0);}
#endif
if((oldmode==3||oldmode==7)&&isvga())scanlines(oldrows==43?350:400);mode(oldmode);if((oldmode==3||oldmode==7)&&oldrows>25){textfont(oldrows==28?0x1111:0x1112);}}
#ifndef LW_GUI
static int textmode_init(void){union REGS r;unsigned char FAR *mv;textmda=textmono&&oldmode==7;if(isvga())scanlines(textrows==43?350:400);mode(textmda?7:3);if(querymode()!=(textmda?7:3)){mode(oldmode);return 0;}if(textrows>25)textfont(textrows==28?0x1111:0x1112);screenrows=textrows>25?biosrows():25;if(screenrows!=textrows){restore();return 0;}video=(unsigned char FAR*)MK_FP(textmda?0xb000:0xb800,0);r.x.ax=0x0100;r.x.cx=0x2000;int86(0x10,&r,&r);mv=(unsigned char FAR*)_dos_getvect(0x33);if(mv&&*mv!=0xcf){mousecall(0,&r);mouse=r.x.ax!=0;mousecall(2,&r);}mx=320;my=screenrows*4;return 1;}
static unsigned textattr(unsigned style){if(monoplain)return 0x07;if(textmono)return style&4?0x70:style&LW_LINK?(textmda?(style&LW_BOLD?0x09:0x01):0x0f):style&LW_BOLD?0x0f:0x07;if(style&4)return 0x1f;return style&LW_LINK?0x09:style&LW_BOLD?0x0f:0x07;}
#endif
#ifdef LW_GUI
static int graphics(void){union REGS r;unsigned long a;unsigned i;unsigned char want;unsigned char FAR *mv;font=(unsigned char FAR*)MK_FP(0xf000,0xfa6e);a=biosfont();if(a>>16)font=(unsigned char FAR*)MK_FP((unsigned)(a>>16),(unsigned)a);if(adapter==HERC){if(oldmode!=7||!herc_detect())return 0;screenheight=348;screenrows=43;xmargin=5;video=(unsigned char FAR*)MK_FP(0xb000,0);herc_mode();for(i=0;i<32768U;i++)video[i]=0;}
#ifdef LW_VBE
else if(packed()){if(!vbmode()){mode(oldmode);return 0;}}
#endif
else{want=adapter==VGA?0x12:adapter==EGA?0x10:6;mode(want);if(querymode()!=want){mode(oldmode);return 0;}video=(unsigned char FAR*)MK_FP(adapter==CGA?0xb800:0xa000,0);if(adapter!=CGA){screenheight=adapter==VGA?480:350;screenrows=screenheight/8;a=biosfont();if(a>>16)font=(unsigned char FAR*)MK_FP((unsigned)(a>>16),(unsigned)a);}}
/* Software cell cursor; driver supplies relative mickeys/buttons only.
 * For Hercules reset while temporarily in mode 7, before enabling graphics. */
if(adapter!=HERC){mv=(unsigned char FAR*)_dos_getvect(0x33);if(mv&&*mv!=0xcf){mousecall(0,&r);mouse=r.x.ax!=0;}}if(adapter==EGA||adapter==VGA){/* all planes, write mode zero, full bit mask */outp(0x3c4,2);outp(0x3c5,15);outp(0x3ce,0);outp(0x3cf,0);outp(0x3ce,1);outp(0x3cf,0);outp(0x3ce,3);outp(0x3cf,0);outp(0x3ce,4);outp(0x3cf,0);outp(0x3ce,5);outp(0x3cf,0);outp(0x3ce,8);outp(0x3cf,255);}
#ifdef LW_VBE
if(packed())vbbase=~0UL;
#endif
mx=320;my=(int)(screenrows*4);return 1;}
#endif
static void glyph(unsigned x,unsigned y,unsigned char c,unsigned style){
#ifndef LW_GUI
unsigned off;if(x>=80||y>=screenrows)return;off=(y*80+x)*2;video[off]=c;video[off+1]=(unsigned char)textattr(style);
#else
unsigned i,yy;unsigned char bits;if(x>=80||y>=screenrows)return;if(c<32||c>126)c='?';for(i=0;i<8;i++){yy=y*8+i;bits=font[c*8+i];if(style&LW_BOLD)bits|=bits>>1;if(style&LW_LINK&&i==7)bits=255;
#ifdef LW_GUI
if(colour()){unsigned fg,bg;textcol(style,&fg,&bg);bits=(unsigned char)~bits;colourspan(voff(x,yy),&bits,1,fg,bg);continue;}
#endif
if(style&4)bits=~bits;video[voff(x,yy)]=bits;}
#endif
}
static void text(unsigned x,unsigned y,const char*s,unsigned style){
#ifdef LW_GUI
unsigned i,j,n,fg,bg;unsigned char scan[80],c,b;if(x>=80||y>=screenrows)return;n=(unsigned)strlen(s);if(n>80-x)n=80-x;if(!n)return;if(colour())textcol(style,&fg,&bg);for(i=0;i<8;i++){for(j=0;j<n;j++){c=(unsigned char)s[j];if(c<32||c>126)c='?';b=font[c*8U+i];if(style&LW_BOLD)b|=b>>1;if((style&LW_LINK)&&i==7)b=255;scan[j]=(colour()||(style&4))?(unsigned char)~b:b;}if(colour())colourspan(voff(x,y*8+i),scan,n,fg,bg);else _fmemcpy(video+voff(x,y*8+i),FA(scan),n);}
#else
while(*s&&x<80)glyph(x++,y,(unsigned char)*s++,style);
#endif
}
static void clearline(unsigned y,unsigned style){
#ifndef LW_GUI
unsigned x;for(x=0;x<80;x++)glyph(x,y,' ',style);
#else
unsigned i,off;unsigned char b=(style&4)?255:0;for(i=0;i<8;i++){off=voff(0,y*8+i);
#ifdef LW_GUI
if(colour()){unsigned fg,bg;textcol(style,&fg,&bg);solidspan(off,80,bg);continue;}
#endif
_fmemset(video+off,b,80);}
#endif
}
#ifdef LW_GUI
/* 16-pixel high native bitmap controls. Same byte-aligned drawing on
 * CGA/HGC/EGA/VGA, no GUI toolkit, extra framebuffer or per-page surfaces. */
static void button(unsigned x,unsigned w,const char *label,unsigned mnemonic){unsigned i,j,k,base;unsigned char b,scan[10];for(i=0;i<16;i++){base=voff(x,8+i);for(j=0;j<w;j++){b=(i==0||i==15)?0:255;if(j==0)b&=127;if(j==w-1)b&=254;scan[j]=b;}colourspan(base,scan,w,8,7);}
 k=(w-(unsigned)strlen(label))/2;for(i=0;i<8;i++){for(j=0;label[j];j++)scan[j]=(unsigned char)~font[(unsigned char)label[j]*8U+i];if(i==7)scan[mnemonic]=0;colourspan(voff(x+k,12+i),scan,j,0,7);}}
static void chrome(void){clearline(1,4);clearline(2,4);button(0,8,"Back",0);button(9,8,"Next",0);button(18,8,"Open",0);button(27,9,"Reload",0);button(37,9,"Search",0);button(47,8,"Setup",3);button(56,8,"Quit",0);/* font is vertically centred at y=12, matching buttons */
{unsigned i,j;unsigned char scan[10];const char *v="LLDWEB b11";for(i=0;i<8;i++){for(j=0;v[j];j++)scan[j]=(unsigned char)~font[(unsigned char)v[j]*8U+i];colourspan(voff(65,12+i),scan,j,0,7);}}}
/* Pixel-granularity track with bitmap arrows and solid proportional thumb. */
static unsigned thumbstart,thumbsize;
static void scrollbar(void){unsigned i,t=BODY_END-BODY_Y-16U,y,prevstart=thumbstart,prevsize=thumbsize;unsigned long max=rows>(unsigned)VROWS?rows-(unsigned)VROWS:0;static const unsigned char up[8]={0xff,0xe7,0xc3,0x81,0xff,0xff,0xff,0xff};unsigned char bits;int full=!painted;
thumbsize=max?(unsigned)((unsigned long)t*(unsigned)VROWS/rows):t;if(thumbsize<8)thumbsize=8;if(thumbsize>t)thumbsize=t;thumbstart=max?(unsigned)(top*(t-thumbsize)/max):0;
if(!full&&prevstart==thumbstart&&prevsize==thumbsize)return;
if(full)for(i=0;i<8;i++){bits=up[i];colourspan(voff(79,BODY_Y+i),&bits,1,0,7);bits=up[7-i];colourspan(voff(79,BODY_END-8+i),&bits,1,0,7);}
/* Only repaint scanlines whose membership in the thumb has changed. */
#define THUMB(i) ((i)>=thumbstart&&(i)-thumbstart<thumbsize)
#define TRACK_CHANGED(i) (full||(THUMB(i)!=((i)>=prevstart&&(i)-prevstart<prevsize)))
#ifdef LW_VBE
if(packed()){for(i=0;i<t;i++)if(TRACK_CHANGED(i)){bits=THUMB(i)?0x81:0xff;colourspan(voff(79,BODY_Y+8+i),&bits,1,8,7);}return;}
#endif
if(colour()){planes(7);for(i=0;i<t;i++)if(TRACK_CHANGED(i)){y=BODY_Y+8+i;video[voff(79,y)]=THUMB(i)?0x81:0xff;}planes(8);for(i=0;i<t;i++)if(TRACK_CHANGED(i)){y=BODY_Y+8+i;video[voff(79,y)]=THUMB(i)?0xff:0x00;}planes(15);}else for(i=0;i<t;i++)if(TRACK_CHANGED(i))video[voff(79,BODY_Y+8+i)]=THUMB(i)?0x81:0xff;
#undef THUMB
#undef TRACK_CHANGED
}

#endif
static void addressbar(void){
#ifdef LW_GUI
clearline(URLROW,0);text(0,URLROW,"URL: ",0);text(5,URLROW,address,0);
#else
clearline(URLROW,4);text(0,URLROW,"URL: ",4);text(5,URLROW,address,4);
#endif
}
static void release(void){painted=0;focus=painted_focus=hoverrow=NOFOCUS;focuscol=painted_col=0;rows=links=top=0;ws_close(&page);ws_close(&urls);ws_close(&raw);ws_close(&spans);}
#define ROWHEAD ((unsigned)offsetof(LWRow,spans))
static int emit(void*ctx,const LWRow*r){LWRow h;(void)ctx;memcpy(&h,r,ROWHEAD);h.spanoff=spans.size;if(h.count>1){if(!ws_append(&spans,(const char*)r->spans,h.count*sizeof(LWSpan)))return 0;}else h.count=0;if(!ws_append(&page,(const char*)&h,ROWHEAD))return 0;rows++;return 1;}
static int storefail;
static unsigned long addlink(void*ctx,const char*s){unsigned char n;unsigned len=(unsigned)strlen(s);unsigned long id=urls.size+1;(void)ctx;if(len>=LW_URL)return 0;n=(unsigned char)len;if(!ws_append(&urls,(const char*)&n,1)||!ws_append(&urls,s,len)){storefail=1;return 0;}links++;return id;}
static int getlink(unsigned long id,char *out){unsigned char n;if(!id||!ws_get(&urls,id-1,&n,1)||!ws_get(&urls,id,out,n))return 0;out[n]=0;return 1;}
static int getrow(unsigned long n,LWRow*r){return n<rows&&ws_get(&page,n*ROWHEAD,r,ROWHEAD)&&(!r->count||ws_get(&spans,r->spanoff,r->spans,r->count*sizeof(LWSpan)));}
static unsigned long rawpos;static unsigned rawat,rawlen;static unsigned char rawbuf[512];
static int rawbyte(void*ctx){WS*s=(WS*)ctx;unsigned n;if(rawat==rawlen){if(rawpos==s->size)return EOF;n=s->size-rawpos>sizeof rawbuf?sizeof rawbuf:(unsigned)(s->size-rawpos);if(!ws_get(s,rawpos,rawbuf,n))return -2;rawpos+=n;ws_discard(s,rawpos);rawat=0;rawlen=n;}return rawbuf[rawat++];}
static int rawwrite(void*ctx,const char*p,unsigned n){int ok=ws_append((WS*)ctx,p,n);if(!ok)storefail=1;return ok;}
/* A row is eight scanlines. Render each scanline in one far copy rather
 * than calling glyph/voff for every character and scanline. */
static void drawrow(unsigned y,unsigned long n){LWRow r;LWSpan v,a;unsigned len,j,style,k;unsigned char styles[LW_COLS],selected[LW_COLS];int have=getrow(n,&r);len=have?(unsigned)strlen(r.text):0;if(len){a=lw_at(&r,focuscol);k=0;v.start=0;v.style=r.style;v.link=r.link;for(j=0;j<len;j++){if(k<r.count&&r.spans[k].start==j)v=r.spans[k++];styles[j]=v.style;selected[j]=(unsigned char)(n==focus&&a.link&&a.link==v.link&&a.start==v.start);}}
#ifndef LW_GUI
{unsigned attr,off=y/8*160,fg,bg;int haslink=0;for(j=0;j<79;j++){style=j&&j<=len?styles[j-1]:0;if(style&LW_LINK)haslink=1;if(textmono)attr=textattr(style);else{bg=theme?0:7;fg=(style&LW_FORM)?formcolour:(style&LW_LINK)?linkcolour:(style&LW_HEADING)?headcolour:theme?7:0;if(fg==bg)fg=bg?0:7;attr=(bg<<4)|fg;}if(j&&j<=len&&selected[j-1]&&!monoplain)attr=textmono?0x70:0x1f;video[off+j*2]=(j&&j<=len)?r.text[j-1]:' ';video[off+j*2+1]=(unsigned char)attr;}if(monoplain&&haslink)video[off]=n==focus?16:175;}
#else
{unsigned i,end,fg,bg,sel,k2,ng=0;unsigned char scan[79],bits,ends[78],fore[78],backs[78];int col=colour();bg=theme?0:15;
/* Resolve runs once per row, not eight times. Plain blank rows avoid glyph work. */
if(col){j=0;while(j<len){style=styles[j];sel=selected[j];end=j+1;while(end<len&&styles[end]==style&&selected[end]==sel)end++;fg=(style&LW_FORM)?formcolour:(style&LW_LINK)?linkcolour:(style&LW_HEADING)?headcolour:theme?15:0;if(fg==bg)fg=bg?0:15;ends[ng]=(unsigned char)end;fore[ng]=(unsigned char)(sel?15:fg);backs[ng++]=(unsigned char)(sel?1:bg);j=end;}}
for(i=0;i<pitch;i++){if(i>=8||!len){if(col)solidspan(voff(0,y+i),79,bg);else _fmemset(video+voff(0,y+i),255,79);continue;}
scan[0]=255;for(j=0;j<len;j++){style=styles[j];bits=font[(unsigned char)r.text[j]*8U+i];if(style&LW_BOLD)bits|=bits>>1;if(style&LW_ITALIC&&i<4)bits>>=1;if((style&LW_LINK)&&i==7)bits=255;if((style&LW_HEADING)&&i==7&&!col)bits|=0x55;scan[j+1]=(unsigned char)~bits;}memset(scan+len+1,255,78-len);
if(col&&ng==1&&fore[0]==(theme?15:0)&&backs[0]==bg){colourspan(voff(0,y+i),scan,79,fore[0],bg);}else if(col){solidspan(voff(0,y+i),1,bg);j=0;for(k2=0;k2<ng;k2++){end=ends[k2];colourspan(voff(j+1,y+i),scan+j+1,end-j,fore[k2],backs[k2]);j=end;}if(len<78)solidspan(voff(len+1,y+i),78-len,bg);}else{for(j=0;j<len;j++)if(selected[j])scan[j+1]=(unsigned char)~scan[j+1];_fmemcpy(video+voff(0,y+i),FA(scan),79);}}}
#endif
}
static void blanktail(void){
#ifdef LW_GUI
unsigned y;for(y=BODY_Y+(unsigned)VROWS*pitch;y<BODY_END;y++){
#ifdef LW_GUI
if(colour()){solidspan(voff(0,y),79,theme?0:15);continue;}
_fmemset(video+voff(0,y),255,79);
#else
_fmemset(video+voff(0,y),0,79);
#endif
}
#endif
}
/* Screen-order copies for banked CGA/HGC. EGA/VGA GUI uses write mode 1:
 * a volatile source read loads all four latches; a destination write copies
 * those latches directly. No four-plane CPU copies or RAM framebuffer. */
#ifdef LW_GUI
/* MOVSB (not MOVSW) reads and writes one byte at a time, preserving
 * the four hardware latches. Explicit 8086 instructions, no DF leakage. */
#ifdef __WATCOMC__
static void latchcopy(unsigned src,unsigned dst,unsigned count);
#pragma aux latchcopy = "push ds" "push es" "mov ax,0a000h" "mov ds,ax" "mov es,ax" "cld" "rep movsb" "pop es" "pop ds" parm [si] [di] [cx] modify [ax si di cx];
#else
static void latchcopy(unsigned src,unsigned dst,unsigned count){volatile unsigned char FAR *v=video;while(count--){unsigned char b=v[src++];v[dst++]=b;}}
#endif
#endif
static void movebody(unsigned d,int down){unsigned i,count=(unsigned)VROWS-d;
#ifndef LW_GUI
for(i=0;i<count;i++){unsigned row=down?count-1-i:i;unsigned src=3+row+(down?0:d),dst=3+row+(down?d:0);_fmemcpy(video+dst*160,video+src*160,158);}return;
#else
unsigned j;
#ifdef LW_GUI
 #ifdef LW_VBE
if(packed()){for(i=0;i<count;i++){unsigned row=down?count-1-i:i;unsigned src=BODY_Y+(row+(down?0:d))*pitch,dst=BODY_Y+(row+(down?d:0))*pitch;for(j=0;j<pitch;j++){if(!vbtransfer((unsigned long)(src+j)*vbstride,vbscan,632,0))return;if(!vbtransfer((unsigned long)(dst+j)*vbstride,vbscan,632,1))return;}}return;}
#endif
if(colour()){gc(5,1);for(i=0;i<count;i++){unsigned row=down?count-1-i:i;unsigned src=BODY_Y+(row+(down?0:d))*pitch,dst=BODY_Y+(row+(down?d:0))*pitch;for(j=0;j<pitch;j++)latchcopy(voff(0,src+j),voff(0,dst+j),79);}gc(5,0);return;}
#endif
for(i=0;i<count;i++){unsigned row=down?count-1-i:i;unsigned src=BODY_Y+(row+(down?0:d))*pitch,dst=BODY_Y+(row+(down?d:0))*pitch;for(j=0;j<pitch;j++)_fmemcpy(video+voff(0,dst+j),video+voff(0,src+j),79);}
#endif
}
static void paint(void){unsigned i,d;unsigned long gap;char s[81];int changed=!painted||painted_top!=top;if(!changed&&focus==painted_focus&&focuscol==painted_col&&!strcmp(status,painted_status))return;mousehide();hoverrow=NOFOCUS;if(!painted){
#ifdef LW_GUI
chrome();addressbar();
#else
addressbar();clearline(1,4);text(0,1,"[Back] [Next] [Open] [Reload] [Search] [SetUp] [Quit]  LLDWEB b11",4);clearline(2,4);if(monoplain){for(i=0;i<80;i++)glyph(i,2,196,4);}else text(0,2," Alt/Ctrl+B N O R S U Q | Tab links | F8 RAM / timings",4);
#endif
for(i=0;i<(unsigned)VROWS;i++)drawrow(BODY_Y+i*pitch,top+i);blanktail();
#ifndef LW_GUI
for(i=3;i<screenrows-2;i++)glyph(79,i,i==3?24:i==screenrows-3?25:179,4);
#endif
}
else if(changed){gap=top>painted_top?top-painted_top:painted_top-top;if(gap>=(unsigned)VROWS){for(i=0;i<VROWS;i++)drawrow(BODY_Y+i*pitch,top+i);}else{d=(unsigned)gap;movebody(d,top<painted_top);if(top>painted_top){for(i=(unsigned)VROWS-d;i<VROWS;i++)drawrow(BODY_Y+i*pitch,top+i);}else{for(i=0;i<d;i++)drawrow(BODY_Y+i*pitch,top+i);}}}
if(painted&&(focus!=painted_focus||focuscol!=painted_col)){if(painted_focus>=top&&painted_focus-top<(unsigned)VROWS)drawrow(BODY_Y+(unsigned)(painted_focus-top)*pitch,painted_focus);if(focus>=top&&focus-top<(unsigned)VROWS)drawrow(BODY_Y+(unsigned)(focus-top)*pitch,focus);}
if(changed){
#ifdef LW_GUI
scrollbar();
#endif
clearline(screenrows-2,0);sprintf(s,"Rows %lu/%lu RAM %luK Peak %luK W %luK R %luK",rows?top+1:0,rows,(ws_ram+1023UL)/1024UL,(ws_peak+1023UL)/1024UL,(ws_disk+1023UL)/1024UL,(ws_read+1023UL)/1024UL);text(0,screenrows-2,s,0);}if(!painted||strcmp(status,painted_status)){clearline(screenrows-1,4);text(0,screenrows-1,status,4);strcpy(painted_status,status);}painted_top=top;painted_focus=focus;painted_col=focuscol;painted=1;mouseshow();}
static int ishttp(const char*s){return !strncmp(s,"http://",7);}
/* Downloads are classified before accepting body bytes. Never parse binary
 * responses or put them in page caches. Only create an explicitly chosen,
 * new DOS 8.3 filename; no overwrite and no automatic execution. */
static int prompt(const char*,char*,unsigned);
static FILE *download;
static char dlname[16];
static int dlkind,dlcreated,dlcancel,dlwritefail,pageaccepted,force_disk;
static unsigned long dlleft,dlbytes;
static int validname(const char*s){char base[9];unsigned i=0,j=0;const char*p=s;if(p[0]&&p[1]==':'){if(!((p[0]>='A'&&p[0]<='Z')||(p[0]>='a'&&p[0]<='z')))return 0;p+=2;}while(*p&&*p!='.'){char c=*p++;if(i>=8||!((c>='0'&&c<='9')||(c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='_'||c=='-'))return 0;base[i++]=c>='a'&&c<='z'?c-32:c;}base[i]=0;if(!i||!strcmp(base,"CON")||!strcmp(base,"PRN")||!strcmp(base,"AUX")||!strcmp(base,"NUL")||!strcmp(base,"CLOCK$")||(i==4&&(!strncmp(base,"COM",3)||!strncmp(base,"LPT",3))&&base[3]>='0'&&base[3]<='9'))return 0;if(*p=='.'){p++;while(*p){char c=*p++;if(++j>3||!((c>='0'&&c<='9')||(c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='_'||c=='-'))return 0;}if(!j)return 0;}return !*p;}
static int diskspace(const char*name,unsigned long *bytes){union REGS r;unsigned long cluster;unsigned drive=0;if(name[0]&&name[1]==':'){drive=(unsigned)((name[0]&~32)-'A'+1);}r.h.ah=0x36;r.x.dx=drive;int86(0x21,&r,&r);if(r.x.ax==0xffff||!r.x.ax||!r.x.cx)return 0;cluster=(unsigned long)r.x.ax*r.x.cx;*bytes=r.x.bx&&cluster>0xffffffffUL/r.x.bx?0xffffffffUL:cluster*r.x.bx;return 1;}
static void resetpage(const char*name){mousehide();release();ws_peak=ws_disk=ws_read=0;storefail=0;ws_init(&page,cachemode);ws_init(&urls,cachemode);ws_init(&spans,cachemode);ws_init(&raw,cachemode);if(force_disk)page.mode=urls.mode=spans.mode=raw.mode=WS_DISK;strcpy(address,name);}
/* Small modal: redraw only its own rectangle, no full-screen clearing while
 * open. Restore the retained page from its cache on dismissal. */
#define DX 8U
#define DW 64U
#define DH 13U
static unsigned dy;
static int dlknown;
static unsigned long dltotal;
static unsigned dlbuttonold;
static int editfield(unsigned,unsigned,unsigned,unsigned,char*,unsigned);
static void dlfill(unsigned x,unsigned y,unsigned w,unsigned style){unsigned i;
#ifdef LW_GUI
unsigned fg,bg;textcol(style,&fg,&bg);for(i=0;i<8;i++){if(colour())solidspan(voff(x,y*8+i),w,bg);else _fmemset(video+voff(x,y*8+i),(style&4)?255:0,w);}
#else
for(i=0;i<w;i++)glyph(x+i,y,' ',style);
#endif
}
static void dlrow(unsigned row,const char *s,unsigned style){unsigned i;mousehide();dlfill(DX+1,dy+row,DW-2,style);for(i=0;i<DW-2&&s[i];i++)glyph(DX+1+i,dy+row,s[i],style);}
static void dlbox(const char *title){unsigned i,j;mousehide();modal=1;dy=(screenrows-DH)/2;for(j=0;j<DH;j++){
#ifdef LW_GUI
 dlfill(DX,dy+j,DW,0);if(j&&j<DH-1)dlfill(DX+1,dy+j,DW-2,4);
#else
 for(i=0;i<DW;i++){
 glyph(DX+i,dy+j,j==0?(i==0?218:i==DW-1?191:196):j==DH-1?(i==0?192:i==DW-1?217:196):(i==0||i==DW-1?179:' '),4);}
#endif
 }dlrow(1,title,0);}
static void dlbuttons(const char *s){dlrow(11,s,4);dlbuttonold=1;mouseshow();}
/* Keyboard or mouse inside the modal only. The download pump uses the same
 * poll without blocking, and ignores all non-cancel actions during transfer. */
static int dlkey(int wait,int allowok){union REGS r;int c;do{
#if defined(LW_GUI) && defined(LW_VBE)
if(packed()&&vbfault)return 27;
#endif
if(kbhit()){c=getch();if(c==0||c==224){getch();continue;}if(c==27||(allowok&&c==13))return c;}if(mouse){mousemove(&r);mousecall(3,&r);c=(r.x.bx&1)!=0;if(c&&!dlbuttonold&&(unsigned)my/8==dy+11){unsigned x=(unsigned)mx/8;if(x>=DX+38&&x<DX+52){dlbuttonold=c;return 27;}if(allowok&&x>=DX+1&&x<DX+25){dlbuttonold=c;return 13;}}dlbuttonold=c;}}while(wait);return 0;}
static void dlprogress(int complete){char b[81];unsigned i,filled=0;mousehide();if(dlknown){if(!dltotal||dlbytes>=dltotal)filled=40;else filled=dltotal<=0xffffffffUL/40UL?(unsigned)(dlbytes*40UL/dltotal):(unsigned)(dlbytes/(dltotal/40UL+1UL));sprintf(b,"%lu / %lu bytes",dlbytes,dltotal);}else sprintf(b,"%lu bytes received (size unknown)",dlbytes);dlrow(6,b,4);if(dlknown){if(filled)dlfill(DX+2,dy+7,filled,0);if(filled<40)dlfill(DX+2+filled,dy+7,40-filled,4);
#ifndef LW_GUI
if(monoplain)for(i=0;i<40;i++)glyph(DX+2+i,dy+7,i<filled?219:176,4);
#endif
}if(complete)dlrow(9,"Transfer complete.",4);mouseshow();}
static int responsegate(void*ctx,const char*url,const LHMeta*m,char*err){char b[81];int h;(void)ctx;if(!lh_is_download(url,m)){pageaccepted=1;resetpage(url);strcpy(status,"Receiving HTML...");paint();return 1;}dlkind=1;mousehide();busy=0;dlknown=m->known;dltotal=m->length;dlbox("Download file?");dlrow(2,url,4);if(m->known)sprintf(b,"File size: %lu bytes",m->length);else strcpy(b,"File size unknown; limited to free disk space.");dlrow(3,b,4);dlrow(5,"Save as 8.3 filename, optional drive (A:GAME.ZIP)",4);dlbuttons("[ Choose destination ]                 [ Cancel ]");if(dlkey(1,1)!=13){strcpy(err,"Download cancelled.");return 0;}mousehide();dlrow(6,"Save as:",4);if(!editfield(DX+10,dy+6,16,0,dlname,sizeof dlname)||!validname(dlname)){strcpy(err,"Download cancelled or invalid DOS filename.");return 0;}if(!diskspace(dlname,&dlleft)){strcpy(err,"Cannot query destination disk free space.");return 0;}if(m->known&&m->length>dlleft){sprintf(err,"Not enough disk space: need %lu, have %lu bytes.",m->length,dlleft);return 0;}sprintf(b,"Free space: %lu bytes",dlleft);dlrow(8,b,4);dlbuttons("[ Download ]                          [ Cancel ]");if(dlkey(1,1)!=13){strcpy(err,"Download cancelled.");return 0;}h=open(dlname,O_WRONLY|O_CREAT|O_EXCL|O_BINARY,S_IREAD|S_IWRITE);if(h<0){strcpy(err,"Cannot create new file; existing file is protected.");return 0;}dlcreated=1;download=fdopen(h,"wb");if(!download){close(h);strcpy(err,"Cannot open download stream.");return 0;}mousehide();busy=1;dlbox("Downloading file");sprintf(b,"Destination: %s",dlname);dlrow(3,b,4);dlprogress(0);dlbuttons("                                      [ Cancel ]");return 1;}
static int receivebody(void*ctx,const char*p,unsigned n){unsigned long prev;if(!dlkind)return rawwrite(ctx,p,n);if(dlkey(0,0)==27){dlcancel=1;return 0;}if(!download||n>dlleft-dlbytes||fwrite(p,1,n,download)!=n){dlwritefail=1;return 0;}prev=dlbytes;dlbytes+=n;if((prev>>10)!=(dlbytes>>10)||(dlknown&&dlbytes==dltotal))dlprogress(0);return 1;}
static void dlfinish(int ok){mousehide();busy=0;if(ok){dlprogress(1);dlbuttons("[ OK ]");(void)dlkey(1,1);}else if(!strstr(status,"cancelled")){dlbox("Download not completed");dlrow(4,status,4);if(strlen(status)>DW-2)dlrow(5,status+DW-2,4);dlbuttons("[ OK ]");(void)dlkey(1,1);}mousehide();modal=0;painted=0;}
static int load_page(const char*name){FILE*f=0;void FAR *reserve;char effective[LW_URL];int remote=ishttp(name),ok=0;clock_t started;download_ms=format_ms=draw_ms=0;if(!strncmp(name,"https://",8)){strcpy(status,"HTTPS not supported yet; use plain HTTP.");return 0;}
force_disk=0;if(!remote){f=fopen(name,"rb");if(!f){strcpy(status,"Cannot open local HTML file.");return 0;}resetpage(name);}
/* Keep current page until final HTTP headers identify a document; cancelled
 * downloads preserve address, history, scroll position and formatted rows. */
reserve=_fmalloc(16384U);strcpy(effective,name);if(!reserve&&cachemode==WS_RAM){strcpy(status,"Insufficient conventional RAM for safe browsing.");if(f)fclose(f);return 0;}
force_disk=!reserve&&cachemode==WS_AUTO;if(force_disk&&!remote)page.mode=urls.mode=spans.mode=raw.mode=WS_DISK;dlkind=dlcreated=dlcancel=dlwritefail=pageaccepted=0;download=0;dlbytes=0;dlname[0]=0;
if(remote){strcpy(status,"Connecting / receiving HTTP...");paint();started=clock();ok=web_fetch(name,effective,receivebody,&raw,status,netlog,responsegate);download_ms=elapsed(started);if(dlkind){if(download&&fclose(download))ok=0;download=0;if(!ok&&dlcreated){if(remove(dlname))strcpy(status,"Download failed; could not remove partial file.");else if(dlcancel)strcpy(status,"Download cancelled; partial file removed.");else if(dlwritefail)strcpy(status,"Disk full/write failure; partial file removed.");else strcpy(status,"Download failed; partial file removed.");}else if(ok)sprintf(status,"Saved %s (%lu bytes).",dlname,dlbytes);if(reserve)_ffree(reserve);dlfinish(ok);return 0;}
if(!ok||!ws_finish(&raw)){if(storefail)strcpy(status,"HTTP cache full; choose RAM first or Disk only in Setup.");else if(!*status)strcpy(status,"HTTP cache write failed.");ok=0;goto done;}}
mousehide();strcpy(address,effective);strcpy(status,"Formatting page...");paint();rawpos=0;rawat=rawlen=0;started=clock();ok=remote?lw_parse_from(rawbyte,&raw,emit,addlink,0):lw_parse(f,emit,addlink,0);ok=ok&&!storefail&&ws_finish(&page)&&ws_finish(&urls)&&ws_finish(&spans);format_ms=elapsed(started);if(!ok)strcpy(status,"Page cache full or unavailable; check Setup and disk space.");
 done:if(f)fclose(f);ws_close(&raw);if(reserve)_ffree(reserve);mousehide();if(!ok){/* If headers were never accepted, preserve old document. */if(!remote||pageaccepted)release();}else strcpy(status,ws_disk?"Ready - disk spill used; F7 Setup.":"Ready - RAM only; Tab/Enter or click links; F7 Setup.");painted=0;return ok;}
/* Always restore cursor, even on failed fetch or page storage. The
 * network is synchronous, so the hourglass stays at the last position. */
static int load(const char*name){int ok;clock_t started;mousehide();busy=1;strcpy(status,"Loading page...");paint();mouseshow();ok=load_page(name);mousehide();busy=0;started=clock();paint();draw_ms=elapsed(started);mouseshow();return ok;}
static void navigate(const char*s){char prev[LW_URL],next[LW_URL];strcpy(prev,address);strcpy(next,s);if(load(next)||strcmp(address,prev)){strcpy(back,prev);forward[0]=0;}}
static void history(int dir){char s[LW_URL],p[LW_URL];char *from=dir?forward:back,*to=dir?back:forward;if(!*from)return;strcpy(s,from);strcpy(p,address);if(load(s)){strcpy(to,p);*from=0;}}
/* Modal input in the address bar. Restore it even on cancellation;
 * typing never invalidates the document viewport. */
static int editfield(unsigned x,unsigned y,unsigned width,unsigned style,char*s,unsigned cap){unsigned n=0,view=0,next,i,oldn;int c;s[0]=0;for(i=0;i<width;i++)glyph(x+i,y,' ',style);glyph(x,y,'_',style);for(;;){c=getch();if(c==27||c==13)return c==13;if(c==0||c==224){getch();continue;}oldn=n;if(c==8){if(n)s[--n]=0;}else if(c>=32&&c<127&&n<cap-1){s[n++]=(char)c;s[n]=0;}if(n==oldn)continue;next=n>=width?n-width+1:0;if(next!=view){view=next;for(i=0;i<width;i++)glyph(x+i,y,i<n-view?s[view+i]:i==n-view?'_':' ',style);}else if(n>oldn){glyph(x+oldn-view,y,s[oldn],style);glyph(x+n-view,y,'_',style);}else{glyph(x+oldn-view,y,' ',style);glyph(x+n-view,y,'_',style);}}}
static int prompt(const char*label,char*s,unsigned cap){int ok;mousehide();modal=1;clearline(URLROW,PROMPT_STYLE);text(0,URLROW,label,PROMPT_STYLE);ok=editfield(11,URLROW,69,PROMPT_STYLE,s,cap);addressbar();modal=0;mouseshow();return ok;}
static void editurl(void){char s[LW_URL];if(prompt("URL:",s,sizeof s)&&*s)navigate(s);}
static void submit(const char*base,const char*action,const char*field){char value[LW_URL],target[LW_URL];if(!prompt("Search:",value,sizeof value))return;if(!lw_form_url(base,action,field,value,target,sizeof target)){strcpy(status,"Form URL too long or unsupported (HTTP GET only).");return;}navigate(target);}
static void search(void){submit("http://frogfind.com/","","q");}
static void scroll(int delta){if(delta<0){unsigned n=(unsigned)-delta;top=top<n?0:top-n;}else if(rows>VROWS){unsigned long max=rows-VROWS;top=top+(unsigned)delta>max?max:top+(unsigned)delta;}}
static void activate(unsigned long row){LWRow r;LWSpan v;char raw[LW_URL],resolved[LW_URL],*field;if(!getrow(row,&r)||focuscol>=strlen(r.text))return;v=lw_at(&r,focuscol);if(!v.link||!getlink(v.link,raw))return;if(v.style&LW_FORM){field=strchr(raw,'\n');if(field){*field++=0;submit(address,raw,field);}}else if(lw_resolve(address,raw,resolved,sizeof resolved))navigate(resolved);else strcpy(status,"Unsupported link URL.");}
static void focusnext(int reverse){unsigned long n,steps,oldid=0;LWRow r;LWSpan v;int c,first=1,oldform=0;if(!rows||!links)return;if(focus!=NOFOCUS&&getrow(focus,&r)){v=lw_at(&r,focuscol);oldid=v.link;oldform=v.style&LW_FORM;n=focus;c=reverse?(int)v.start-1:(int)focuscol+1;}else{n=reverse?(top+(unsigned)VROWS<rows?top+(unsigned)VROWS-1:rows-1):top;c=reverse?LW_COLS-1:0;}
for(steps=0;steps<=rows;steps++){if(!getrow(n,&r))break;if(!first)c=reverse?(int)strlen(r.text)-1:0;else if(reverse&&c>=(int)strlen(r.text))c=(int)strlen(r.text)-1;for(;c>=0&&c<(int)strlen(r.text);c+=reverse?-1:1){v=lw_at(&r,(unsigned)c);if(v.link&&(v.link!=oldid||(oldform&&n!=focus)||steps==rows)){focus=n;focuscol=v.start;if(n<top)top=n;else if(n-top>=(unsigned)VROWS)top=n-(unsigned)VROWS+1;if(monoplain){char u[LW_URL];if(getlink(v.link,u)){sprintf(status,"Link: %.72s",u);}else strcpy(status,"Link selected - Enter opens.");}else strcpy(status,"Link selected - Enter opens, Tab moves, F7 Setup.");return;}}first=0;if(reverse)n=n?n-1:rows-1;else n=n+1==rows?0:n+1;}}
/* Modal settings use fixed 8-pixel chrome, independent of document pitch. */
#define SETTINGS 9
static unsigned long store_ram(WS*s){WSPtr p=s->first;unsigned long n=0;while(p){n+=sizeof(WSBlock);p=p->next;}return n;}
static void meminfo(void){unsigned i;char b[81];mousehide();modal=1;for(i=0;i<screenrows;i++)clearline(i,4);text(2,1,"Browser memory / page I/O (bytes)",4|LW_BOLD);
sprintf(b,"Display cache : %lu",store_ram(&page)+store_ram(&spans));text(2,4,b,4);sprintf(b,"Link cache    : %lu",store_ram(&urls));text(2,5,b,4);sprintf(b,"Total allocated cache RAM : %lu",ws_ram);text(2,7,b,4);sprintf(b,"Peak allocated cache RAM  : %lu",ws_peak);text(2,8,b,4);sprintf(b,"Temporary store bytes written : %lu",ws_disk);text(2,10,b,4);sprintf(b,"Temporary store bytes read    : %lu",ws_read);text(2,11,b,4);sprintf(b,"Download %lu ms | Format %lu ms | Draw %lu ms",download_ms,format_ms,draw_ms);text(2,13,b,4);text(2,14,"Cache counters only: excludes DOS, TSRs, EXE, stack, heap overhead,",4);text(2,15,"16 KB load reserve, config/log I/O and DOS/CRT buffers.",4);text(2,18,"Press any key to return.",4);i=getch();if(i==0||i==224)getch();modal=0;painted=0;paint();}
static void settingdraw(unsigned sel){unsigned i,y,style;char b[81];mousehide();for(i=0;i<screenrows;i++)clearline(i,4);text(2,1,APPNAME " Settings",4|LW_BOLD);text(2,3,"Arrows / Tab: change    F10 save    Esc cancel",4);
for(i=0;i<SETTINGS;i++){y=5+i*2;style=i==sel?0:4;clearline(y,style);switch(i){case 0:
#ifdef LW_GUI
sprintf(b,"Line spacing  : %s",spacename[spacing]);
#else
sprintf(b,"Text rows     : %u (command line selects mode)",screenrows);
#endif
break;case 1:sprintf(b,"Link colour   : %s",colourname[linkcolour]);break;case 2:sprintf(b,"Heading colour: %s",colourname[headcolour]);break;case 3:sprintf(b,"Form colour   : %s",colourname[formcolour]);break;case 4:sprintf(b,"Page theme    : %s",theme?"Dark":"Light");break;case 5:
#ifdef LW_GUI
sprintf(b,"Mouse cursor  : %s",cursize?"Large (16 px)":"Small (8 px)");
#else
sprintf(b,"Mouse cursor  : Text cell");
#endif
break;case 6:sprintf(b,"Mouse speed   : %s",speednames[speed]);break;case 7:sprintf(b,"Page cache    : %s (next load)",cachenames[cachemode]);break;default:sprintf(b,"Network log   : %s",netlog?"On":"Off");break;}text(3,y,b,style);}
text(2,23,"[ Save (F10) ]   [ Cancel (Esc) ]",4);mouseshow();}
static void settingchange(unsigned sel,int step){unsigned *p,max;switch(sel){case 0:
#ifndef LW_GUI
return;
#else
p=&spacing;max=4;break;
#endif
case 1:p=&linkcolour;max=16;break;case 2:p=&headcolour;max=16;break;case 3:p=&formcolour;max=16;break;case 4:p=&theme;max=2;break;case 5:
#ifdef LW_GUI
p=&cursize;max=2;break;
#else
return;
#endif
case 6:p=&speed;max=3;break;case 7:p=&cachemode;max=3;break;default:p=&netlog;max=2;break;}mousehide();*p=(*p+max+step)%max;remx=remy=0;}
static void settings(void){unsigned sel=0,a=spacing,b=linkcolour,c=headcolour,d=formcolour,e=theme,f=cursize,g=speed,h=cachemode,j=netlog,old=1,y;int k,done=0,save=0;union REGS r;mousehide();modal=1;settingdraw(sel);while(!done){if(kbhit()){k=getch();if(k==27)done=1;else if(k==9){sel=(sel+1)%SETTINGS;settingdraw(sel);}else if(k==13){settingchange(sel,1);settingdraw(sel);}else if(k==0||k==224){switch(getch()){case 15:case 72:sel=(sel+SETTINGS-1)%SETTINGS;break;case 80:sel=(sel+1)%SETTINGS;break;case 75:settingchange(sel,-1);break;case 77:settingchange(sel,1);break;case 68:save=done=1;break;}if(!done)settingdraw(sel);}}if(mouse&&!done){mousemove(&r);mousecall(3,&r);if((r.x.bx&1)&&!old){y=(unsigned)my/8;if(y>=5&&y<=21&&(y&1)){sel=(y-5)/2;settingchange(sel,1);settingdraw(sel);}else if(y==23){save=(unsigned)mx/8<18;done=1;}}old=r.x.bx&1;}}
mousehide();modal=0;if(!save){spacing=a;linkcolour=b;headcolour=c;formcolour=d;theme=e;cursize=f;speed=g;cachemode=h;netlog=j;strcpy(status,"Settings cancelled.");}else strcpy(status,saveprefs()?"Settings saved; cache policy applies to next load.":"Settings applied; could not save INI.");applyprefs();if(rows<=(unsigned)VROWS)top=0;else if(top>rows-(unsigned)VROWS)top=rows-(unsigned)VROWS;painted=0;paint();}
/* Alt mnemonics and Ctrl shortcuts share the same dispatcher. */
static int action(int key){char raw[LW_URL];switch(key){case 'b':history(0);break;case 'n':history(1);break;case 'o':editurl();break;case 'r':if(*address){strcpy(raw,address);load(raw);}break;case 's':search();break;case 'u':settings();break;case 'q':return 1;}return 0;}
static int click(unsigned x,unsigned py){unsigned y=py/8;if(y==URLROW){editurl();return 0;}
#ifdef LW_GUI
if(y<3){if(x<8)return action('b');if(x>=9&&x<17)return action('n');if(x>=18&&x<26)return action('o');if(x>=27&&x<36)return action('r');if(x>=37&&x<46)return action('s');if(x>=47&&x<55)return action('u');if(x>=56&&x<64)return action('q');return 0;}
#else
if(y==1){if(x<6)return action('b');if(x>=7&&x<13)return action('n');if(x>=14&&x<20)return action('o');if(x>=21&&x<29)return action('r');if(x>=30&&x<38)return action('s');if(x>=39&&x<46)return action('u');if(x>=47&&x<53)return action('q');return 0;}
#endif
if(y>=3&&y<screenrows-2){if(x==79){if(y==3)scroll(-1);else if(y==screenrows-3)scroll(1);else{
#ifdef LW_GUI
if(py<BODY_Y+8+thumbstart)scroll(-(int)VROWS);else if(py>=BODY_Y+8+thumbstart+thumbsize)scroll((int)VROWS);
#else
scroll(y<3+VROWS/2?-(int)VROWS:(int)VROWS);
#endif
}return 0;}if(py<BODY_Y+(unsigned)VROWS*pitch&&linkhit((int)x*8,(int)py)){focus=top+(py-BODY_Y)/pitch;focuscol=x-1;activate(focus);}}return 0;}
int main(int argc,char**argv){union REGS r;unsigned old=0,x;int c,done=0,i;const char*initial=0;oldmode=querymode();oldrows=biosrows();
#ifdef LW_GUI
adapter=-1;
#else
textmono=oldmode==7;
#endif
for(i=1;i<argc;i++){
#ifdef LW_GUI
if(!stricmp(argv[i],"/AUTO"))adapter=-1;else if(!stricmp(argv[i],"/CGA"))adapter=CGA;else if(!stricmp(argv[i],"/HERC"))adapter=HERC;else if(!stricmp(argv[i],"/EGA"))adapter=EGA;else if(!stricmp(argv[i],"/VGA"))adapter=VGA;else
#ifdef LW_VBE
if(!stricmp(argv[i],"/VBE"))adapter=VBE;else if(!stricmp(argv[i],"/VBE400"))adapter=VBE400;else
#endif
#else
if(!stricmp(argv[i],"/MONO")){textmono=1;monoplain=0;}else if(!stricmp(argv[i],"/MONOPLAIN")){textmono=1;monoplain=1;}else if(!stricmp(argv[i],"/COLOR")||!stricmp(argv[i],"/COLOUR")){textmono=0;monoplain=0;}else if(!strcmp(argv[i],"/25"))textrows=25;else if(!strcmp(argv[i],"/28"))textrows=28;else if(!strcmp(argv[i],"/43"))textrows=43;else if(!strcmp(argv[i],"/50"))textrows=50;else
#endif
if(!strcmp(argv[i],"/?")){
#ifdef LW_GUI
puts(APPNAME " [/AUTO|/CGA|/HERC|/EGA|/VGA"
#ifdef LW_VBE
"|/VBE|/VBE400"
#endif
"] [HTTP URL or HTML file]");
#else
puts(APPNAME " [/MONO|/MONOPLAIN|/COLOR] [/25|/28|/43|/50] [HTTP URL or HTML file]");
#endif
return 0;}else if(!initial&&argv[i][0]!='/'&&strlen(argv[i])<sizeof address)initial=argv[i];else{puts("Invalid argument. Use " APPNAME " /?");return 2;}}
#ifdef LW_GUI
if(adapter<0)adapter=autodetect();if(adapter<0){puts("MDA has no graphics; use LLDWEB /MONO.");return 3;}if(adapter==HERC&&oldmode==7&&herc_detect()){unsigned char FAR *mv=(unsigned char FAR*)_dos_getvect(0x33);if(mv&&*mv!=0xcf){mousecall(0,&r);mouse=r.x.ax!=0;}}if(!graphics()){puts("Selected graphics mode unavailable; try /VGA or /CGA.");return 3;}
#else
if(!textmode_init()){puts("Selected text mode unavailable; try /25.");return 3;}
#endif
readprefs();applyprefs();strcpy(status,"Alt/Ctrl+B N O R S U Q | F7 Setup | F8 RAM/I/O | Tab links");paint();if(initial){navigate(initial);paint();}while(!done){if(kbhit()){c=getch();if(c==27){focus=NOFOCUS;strcpy(status,"Alt+Q or Ctrl+Q quits; Tab selects links.");}else if(c==9)focusnext(0);else if(c==13&&focus!=NOFOCUS)activate(focus);else if(c==2||c==14||c==15||c==18||c==19||c==21||c==17)done=action(c+'a'-1);else if(c==0||c==224){c=getch();switch(c){case 48:done=action('b');break;case 49:done=action('n');break;case 24:done=action('o');break;case 19:done=action('r');break;case 31:done=action('s');break;case 22:done=action('u');break;case 16:done=action('q');break;case 15:focusnext(1);break;case 65:settings();break;case 66:meminfo();break;case 60:action('o');break;case 61:action('b');break;case 62:action('n');break;case 63:action('r');break;case 64:action('s');break;case 72:scroll(-1);break;case 80:scroll(1);break;case 73:scroll(-(int)VROWS);break;case 81:scroll(VROWS);break;case 71:top=0;break;case 79:top=rows>(unsigned)VROWS?rows-VROWS:0;break;}}if(!done)paint();}if(mouse&&!done){mousemove(&r);mousecall(3,&r);x=(unsigned)mx/8;if((r.x.bx&1)&&!old){done=click(x,(unsigned)my);if(!done)paint();}old=r.x.bx&1;}
#if defined(LW_GUI) && defined(LW_VBE)
if(packed()&&vbfault)done=1;
#endif
}restore();release();
#if defined(LW_GUI) && defined(LW_VBE)
if(packed()&&vbfault){puts("VBE bank switch failed; use /VGA.");return 4;}
#endif
return 0;}
