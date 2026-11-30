#include "../../SHARED/LLVER.H"
/* W010 RS2WIFI utility integration */
/* Hardware-only native probe. No socket/ARP operation, resident memory or IRQ. */
#define LL_RS2_UTIL 1
#include "COMMON.C"
extern int __cdecl ll_nic_open(void);extern void __cdecl ll_nic_close(void);
int __cdecl ll_main(void){int result;lf=logopen("LLNIC.LOG");if(lf<0)lf=create("LLNIC.LOG");if(lf>=0)seekend(lf);
 say("LiteLink LLNIC " LL_VERSION " - hardware initialization probe");args();if(ac||!config()){LLD_FAIL(ac?2:3);say("LLNIC FAIL: use LLNIC with a valid LL.INI; no hardware operation.");if(lf>=0)cl(lf);return LLD_RESULT(0);}
 if(nictype==3){result=rs_probe()?0:1;say(result?"LLNIC FAIL":"LLNIC RS2WIFI modem and nonzero IP PASS; Internet reachability not tested.");if(lf>=0)cl(lf);return result;}setup();result=ll_nic_open();val("NIC open result=",result);nic_report();ll_nic_close();say("NIC closed; probe process now exits completely.");say(result?"LLNIC FAIL":"LLNIC hardware initialization PASS; network reachability not tested.");if(lf>=0)cl(lf);return result?1:0;}
