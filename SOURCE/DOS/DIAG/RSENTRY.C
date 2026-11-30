#include "../../SHARED/LLVER.H"
/* Lite Link 0.0.15.12: keep the existing Ethernet diagnostic implementation
 * intact. The serial route uses the W010 common config and socket engine. */
#define LL_RS2_UTIL 1
#define diag_main ethernet_diag_main
#include "NETDIAG.C"
#undef diag_main
#include "RSDIAG.H"
int __cdecl diag_main(void)
{
 int configured, probe;
 args();
 probe=ac&&ieq(av[0],"PROBE");
 configured=config();
#ifdef LLD_FULL
 if(!probe&&!configured){say("Invalid/missing LL.INI; no adapter operation.");return 3;}
#endif
 if(!probe&&nictype!=3){ac=0;return ethernet_diag_main();}
 lf=logopen("NETDIAG.LOG");if(lf<0)lf=create("NETDIAG.LOG");if(lf>=0)seekend(lf);
 say("Lite Link NETDIAG " LL_VERSION " - RS2WIFI");
 return nd_run(configured,probe);
}
