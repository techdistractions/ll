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
extern int __cdecl agent_main(void);
u16 lld_diag_active;
int lld_shell_mode;
char lld_ini[4096];
u8 lld_filebuf[512];
LldModeScratch lld_scratch;

static void lld_help(void){say("Lite Link LLD " LL_VERSION " - DOS file transfer shell");say("LLD [/SHELL] | /GET URL NEWFILE [/CRC32=hex] | /PUT FILE URL");say("Network utilities: LLDNET /? ; serial terminal: LLDTERM");say("ERRORLEVEL 0 success, nonzero failure.");}
int __cdecl lld_main(void){int mode;args();mode=lld_select(ac,av,lld_extra);if(mode==LLD_HELP||mode==LLD_BAD){lld_help();return mode==LLD_HELP?0:2;}lld_skip=1;switch(mode){case LLD_SHELL:{int r;lld_shell_mode=1;r=agent_main();return r==2?3:r;}case LLD_GET:return lld_get();case LLD_PUT:return lld_put();}return 2;}
