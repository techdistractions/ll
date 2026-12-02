#include <stdlib.h>
static int alloc_left=-1;
static void *testalloc(size_t n){if(alloc_left==0)return 0;if(alloc_left>0)alloc_left--;return malloc(n);}
#define WS_ALLOC testalloc
#define main dosmain
#include "LLDWEB.C"
#undef main
#include <assert.h>
static unsigned char vmem[65536],fmem[2048];
#ifdef LW_GUI
static unsigned char packedmem[350000];
static int displaycode=-1,egainfo=-1,hercsync,bankfail;
static unsigned bankcalls,lastbank;
#endif
static unsigned long biosfont(void){return 0;}
static unsigned free_sectors=720;
static int mockdownload,bodywrites,ackready;
static const char *keys="";
int int86(int n,union REGS*a,union REGS*b){
#ifdef LW_GUI
if(n==0x10&&a->x.ax==0x4f05){lastbank=a->x.dx;bankcalls++;b->x.ax=bankfail?0x014f:0x004f;return 0;}if(n==0x10&&a->x.ax==0x1a00&&displaycode>=0){b->x.ax=0x001a;b->x.bx=displaycode;return 0;}if(n==0x10&&a->x.ax==0x1200&&egainfo>=0){b->x.bx=egainfo;return 0;}
#endif
if(n==0x21&&a->h.ah==0x36){b->x.ax=1;b->x.bx=free_sectors;b->x.cx=512;}return 0;}
void *_dos_getvect(int n){return 0;}
int inp(unsigned p){
#ifdef LW_GUI
if(p==0x3ba&&hercsync){static unsigned t;return (++t&1)?128:0;}
#endif
return 0;} int outp(unsigned p,int v){return v;}
int getch(void){if(*keys)return (unsigned char)*keys++;if(ackready){ackready=0;return 13;}return 27;} int kbhit(void){return *keys!=0||ackready;}
int web_fetch(const char*a,char*b,LHWrite c,void*d,char*e,int f,LHGate gate){LHMeta m;unsigned i;const char*html="<p>Test &amp; link <a href='next.htm'>Next</a></p>";char buf[512];(void)f;memset(&m,0,sizeof m);strcpy(b,a);bodywrites=0;ackready=0;if(mockdownload){strcpy(m.type,"application/zip");m.known=mockdownload!=3;m.length=mockdownload==1?400000UL:4;if(!gate(d,a,&m,e)){ackready=1;return 0;}bodywrites++;if(!c(d,"DATA",4)){strcpy(e,"body error");ackready=1;return 0;}if(mockdownload==3){memset(buf,'X',sizeof buf);bodywrites++;if(!c(d,buf,sizeof buf)){strcpy(e,"body error");ackready=1;return 0;}}if(mockdownload==5){strcpy(e,"truncated");ackready=1;return 0;}*e=0;ackready=1;return 1;}strcpy(m.type,"text/html");if(!gate(d,a,&m,e))return 0;for(i=0;i<2500;i++)if(!c(d,html,(unsigned)strlen(html)))return 0;*e=0;return 1;}
static void downloadtests(void){FILE*f;char b[8];unsigned long prior=rows;assert(validname("A:GAME.ZIP")&&!validname("CON.ZIP")&&!validname("A:../X")&&!validname("COM1")&&!validname("BAD.LONG"));mockdownload=1;keys="\rBIG.ZIP\r";assert(!load_page("http://example.org/big.zip"));assert(!bodywrites&&strstr(status,"Not enough disk space")&&rows==prior&&!strcmp(address,"http://example.org/")&&!fopen("BIG.ZIP","rb"));mockdownload=2;keys="\033";assert(!load_page("http://example.org/game.zip")&&!bodywrites&&strstr(status,"cancelled"));keys="\rGAME.ZIP\r\r";assert(!load_page("http://example.org/game.zip")&&bodywrites==1&&strstr(status,"Saved GAME.ZIP")&&rows==prior);f=fopen("GAME.ZIP","rb");assert(f&&fread(b,1,8,f)==4&&!memcmp(b,"DATA",4));fclose(f);keys="\rGAME.ZIP\r\r";assert(!load_page("http://example.org/game.zip")&&!bodywrites&&strstr(status,"existing file"));f=fopen("GAME.ZIP","rb");assert(f&&fread(b,1,8,f)==4&&!memcmp(b,"DATA",4));fclose(f);remove("GAME.ZIP");mockdownload=3;free_sectors=1;keys="\rUNK.ZIP\r\r";assert(!load_page("http://example.org/unknown.zip")&&bodywrites==2&&strstr(status,"partial file removed")&&!fopen("UNK.ZIP","rb"));free_sectors=720;mockdownload=4;keys="\rCAN.ZIP\r\r\033";assert(!load_page("http://example.org/cancel.zip")&&strstr(status,"cancelled")&&!fopen("CAN.ZIP","rb"));mockdownload=5;keys="\rCUT.ZIP\r\r";assert(!load_page("http://example.org/cut.zip")&&strstr(status,"partial file removed")&&!fopen("CUT.ZIP","rb"));assert(rows==prior);mockdownload=0;puts("PASS download confirmation, 360K free-space rejection before body, unknown-size cap, cancel, truncation cleanup, no overwrite, original page retained");}
static void storetests(void){WS st;unsigned i,j;unsigned long off;char chunk[512],out[512];ws_init(&st,WS_RAM);ws_peak=ws_disk=ws_read=0;for(i=0;i<160;i++){memset(chunk,i,sizeof chunk);assert(ws_append(&st,chunk,sizeof chunk));}assert(st.size==81920UL&&ws_ram>65536UL&&!st.spill&&!ws_disk);for(i=0;i<160;i++){assert(ws_get(&st,(unsigned long)i*512,out,sizeof out));for(j=0;j<512;j++)assert((unsigned char)out[j]==i);}ws_discard(&st,4096);assert(st.base==4096&&ws_ram<ws_peak);assert(!ws_get(&st,0,out,1));assert(ws_get(&st,4096,out,512));ws_close(&st);assert(!ws_ram);
ws_init(&st,WS_AUTO);alloc_left=1;for(i=0;i<20;i++){memset(chunk,i,512);assert(ws_append(&st,chunk,512));}assert(st.ramend==4096&&st.size==10240&&ws_disk==6144&&st.spill);assert(ws_finish(&st));assert(ws_get(&st,4090,out,512));for(j=0;j<512;j++){off=4090UL+j;assert((unsigned char)out[j]==off/512);}assert(ws_read==506);ws_close(&st);assert(!ws_ram);
ws_init(&st,WS_RAM);alloc_left=0;assert(!ws_append(&st,chunk,512)&&!st.spill);ws_close(&st);ws_init(&st,WS_DISK);assert(ws_append(&st,chunk,512)&&st.spill&&!ws_ram);assert(ws_finish(&st)&&ws_get(&st,0,out,512)&&!memcmp(chunk,out,512));ws_close(&st);alloc_left=-1;puts("PASS RAM >64K, reclamation, forced spill suffix, cross-boundary read, RAM-only allocation refusal, disk-only mode");}
#ifdef LW_GUI
#ifdef LW_VBE
static void vbetests(void){unsigned char mi[256],pat[8],out[8],bits=0x81;unsigned i;memset(mi,0,sizeof mi);mi[0]=0x19;mi[2]=7;mi[4]=4;mi[6]=64;mi[9]=0xa0;mi[16]=0x90;mi[17]=2;/* pitch 656 */mi[18]=0x80;mi[19]=2;mi[20]=0xe0;mi[21]=1;mi[24]=1;mi[25]=8;mi[27]=4;assert(vbinfo(mi,480));assert(vbstride==656&&vbgran==4&&vbsize==65536UL);mi[25]=16;assert(!vbinfo(mi,480));mi[25]=8;mi[2]=5;assert(!vbinfo(mi,480));mi[2]=7;assert(vbinfo(mi,480));adapter=VBE;screenrows=60;video=packedmem;memset(packedmem,0x5a,sizeof packedmem);for(i=0;i<8;i++)pat[i]=i;bankcalls=0;assert(vbtransfer(65532UL,pat,8,1));assert(bankcalls==2&&lastbank==16);assert(vbtransfer(65532UL,out,8,0)&&!memcmp(pat,out,8));assert(vbpos(voff(1,102))==102UL*656+8);vbspan(voff(1,102),&bits,1,2,7);assert(packedmem[102UL*656+8]==7&&packedmem[102UL*656+9]==2&&packedmem[102UL*656+15]==7);vbsolid(voff(1,102),1,15);for(i=0;i<8;i++)assert(packedmem[102UL*656+8+i]==15);drawsize=16;drawshape=1;mx=638;my=478;memset(packedmem,0x5a,sizeof packedmem);cursorflip();cursorflip();for(i=0;i<16;i++)assert(packedmem[478UL*656+632+i]==0x5a);spacing=1;applyprefs();for(i=0;i<632;i++)packedmem[32UL*656+i]=(unsigned char)i;movebody(1,0);for(i=0;i<632;i++)assert(packedmem[24UL*656+i]==(unsigned char)i);vbbase=~0UL;bankfail=1;assert(!vbtransfer(0,out,8,0)&&vbfault);bankfail=0;vbfault=0;mi[20]=0x90;mi[21]=1;assert(vbinfo(mi,400));adapter=CGA;video=vmem;screenrows=25;oldmode=3;displaycode=8;assert(autodetect()==VGA);displaycode=4;assert(autodetect()==EGA);displaycode=2;assert(autodetect()==CGA);displaycode=1;oldmode=7;hercsync=0;assert(autodetect()==-1);hercsync=1;assert(autodetect()==HERC);hercsync=0;displaycode=-1;oldmode=3;egainfo=2;assert(autodetect()==EGA);egainfo=-1;assert(autodetect()==CGA);puts("PASS VBE window validation, pitch, granularity bank crossing, packed colours, cursor and failure; VGA/EGA/CGA/Herc/MDA auto detection (mock BIOS)");}
#endif
static void cursortests(void){unsigned a,z,i;static unsigned char before[65536];int rem=0;speed=0;assert(moveaxis(100,1,&rem,639)==100);assert(moveaxis(100,1,&rem,639)==101);speed=2;assert(moveaxis(638,3,&rem,639)==639);speed=1;assert(moveaxis(100,-2,&rem,639)==98);for(a=0;a<4;a++){adapter=a;screenrows=a==0?25:a==3?60:43;for(z=0;z<2;z++){cursize=z;drawsize=z?16:8;for(i=0;i<3;i++){drawshape=i;mx=637;my=screenrows*8-3;memset(vmem,0x5a,sizeof vmem);memcpy(before,vmem,sizeof before);cursorflip();assert(memcmp(before,vmem,sizeof before));cursorflip();assert(!memcmp(before,vmem,sizeof before));mx=17;my=31;cursorflip();cursorflip();assert(!memcmp(before,vmem,sizeof before));}}}puts("PASS pixel motion, sensitivity, clipped arrow/hand/hourglass XOR restoration (single-plane host model)");}

#endif
static void modaltests(void){char s[100];unsigned i;adapter=CGA;screenrows=25;mouse=0;busy=0;video=vmem;memset(vmem,0x55,sizeof vmem);dlbox("Download");dlknown=1;dltotal=400000;dlbytes=12000;dlprogress(0);assert(modal);
#ifdef LW_GUI
for(i=0;i<80;i++)assert(vmem[voff(i,0)]==0x55);assert(vmem[voff(0,dy*8)]==0x55&&vmem[voff(79,dy*8)]==0x55);
#else
for(i=0;i<160;i++)assert(vmem[i]==0x55);assert(vmem[dy*160]==0x55&&vmem[dy*160+158]==0x55);
#endif
modal=0;keys="abc\bde\r";assert(editfield(11,0,69,0,s,sizeof s)&&!strcmp(s,"abde"));keys="abcdefghijklmnop\b\bZ\r";assert(editfield(10,0,8,0,s,sizeof s)&&!strcmp(s,"abcdefghijklmnZ"));puts("PASS modal rectangle preserves outside pixels, progress remains modal, incremental URL edit/backspace/horizontal scroll");}
int main(void){unsigned i,m,p;LWRow r;unsigned long expected;video=vmem;
#ifdef LW_GUI
font=fmem;
#endif
storetests();modaltests();
#ifdef LW_GUI
cursortests();
#ifdef LW_VBE
vbetests();
#endif
#else
{unsigned i;screenrows=50;mx=17;my=399;memset(vmem,0x5a,sizeof vmem);cursorflip();i=(49*80+2)*2+1;assert(vmem[i]==(0x5a^0x77));cursorflip();assert(vmem[i]==0x5a);puts("PASS native text cursor attribute restore");}
#endif
adapter=CGA;screenrows=25;spacing=0;applyprefs();ws_init(&page,WS_RAM);ws_init(&urls,WS_RAM);links=3;for(i=0;i<80;i++){memset(&r,0,sizeof r);strcpy(r.text,"line");if(i==2||i==3)r.link=1;else if(i==45)r.link=2;else if(i==60||i==61){r.link=3;r.style=LW_FORM;}assert(emit(0,&r));}assert(linkhit(16,BODY_Y+2*pitch+1));assert(!linkhit(50,BODY_Y+2*pitch+1));assert(!linkhit(16,BODY_Y+1));focusnext(0);assert(focus==2);focusnext(0);assert(focus==45&&top==45-VROWS+1);focusnext(0);assert(focus==60);focusnext(0);assert(focus==61);focusnext(0);assert(focus==2&&top==2);focusnext(1);assert(focus==61);focusnext(1);assert(focus==60);focusnext(1);assert(focus==45);focusnext(1);assert(focus==3);for(m=0;m<4;m++){adapter=m;
#ifdef LW_GUI
screenrows=m==0?25:m==3?60:43;
#else
screenrows=m==0?25:m==1?28:m==2?43:50;
#endif
for(p=0;p<4;p++){spacing=p;applyprefs();
#ifdef LW_GUI
assert(pitch==(p==1?8:p==2?10:p==3?12:m>=2?10:8));
#else
assert(pitch==8);
#endif
assert(BODY_Y+VROWS*pitch<=BODY_END);assert(BODY_END-(BODY_Y+VROWS*pitch)<pitch);top=0;painted=0;paint();scroll(1);paint();scroll(-1);paint();}}
#ifndef LW_GUI
textmono=1;theme=1;top=0;painted=0;paint();assert(vmem[3*160+2]=='l');assert(vmem[3*160+3]==7);assert(vmem[0]=='U'&&vmem[1]==0x70);scroll(1);paint();assert(vmem[3*160+2]=='l');monoplain=1;painted=0;paint();for(i=0;i<screenrows*80;i++)assert(vmem[i*2+1]==7);mouse=1;mx=10;my=32;mouseshow();for(i=0;i<screenrows*80;i++)assert(vmem[i*2+1]==7);mousehide();mouse=0;monoplain=0;textmono=0;painted=0;paint();assert(vmem[1]==0x1f);puts("PASS text-mode character/attribute writes, mono/colour, 25/28/43/50 row bounds and scrolling");
#endif
spacing=3;linkcolour=9;headcolour=4;formcolour=2;theme=1;cursize=0;speed=2;cachemode=1;netlog=1;assert(saveprefs());spacing=0;linkcolour=0;theme=0;cursize=1;speed=1;cachemode=0;netlog=0;readprefs();assert(spacing==3&&linkcolour==9&&theme==1&&cursize==0&&speed==2&&cachemode==1&&netlog==1);remove(PREF_FILE);release();cachemode=WS_RAM;netlog=0;assert(load_page("http://example.org/"));assert(rows>=2500&&links==2500&&ws_ram>65536UL&&ws_peak>=ws_ram&&!page.spill&&!urls.spill&&!raw.spill&&!ws_disk&&!ws_read);{char u[LW_URL];assert(getlink(2499UL*(strlen("next.htm")+1)+1,u)&&!strcmp(u,"next.htm"));assert(urls.size==2500UL*(strlen("next.htm")+1));}downloadtests();release();assert(!ws_ram);ws_init(&page,WS_RAM);ws_init(&spans,WS_RAM);ws_init(&urls,WS_RAM);memset(&r,0,sizeof r);strcpy(r.text,"a link b link c");r.count=5;r.spans[0].start=0;r.spans[1].start=2;r.spans[1].link=addlink(0,"a.htm");r.spans[1].style=LW_LINK;r.spans[2].start=6;r.spans[3].start=9;r.spans[3].link=addlink(0,"b.htm");r.spans[3].style=LW_LINK;r.spans[4].start=13;assert(emit(0,&r));assert(linkhit(3*8,BODY_Y+1)&&!linkhit(7*8,BODY_Y+1)&&linkhit(10*8,BODY_Y+1));focusnext(0);assert(focus==0&&focuscol==2);focusnext(0);assert(focus==0&&focuscol==9);focusnext(1);assert(focus==0&&focuscol==2);release();assert(!ws_ram);puts("PASS two distinct links on one row, precise hit test and Tab/Shift+Tab");puts("PASS full mock HTTP body -> segmented RAM -> parser -> rows and links, zero temporary I/O");puts("PASS frontend focus order, form stops, wrapping, auto-scroll, row pitches, paint/scroll bounds and INI roundtrip (host stubs)");return 0;}
