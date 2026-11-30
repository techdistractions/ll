/* LLPUT, shell-independent DOS HTTP uploader. Same LL.INI and native NICs as LLGET. */
#define LL_RS2_UTIL 1
#include "COMMON.C"
#include "../../SHARED/LLVER.H"
static int pp_openfile(const char*s){return op(s);}
static int pp_readfile(int f,void*p,unsigned n){return rd(f,p,n);}
static int pp_closefile(int f){return cl(f);}
static int pp_connect(const char*s,unsigned p){cp(host,s);port=p;setup();if(nictype==3){if(!rs_open_socket(host,port,(u16)(timeout*18)))return 1;rs_report();rs_util_close();return 0;}if(net_open()==0)return 1;net_close();return 0;}
static int pp_send(const void*p,unsigned n){return (nictype==3?rs_send(p,n):net_send(p,n))==0;}
static int pp_recv(void*p,unsigned n){u16 t=net_ticks();int r;do{r=nictype==3?rs_recv(p,n):net_recv(p,n);if(r)return r;}while((u16)(net_ticks()-t)<timeout*18);return -1;}
static void pp_disconnect(void){if(nictype==3)rs_util_close();else net_close();}
static void pp_progress(u32 n){if(!(n&8191UL))val("Sent bytes=",n);}
static void pp_complete(u32 n,const char*crc){val("Verified bytes=",n);cp(line,"CRC32=");cp(line+len(line),crc);say(line);}
#include "../../SHARED/LLPUT.H"
int __cdecl ll_main(void){const char*err;int ok=0;args();lf=logopen("LLPUT.LOG");if(lf<0)lf=create("LLPUT.LOG");if(lf>=0)seekend(lf);say("Lite Link LLPUT " LL_VERSION " - HTTP upload");if(ac!=2){LLD_FAIL(2);say("Usage: LLPUT FILE HTTP://HOST:8000/FILE");goto end;}if(ieq(av[0],"LLPUT.LOG")){LLD_FAIL(2);say("Cannot upload active log");goto end;}if(!config()){LLD_FAIL(3);say("Invalid/missing LL.INI");goto end;}err=pp_upload(av[0],av[1],limit>16777216UL?16777216UL:limit);if(err){say(err);if(eq(err,"Invalid HTTP URL"))LLD_FAIL(2);else if(eq(err,"Cannot read source")||eq(err,"File exceeds upload limit")||eq(err,"Source close failed"))LLD_FAIL(6);else if(eq(err,"Source changed during upload"))LLD_FAIL(8);else if(eq(err,"Network open failed"))LLD_FAIL(4);}else ok=1;
 end:say(ok?"LLPUT PASS":"LLPUT FAIL");if(lf>=0)cl(lf);return LLD_RESULT(ok);}
