/* Standalone DOS network utility. Same native/serial code as LLD,
 * but NO AGENT.OBJ or shell video, queue or file-transfer implementation.
 * LLD_FULL selects the existing shared config and foreground RS2 runtime.
 */
#define LLD_FULL 1
#define LL_RS2_UTIL 1
#include "LL/COMMON.C"
#include "../SHARED/LLVER.H"
#include "LLNETCLI.H"
u8 netstate[5120];
u16 lld_diag_active;
int lld_shell_mode;
char lld_ini[4096];
u8 lld_filebuf[512];
LldModeScratch lld_scratch;
/* RSUTIL uses these only in shell mode, which is never enabled here. */
void lld_shell_log(const char*s){(void)s;}
void lld_shell_logn(const char*s,u16 n){(void)s;(void)n;}
int lld_shell_wait(void){return 0;}
int lld_shell_boundary(void){return 0;}
void __cdecl ll_ui_idle(void){}
void lld_decimal(char*s,u32 n){static const u32 p[]={1000000000UL,100000000UL,10000000UL,1000000UL,100000UL,10000UL,1000UL,100UL,10UL,1UL};unsigned i;int started=0;char c;s+=len(s);for(i=0;i<10;i++){c='0';while(n>=p[i]){n-=p[i];c++;}if(c!='0'||started||i==9){*s++=c;started=1;}}*s=0;}
#define ll_main lld_time
#include "LL/TIME.C"
#undef ll_main
#define ll_main lld_nic
#include "LL/NIC.C"
#undef ll_main
/* NETDIAG reparses the PSP tail internally. Normalize its command only;
 * leave arguments (including /SAVE and paths) byte-for-byte unchanged. */
static void net_diag_args(void){args();if(ac&&av[0][0]=='/')av[0]++;}
#define args net_diag_args
#define outputname diag_outputname
#define sendstr diag_sendstr
#include "DIAG/RSENTRY.C"
#undef outputname
#undef sendstr
#undef args
#include "LL/LOOKUP.H"
#include "LL/TFTP.H"

static void net_help(void){say("Lite Link LLDNET " LL_VERSION " - DOS network utilities");say("/NIC | /TIME [/CHECK|/SET] | /NTP [/CHECK|/SET]");say("/PING host | /ARP host | /TCP host port | /MAC | /LOOP");say("/PROBE [/SAVE] | /INFO | /WIFI | /SPEED url | /GET url [file]");say("/FINGER [USER]@HOST [PORT] | /WHOIS QUERY [SERVER [PORT]]");say("/TFTP GET|PUT HOST FILE [OTHERFILE [PORT]]");say("/DIAG [command] also accepted. Commands depend on the adapter.");say("LLD handles file transfers. LLDTERM is the serial terminal.");say("ERRORLEVEL 0 success, nonzero failure.");}
int __cdecl lld_main(void){int mode;args();mode=llnet_select(ac,av,lld_extra);if(mode==LLNET_HELP||mode==LLNET_BAD){net_help();return mode==LLNET_HELP?0:2;}lld_skip=1;switch(mode){case LLNET_TIME:return lld_time();case LLNET_NIC:return lld_nic();case LLNET_DIAG:case LLNET_DIRECT:lld_diag_active=1;if(mode==LLNET_DIRECT)lld_skip=0;return diag_main();case LLNET_FINGER:return lookup_main(1);case LLNET_WHOIS:return lookup_main(0);case LLNET_TFTP:return tftp_main();}return 2;}
