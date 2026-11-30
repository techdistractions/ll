/* Win16 platform adapter for the DOS Lite Link engine. All protocol and
 * serial transport functions are compiled from the developer's DOS tree.
 * All path-based I/O is absolute; do not change the Windows current drive,
 * directory or DTA. No UI calls while a modem packet is arriving. */
#include "AU.H"
#if !defined(HOST_TEST)
typedef char check_8086_abi[(sizeof(int)==2 && sizeof(void*)==2 && sizeof(long)==4)?1:-1];
#endif
u8 netstate[5120];
#ifdef HOST_TEST
#define __cdecl
#endif
extern int __cdecl net_open(void);
extern int __cdecl net_send(const void*,unsigned);
extern int __cdecl net_recv(void*,unsigned);
extern void __cdecl net_close(void);
extern u16 __cdecl net_ticks(void);
#ifndef HOST_TEST
#include "PLATFORM.H"
#endif
extern int plat_cwd(char*);
extern int plat_open(const char*),plat_create(const char*),plat_read(int,void*,unsigned),plat_write(int,const void*,unsigned),plat_close(int),plat_delete(const char*),plat_rename(const char*,const char*),plat_attr(const char*);
extern u8 plat_in(u16);
extern void plat_out(u16,u8);
extern u16 plat_biosbase(u16);
extern char exepath[128],localdir[256],rootcfg[64],hostname[16];
extern u16 hostport,timeout_ticks;
extern u8 gui_payload[512];
extern u16 gui_plen,gui_statuscode,gui_neterror;
static int last_file_status;
static u16 manager_mode=1;
#include "DOSGLOBALS.H"
static char full1[272],full2[272];
static int pathbuild(char*out,const char*leaf){unsigned n=slen(localdir);if(!*leaf||n+slen(leaf)>=272)return 0;textcopy(out,localdir);textcopy(out+n,leaf);return 1;}
static int dopen(const char*s){return pathbuild(full1,s)?plat_open(full1):-1;}
static int dcreate(const char*s){return pathbuild(full1,s)?plat_create(full1):-1;}
static int dread(int f,void*p,unsigned n){return plat_read(f,p,n);}
static int dwrite(int f,const void*p,unsigned n){return plat_write(f,p,n);}
static int dclose(int f){return plat_close(f);}
static int ddelete(const char*s){return pathbuild(full1,s)?plat_delete(full1):-1;}
static int drename(const char*s,const char*d){if(!pathbuild(full1,s)||!pathbuild(full2,d)||plat_attr(full2)>=0)return -1;return plat_rename(full1,full2);}
static void logline(const char*s){(void)s;}
static void lognum(const char*s,u16 n){(void)s;(void)n;}
/* Suppress DOS screen rendering, not any transfer checks. */
static void screenline(const char*s){(void)s;}
static void screenerror(const char*s,u16 code){(void)s;(void)code;}
#if !defined(HOST_TEST) || defined(LLWIN_UI_TEST)
extern void gui_progress(const char*,const char*,u32,u32);
static void transferstatus(const char*v,const char*s,u32 done,u32 total){gui_progress(v,s,done,total);}
#else
static void transferstatus(const char*v,const char*s,u32 done,u32 total){(void)v;(void)s;(void)done;(void)total;}
#endif
#include "DOSCONFIG.H"
static char ll_masterpath[272];
/* CURDIR, EXE directory, Windows directory. Do not change DOS CWD. */
#ifndef HOST_TEST
#include <windows.h>
typedef UINT (FAR PASCAL *LL_WINDIR)(LPSTR,UINT);
static int ll_windows_dir(char *p){HMODULE h=GetModuleHandle("KERNEL");LL_WINDIR fn;unsigned n;if(!h)return 0;fn=(LL_WINDIR)GetProcAddress(h,"GETWINDOWSDIRECTORY");if(fn){n=fn(p,256);if(n&&n<255){if(p[n-1]!='\\'){p[n++]='\\';p[n]=0;}return 1;}}n=GetModuleFileName(h,p,256);if(!n||n>=256)return 0;while(n&&p[n-1]!='\\')n--;p[n]=0;return n!=0;}
#endif
static int ll_try_ini(const char *dir){unsigned n=slen(dir);int f;if(!n||n+7>=sizeof(ll_masterpath))return -1;textcopy(ll_masterpath,dir);textcopy(ll_masterpath+n,"LL.INI");f=plat_open(ll_masterpath);return f;}
static int ll_open_master(void){int f;char cwdpath[256];if(plat_cwd(cwdpath)){f=ll_try_ini(cwdpath);if(f>=0)return f;}f=ll_try_ini(exepath);if(f>=0)return f;
#ifndef HOST_TEST
 if(ll_windows_dir(cwdpath)){f=ll_try_ini(cwdpath);if(f>=0)return f;}
#endif
 ll_masterpath[0]=0;return -1;}
const char *core_ini_path(void){return ll_masterpath;}
#ifdef HOST_TEST
static u8 rs_in(u16 p){return plat_in(p);}
static void rs_out(u16 p,u8 v){plat_out(p,v);}
static u16 rs_biosbase(u16 i){return plat_biosbase(i);}
#endif
/* Hooks supplied by DOS AGENT/UI in the original build. During the first
 * Windows qualification keep calls non-reentrant, especially between UART
 * bytes. A later cooperative boundary can dispatch safe paint/input work. */
#define RS2_ERROR_HOOK(code) set16(netstate+3884,(u16)(code))
static int rs_ui_wait(void){return 0;}
#if !defined(HOST_TEST) || defined(LLWIN_UI_TEST)
extern void gui_wire_boundary(void);
static int rs_ui_boundary(void){gui_wire_boundary();return 0;}
#else
static int rs_ui_boundary(void){return 0;}
#endif
static void ui_idle(void){}
#if !defined(HOST_TEST) || defined(LLWIN_BUFFERED)
#include "WINCOMM.H"
#include "DOSRSWIN.H"
#else
#include "DOSRS.H"
#endif
#undef RS2_ERROR_HOOK
/* b10: use the original DOS PACE exactly. b09's 16 ms floor slowed
 * the listing and did not prevent the host heartbeat timeout. */
static u16 configured_pace;
static struct {
 int valid; const char *phase;
 u16 code,lsr,com,baud,pace,requested,tx,rx,pulls,empty,expected,got,comm_error;
 char line[96];
} fault;
/* Capture in RAM before close can replace phase or status. No DOS/USER calls. */
void core_capture_failure(void){
 fault.valid=nictype==3;
 if(!fault.valid)return;
 #if !defined(HOST_TEST) || defined(LLWIN_BUFFERED)
 fault.comm_error=win_comm_error;
#else
 fault.comm_error=0;
#endif
 fault.phase=rs_phase;fault.code=rs_code;fault.lsr=rs_lsr;
 fault.com=rs_com;fault.baud=rs_baud;fault.pace=rs_pace;fault.requested=configured_pace;
 fault.tx=rs_txbytes;fault.rx=rs_rxbytes;fault.pulls=rs_pulls;fault.empty=rs_empty;
 fault.expected=rs_expected;fault.got=rs_got;textcopy(fault.line,rs_line);
}
static void diagtext(int f,const char*s){plat_write(f,s,slen(s));}
static void diagline(int f,const char*s){diagtext(f,s);diagtext(f,"\r\n");}
static void diagnum(int f,const char*s,u16 n){char b[6];unsigned i=5;b[i]=0;do{b[--i]=(char)('0'+n%10);n/=10;}while(n);diagtext(f,s);diagline(f,b+i);}
/* Called after transport teardown; never service disk or GUI during UART RX. */
void core_dump_failure(int f){
 if(!fault.valid)return;
 diagline(f,"RS2WIFI diagnostics (captured before close)");
#if !defined(HOST_TEST) || defined(LLWIN_BUFFERED)
 diagline(f,"Transport: buffered Win16 COMM");
#endif
 diagtext(f,"Phase: ");diagline(f,fault.phase?fault.phase:"not started");
 diagnum(f,"COMM driver error (decimal): ",fault.comm_error);diagnum(f,"Code: ",fault.code);diagnum(f,"UART LSR (decimal): ",fault.lsr);
 if(fault.lsr&2)diagline(f,"LSR: overrun");
 if(fault.lsr&4)diagline(f,"LSR: parity error");
 if(fault.lsr&8)diagline(f,"LSR: framing error");
 if(fault.lsr&16)diagline(f,"LSR: break indication");
 diagnum(f,"COM: ",fault.com);diagnum(f,"Baud: ",fault.baud);
 diagnum(f,"INI PACE (ms): ",fault.requested);diagnum(f,"Windows ATS44 PACE (ms): ",fault.pace);
 diagnum(f,"TX payload bytes: ",fault.tx);diagnum(f,"RX payload bytes: ",fault.rx);
 diagnum(f,"Pull requests: ",fault.pulls);diagnum(f,"Empty packets: ",fault.empty);
 diagnum(f,"Packet expected: ",fault.expected);diagnum(f,"Packet received: ",fault.got);
 diagtext(f,"Last modem line: ");diagline(f,fault.line);
}

/* Original DOS agent dispatches NIC=RS2WIFI to its serial socket routines.
 * The native Ethernet wrappers remain unchanged for all other NIC types. */
static int backend_open(void){return nictype==3?rs_open_socket(host,port,timeout):net_open();}
static u16 activity_tx,activity_rx;
void core_activity(u16*tx,u16*rx){*tx=nictype==3?rs_txbytes:activity_tx;*rx=nictype==3?rs_rxbytes:activity_rx;}
static int backend_send(const void*p,unsigned n){int r=nictype==3?rs_send(p,n):net_send(p,n);if(!r){activity_tx+=(u16)n;if(nictype!=3)rs_ui_boundary();}return r;}
static int backend_recv(void*p,unsigned n){int r=nictype==3?rs_recv(p,n):net_recv(p,n);if(r>0){activity_rx+=(u16)r;if(nictype!=3)rs_ui_boundary();}return r;}
static void backend_close(void){if(nictype==3)rs_close();else net_close();}
/* Adapter for the GUI's foreground network loop: pull a single byte using the original
 * DOS transport; then hand it back to the unmodified DOS exact-read loop.
 * It never performs an extra modem pull while cached bytes remain. */
static u8 prefetched,has_prefetch,empty_wait;
static u16 empty_tick;
/* Match the DOS foreground idle rule: after a complete empty modem pull,
 * wait one BIOS tick before pulling again. No wait after a nonempty pull.
 * The window message loop can service UI in that interval. Ethernet is not
 * rate limited, and cached modem/frame bytes are never delayed. */
int core_poll_due(void){return nictype!=3||has_prefetch||!empty_wait||(u16)(net_ticks()-empty_tick)>=1;}
static int adapter_recv(void*p,unsigned n){if(!n)return 0;if(has_prefetch){*(u8*)p=prefetched;has_prefetch=0;return 1;}return backend_recv(p,n);}
#undef net_recv
#define net_recv adapter_recv
#define net_send backend_send
#define LITELINK 1
#include "../SHARED/LLFLOW.H"
static int llflow_enabled;
void core_flow_set(int on){llflow_enabled=on;}
#include "DOSENGINE.H"
#undef net_send
#undef net_recv
int core_config(void){
 /* Re-read the same file on Connect. Restore defaults before the DOS parser. */
 fault.valid=0;configured_pace=0;nictype=macmode=macformat_seen=allowrun=jobmem=0;idport=0x110;timeout=retries=retryticks=port=nic=0;transferblock=BLOCK;host[0]=root[0]=request[0]=macoverride[0]=0;manager_mode=1;rs_com=2;rs_baud=9600;rs_pace=4;
 if(!config()||!root[0]||!host[0]||!port||!timeout)return 0;
 configured_pace=rs_pace;
 textcopy(rootcfg,root);textcopy(hostname,host);hostport=port;timeout_ticks=timeout;return 1;
}
int core_connect(void){llflow_enabled=0;activity_tx=activity_rx=0;has_prefetch=empty_wait=0;txid=rxid=0;plen=0;
#include "DOSSETUP.H"
 {int r=backend_open();gui_neterror=get16(netstate+3884);return r;}}
static int close_retry_safe;
void core_disconnect(void){const char*phase=rs_phase;u16 code=rs_code;int fault_before=rs_fault;
 backend_close();has_prefetch=empty_wait=0;
 /* A new error during close is not the same as the original safe failure.
  * Do not automatically reconnect if teardown itself lost serial framing. */
 close_retry_safe=nictype!=3||!rs_fault||(fault_before&&phase==rs_phase&&code==rs_code);
}
int core_close_retry_safe(void){return close_retry_safe;}
int core_poll(void){int n;if(has_prefetch)return 1;if(!core_poll_due())return 0;
 n=backend_recv(&prefetched,1);if(n>0)has_prefetch=1;
 empty_wait=(nictype==3&&n==0);if(empty_wait)empty_tick=net_ticks();
 gui_neterror=get16(netstate+3884);return n;}
int core_frameout(unsigned k,const void*p,unsigned n){int r=frameout((u8)k,p,n);gui_neterror=get16(netstate+3884);return r;}
int core_framein(void){int k=framein();gui_neterror=get16(netstate+3884);if(k>=0){gui_plen=plen;copy(gui_payload,payload,plen);}return k;}
int core_valid(const char*s){return valid(s);}
int core_send(const char*s){int r=sendfile(s);gui_statuscode=last_file_status;gui_neterror=get16(netstate+3884);return r;}
int core_receive(void){int r=recvfile();gui_statuscode=last_file_status;gui_neterror=get16(netstate+3884);return r;}

/* A reconnect starts a new AUAT session. Only retry when the modem is
 * known to be at a command boundary; a UART fault or partial binary reply
 * may leave it in data mode. Never send AT commands into that state. */
int core_reconnect_safe(void){
 if(nictype!=3)return 1;
 if(!rs_on)return 0;
 if(!rs_fault||rs_abort_safe)return 1;
 return rs_code==806&&same(rs_line,"ERROR")&&rs_phase&&
  (same(rs_phase,"ATT response")||same(rs_phase,"TCP connect"));
}
u16 core_retry_count(void){return retries>3?3:retries;}
u16 core_retry_delay(void){return retryticks<18?18:retryticks;}
u16 core_idle_limit(void){return nictype==3?RS_IDLE_TICKS:timeout;}

/* Report the selected transport after a completed transfer. */
const char* core_transport_name(void){return nictype==3?"RS2WIFI":nictype==2?"3C509":nictype==1?"PICOMEM":"NE2000";}
u16 core_transport_baud(void){return nictype==3?rs_baud:0;}

/* Terminal borrows the same COMM adapter only while shell is offline. */
#ifndef HOST_TEST
int core_terminal_open(void){return nictype==3&&win_comm_open(rs_com,rs_baud);}
int core_terminal_read(u8*p,unsigned n){return win_comm_read(p,n);}
int core_terminal_write(u8 c){return win_comm_write(c);}
void core_terminal_close(void){win_comm_close();}
u16 core_terminal_com(void){return rs_com;}
u16 core_terminal_error(void){return win_comm_error;}
#endif
