/* LL3 b30 DOS adapter, directly compiling the parent tree's LLD config,
 * RS2NET transport and socket utilities. No LLD.EXE invocation. */
#include <dos.h>
#include <stdio.h>
#include <string.h>
#include "../SHARED/LLHTTP.H"
#include "WEBNET.H"
#define LLD_FULL 1
#define LL_RS2_UTIL 1
#include "LL/COMMON.C"
u8 netstate[5120];
u16 lld_diag_active;
int lld_shell_mode;
char lld_ini[4096];
void lld_shell_log(const char *s){(void)s;}
void lld_shell_logn(const char *s,u16 n){(void)s;(void)n;}
int lld_shell_wait(void){return 0;}
int lld_shell_boundary(void){return 0;}
void __cdecl ll_ui_idle(void){}
/* ll_getpsp is supplied by WEBNET.ASM; no private CRT symbol. */
void lld_decimal(char *s,u32 n){char b[12];unsigned i=0,j=len(s);do{b[i++]=(char)('0'+n%10);n/=10;}while(n);while(i)s[j++]=b[--i];s[j]=0;}
/* DOS handle-level redirect, because COMMON.C logs via INT 21h, not stdio.
 * Save and restore stderr on every path; network logs must not touch CGA. */
static int duplicate(int);
#pragma aux duplicate="mov ah,45h" "int 21h" "jnc short D" "mov ax,-1" "D:" parm [bx] value [ax] modify [ax];
static int assign_handle(int,int);
#pragma aux assign_handle="mov ah,46h" "int 21h" "sbb ax,ax" parm [bx] [cx] value [ax] modify [ax];
static int active;
static int wopen(void *ctx,const char *h,unsigned p){(void)ctx;cp(host,h);port=(u16)p;setup();active=1;if(util_open()){val("Connect failure code=",word(3884));return 0;}return 1;}
static int wsend(void *ctx,const char *p,unsigned n){unsigned k;(void)ctx;while(n){k=n>256?256:n;if(util_send(p,k))return 0;p+=k;n-=k;}return 1;}
static int wread(void *ctx,char *p,unsigned n){u16 tick=net_ticks();int k;(void)ctx;if(n>blocksize)n=blocksize;for(;;){k=util_stream_recv(p,n);if(k)return k;if((u16)(net_ticks()-tick)>=timeout*18U){say("HTTP receive timeout.");return -2;}}}
static void wclose(void *ctx){(void)ctx;if(active){util_close();active=0;}}
static int nullopen(const char*);
#pragma aux nullopen="mov ax,3d01h" "int 21h" "jnc short N" "mov ax,-1" "N:" parm [dx] value [ax] modify [ax];
int web_fetch(const char *url,char *effective,LHWrite write,void *dest,char *err,int logging,LHGate gate){LHIO io;int saved,log,ok=0;static int configured;
strcpy(err,"Cannot open LLDWEB.LOG for diagnostics.");if(logging){log=logopen("LLDWEB.LOG");if(log<0)log=create("LLDWEB.LOG");if(log>=0)seekend(log);}else log=nullopen("NUL");if(log<0){strcpy(err,"Cannot redirect network diagnostics.");return 0;}saved=duplicate(2);if(saved<0){cl(log);return 0;}if(assign_handle(log,2)){cl(saved);cl(log);return 0;}cl(log);say("LLDWEB direct HTTP request:");say(url);
if(!configured){if(!config()){strcpy(err,"Invalid/missing LL.INI; check LL.INI / enable network log.");goto done;}configured=1;}io.ctx=0;io.open=wopen;io.send=wsend;io.read=wread;io.close=wclose;ok=lh_fetch_checked(&io,url,effective,write,dest,limit,err,gate);if(ok)say("HTTP body complete.");else say(err);
done:wclose(0);assign_handle(saved,2);cl(saved);return ok;}
