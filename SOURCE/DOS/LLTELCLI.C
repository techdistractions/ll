/* LLDTEL: standalone DOS text protocols. No shell or diagnostics linked. */
#define LLD_FULL 1
#define LL_RS2_UTIL 1
#include "LL/COMMON.C"
#include "../SHARED/LLVER.H"
#include "LLDCLI.H"
u8 netstate[5120];
u16 lld_diag_active;
int lld_shell_mode;
char lld_ini[4096];
/* No lld_scratch or shell buffers: neither is referenced by this target. */
void lld_shell_log(const char*s){(void)s;}
void lld_shell_logn(const char*s,u16 n){(void)s;(void)n;}
int lld_shell_wait(void){return 0;}
int lld_shell_boundary(void){return 0;}
void __cdecl ll_ui_idle(void){}
void lld_decimal(char*s,u32 n){char b[12];unsigned i=0,j=len(s);do{b[i++]=(char)('0'+n%10);n/=10;}while(n);while(i)s[j++]=b[--i];s[j]=0;}

static unsigned tel_key(void);
#pragma aux tel_key="mov ah,1" "int 16h" "jz short NO_KEY" "xor ah,ah" "int 16h" "jmp short DONE_KEY" "NO_KEY:" "xor ax,ax" "DONE_KEY:" value [ax] modify [ax];
static u8 tel_rx[256],tel_out[256];static unsigned tel_used;static int tel_iofail;
#include "LL/TELVIDEO.H"
#include "LL/TELANSIUI.H"
static int tc_send(const void*p,unsigned n){return util_send(p,n);}
static int tel_flush(void){int r;if(ansi_active){tel_ansi_flush();return 0;}if(!tel_used)return 0;r=wr(1,tel_out,tel_used);if(r!=(int)tel_used){tel_iofail=1;return -1;}tel_used=0;return 0;}
static int tc_output(u8 c){if(ansi_active){ta_feed(&ta,c);return 0;}/* Keep network data out of ANSI escape/control paths. */
 if((c<32&&c!=8&&c!=9&&c!=10&&c!=13)||c>126)c='?';tel_out[tel_used++]=c;if(tel_used==sizeof(tel_out))return tel_flush();return 0;}
#include "LL/TELCORE.H"
static void tel_help(void){say("Lite Link LLDTEL " LL_VERSION " - DOS Telnet / Gopher");say("LLDTEL /TELNET HOST [PORT]         ANSI text, F10 disconnects");say("LLDTEL /TELNETRAW HOST [PORT]      Original plain NVT text");say("LLDTEL /GOPHER HOST [SELECTOR [PORT]]  Interactive browser");say("LLDTEL /GOPHERRAW HOST [SELECTOR [PORT]]  Raw text/menu");say("LLDTEL /GOPHERGET HOST SELECTOR NEWFILE [PORT]");say("Use - for an empty Gopher selector. No spaces in arguments.");say("Plain TCP; no TLS. Basic ANSI, not full VT100 emulation.");}
static int tel_extended(unsigned k){const char*s=0;switch(k>>8){case 0x48:s="\033[A";break;case 0x50:s="\033[B";break;case 0x4d:s="\033[C";break;case 0x4b:s="\033[D";break;case 0x47:s="\033[H";break;case 0x4f:s="\033[F";break;case 0x53:s="\033[3~";break;}return s?tc_send(s,len(s)):0;}
static int tel_session(int raw){TelState t={0};int n,rc=5;unsigned i,k;say("Connected. F10 disconnects.");if(!raw&&tel_ansi_start())t.terminal=1;for(;;){k=tel_key();if(k==0x4400U){rc=0;break;}if((k&255)&&tc_key(&t,(u8)k))break;if(k&&!(k&255)&&t.terminal&&tel_extended(k))break;if(tel_flush()){rc=6;break;}n=util_stream_recv(tel_rx,sizeof(tel_rx));if(n<0){if(n==-1&&t.state==0)rc=0;break;}for(i=0;i<(unsigned)n;i++)if(tc_feed(&t,tel_rx[i]))goto end;if(tel_flush()){rc=6;break;}}
 end:if(tel_flush()||tel_iofail)rc=6;tel_ansi_end();say(rc?"\r\nTelnet incomplete/failed.":"\r\nTelnet disconnected.");return rc;}
static int gopher_session(int binary,const char*selector,int fd){GopherState g={1,0,0};unsigned i,nq;int n,rc=5;u16 tick;u32 total=0;nq=len(selector);cp(path,selector);path[nq++]='\r';path[nq++]='\n';if(util_send(path,nq))return 5;tick=net_ticks();for(;;){if(tel_key()==0x4400U)break;n=util_stream_recv(tel_rx,sizeof(tel_rx));if(n<0){if(n==-1&&(binary||g.done))rc=0;break;}if(!n){if((u16)(net_ticks()-tick)>=timeout*18U)break;continue;}tick=net_ticks();if(total+(unsigned)n>limit){rc=8;break;}total+=(unsigned)n;if(binary){if(wr(fd,tel_rx,(unsigned)n)!=n){rc=6;break;}}else{for(i=0;i<(unsigned)n;i++){if(gc_feed(&g,tel_rx[i]))return 6;if(g.done)break;}if(tel_flush())return 6;if(g.done){rc=0;break;}}}return rc;}
#include "LL/GOPHUI.H"
int __cdecl lld_main(void){int mode=0,rc=5,fd=-1,owned=0;u16 p=23;const char*verb,*selector="",*local=0;args();if(!ac){tel_help();return 0;}verb=lld_verb(av[0]);if(!lld_extra&&ac==1&&(lld_equal(verb,"?")||lld_equal(verb,"HELP"))){tel_help();return 0;}if(lld_equal(verb,"TELNET")||lld_equal(verb,"TELNETRAW")){if(lld_equal(verb,"TELNETRAW"))mode=4;if(ac<2||ac>3)goto syntax;if(ac==3&&(!number(av[2],&p,10)||!p))goto syntax;}else if(lld_equal(verb,"GOPHER")||lld_equal(verb,"GOPHERRAW")){mode=lld_equal(verb,"GOPHER")?3:1;p=70;if(ac<2||ac>4)goto syntax;if(ac>=3)selector=av[2];if(ac==4&&(!number(av[3],&p,10)||!p))goto syntax;}else if(lld_equal(verb,"GOPHERGET")){mode=2;p=70;if(ac<4||ac>5)goto syntax;selector=av[2];local=av[3];if(!gc_filename(local))goto syntax;if(ac==5&&(!number(av[4],&p,10)||!p))goto syntax;}else goto syntax;
 if(lld_extra||!rs_hostname(av[1])||!gc_selector(selector)||len(selector)+2>=sizeof(path))goto syntax;if(eq(selector,"-"))selector="";if(!config()){say("Invalid/missing LL.INI.");return 3;}if(mode==3)return gp_browser(av[1],selector,p);cp(host,av[1]);port=p;setup();if(mode==2){fd=create(local);if(fd<0){say("Cannot create new file.");return 6;}owned=1;}if(util_open()){val("Connect failure code=",word(3884));rc=4;goto done;}rc=(mode==1||mode==2)?gopher_session(mode==2,selector,fd):tel_session(mode==4);done:util_close();if(fd>=0&&cl(fd)<0&&!rc)rc=6;if(rc&&owned)del(local);if(mode==1||mode==2)say(rc?"Gopher incomplete/failed.":"Gopher PASS");return rc;
 syntax:tel_help();return 2;}
