/* ANSI display uses direct VRAM for printable characters and erase spans;
 * BIOS scroll/cursor services are available on the original IBM PC. */
static unsigned ta_seg,ta_base,ta_page;static int ansi_active;
static void ta_fill(unsigned,unsigned,unsigned,unsigned),ta_bios_scroll(unsigned);
#pragma aux ta_fill="push es" "mov es,ax" "mov ax,dx" "cld" "rep stosw" "pop es" parm [ax] [di] [cx] [dx] modify [ax di cx];
#pragma aux ta_bios_scroll="push bp" "push ds" "push es" "mov ax,0601h" "xor cx,cx" "mov dx,184fh" "int 10h" "pop es" "pop ds" "pop bp" parm [bx] modify [ax bx cx dx];
static unsigned ta_hwattr(unsigned a){if(ta_seg!=0xb000)return a;return (a&0x70)?0x70:((a&8)?0x0f:7);}
static void ta_cell(unsigned x,unsigned y,unsigned char c,unsigned a){char b=(char)c;gp_video(ta_seg,ta_base+(y*80+x)*2,&b,1,ta_hwattr(a));}
static void ta_erase(unsigned start,unsigned n,unsigned a){ta_fill(ta_seg,ta_base+start*2,n,(ta_hwattr(a)<<8)|32);}
static void ta_scroll(unsigned a){ta_bios_scroll(ta_hwattr(a)<<8);}
#include "TERMANSI.H"
static TermAnsi ta;
static int tel_ansi_start(void){unsigned m=gp_mode();if((m>>8)!=80||((m&127)!=2&&(m&127)!=3&&(m&127)!=7))return 0;ta_seg=(m&127)==7?0xb000:0xb800;ta_base=gp_bda(0x4e);ta_page=gp_bda(0x62)&255;if(ta_base>0xf000U)return 0;ta_reset(&ta);ta_erase(0,2000,7);ansi_active=1;return 1;}
static void tel_ansi_flush(void){if(ta.changed){gp_cursor(ta_page<<8,(ta.y<<8)|ta.x);ta.changed=0;}}
static void tel_ansi_end(void){if(ansi_active){ansi_active=0;gp_cursor(ta_page<<8,24U<<8);wr(1,"\r\n",2);}}
