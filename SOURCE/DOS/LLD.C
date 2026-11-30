/* One invocation, one mode. Utility code reuses COMMON.C exactly once.
 * The shell remains a separate translation unit; native netstate and ASM shared.
 */
#define LLD_FULL 1
#define LL_RS2_UTIL 1
#include "LL/COMMON.C"
#include "../SHARED/LLVER.H"
#include "LLDCLI.H"
#define ll_main lld_get
#include "LL/GET.C"
#undef ll_main
#define ll_main lld_put
#include "LL/PUT.C"
#undef ll_main
#define ll_main lld_time
#include "LL/TIME.C"
#undef ll_main
#define ll_main lld_nic
#include "LL/NIC.C"
#undef ll_main
#define outputname diag_outputname
#define sendstr diag_sendstr
#include "DIAG/RSENTRY.C"
#undef outputname
#undef sendstr
extern int __cdecl agent_main(void);
u16 lld_diag_active;
int lld_shell_mode;
char lld_ini[4096];
u8 lld_filebuf[512];
LldModeScratch lld_scratch;
static unsigned lld_dosver(void);
#pragma aux lld_dosver="mov ah,30h" "int 21h" value [ax] modify [ax bx cx];
static unsigned lld_key(void);
#pragma aux lld_key="mov ah,1" "int 16h" "jz short N" "xor ah,ah" "int 16h" "jmp short E" "N:" "xor ax,ax" "E:" value [ax] modify [ax];
static void lld_tty(unsigned);
#pragma aux lld_tty="push bp" "mov ah,0eh" "mov bx,7" "int 10h" "pop bp" parm [ax] modify [ax bx];
/* Terminal uses the diagnostic UART owner; does not send modem configuration.
 * LLTERM.COM remains the tiny independent, direct-video option. */
static int lld_term(void){u16 c=2,b=9600,d,k,echo=0;int rc=0;args();if(ac&&(!number(av[0],&c,10)||c<1||c>4))return 2;if(ac>1&&!number(av[1],&b,10))return 2;d=nd_bauddiv(b);if(!d||b>38400U)return 2;if(!nd_uart(c,d))return 4;say("LLD " LL_VERSION " TERM: F2 ATE0, F3 echo, F10 exit");for(;;){int l=rs_collect();if(l<0){rc=1;break;}if(rs_head!=rs_tail){lld_tty(rs_queue[rs_tail]);rs_tail=(rs_tail+1)&63;}k=lld_key();if((k>>8)==0x44)break;if((k>>8)==0x3c){if(rs_text("ATE0")||rs_tx(13)){rc=5;break;}}else if((k>>8)==0x3d)echo=!echo;else if(k&255){if(rs_tx((u8)k)){rc=5;break;}if(echo)lld_tty(k&255);}}rs_close();return rc;}
static void lld_help(void){say("Lite Link LLD " LL_VERSION " - DOS networking suite");say("LLD [SHELL] | GET URL NEWFILE [/CRC32=hex] | PUT FILE URL");say("LLD TIME [/CHECK|/SET] | NIC | DIAG [command] | TERM [COM [BAUD]]");say("LLFS remains separate. ERRORLEVEL 0 success, nonzero failure.");}
int __cdecl lld_main(void){int mode;unsigned ver=lld_dosver();if((ver&255)<3||((ver&255)==3&&(ver>>8)<30)){say("LLD requires DOS 3.3 or later.");return 3;}args();mode=lld_select(ac,av,lld_extra);if(mode==LLD_HELP||mode==LLD_BAD){lld_help();return mode==LLD_HELP?0:2;}lld_skip=1;switch(mode){case LLD_SHELL:{int r;lld_shell_mode=1;r=agent_main();return r==2?3:r;}case LLD_GET:return lld_get();case LLD_PUT:return lld_put();case LLD_TIME:return lld_time();case LLD_NIC:return lld_nic();case LLD_DIAG:lld_diag_active=1;return diag_main();case LLD_TERM:return lld_term();}return 2;}
