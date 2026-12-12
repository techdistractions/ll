/* Shared native DOS socket engine, same imported RS2NET/AUAT/Ethernet source
 * as LLWSHELL. HTTP is a separate consumer; it does not send AUAT frames. */
#include "CORE.c"
/* Read only the two utility-specific settings that DOS AGENT ignores.
 * Use exactly the same resolved LL.INI as core_config. */
static u32 http_max;
static int util_options(void){int f,n,sec=0;char *s,*e,*v;u16 kb;u8 d[4];copy(d,gate,4);http_max=16777216UL;
 f=plat_open(ll_masterpath);if(f<0)return 0;n=plat_read(f,inibuf,sizeof(inibuf)-1);plat_close(f);if(n<=0||n==sizeof(inibuf)-1)return 0;inibuf[n]=0;s=inibuf;
 while(*s){e=s;while(*e&&*e!='\r'&&*e!='\n')e++;if(*e)*e++=0;if(same(s,"[NETWORK]"))sec=1;else if(same(s,"[GET]"))sec=2;else if(*s=='[')sec=0;else if(*s&&*s!=';'&&*s!='#'){v=s;while(*v&&*v!='=')v++;if(*v){*v++=0;if(sec==1&&same(s,"DNS")){if(!addr(v,d))return 0;}else if(sec==2&&same(s,"MAXKB")){if(!number(v,&kb,0)||!kb)return 0;http_max=(u32)kb<<10;}}}s=e;}
 copy(netstate+4008,d,4);return 1;}
/* Boot explicitly selects a dedicated, disconnected RS2WIFI modem, no INI.
 * GET uses the qualified full LL.INI and retains all four NIC choices. */
int util_open(const char*dest,u16 tcpport,int boot,u16 com,u16 baud){unsigned n=slen(dest);fault.valid=0;if(!n||n>253||!tcpport)return 0;
 if(boot){if(com<1||com>2||(baud!=1200&&baud!=2400&&baud!=4800&&baud!=9600&&baud!=19200&&baud!=38400))return 0;nictype=3;rs_com=com;rs_baud=baud;rs_pace=4;timeout=540;configured_pace=rs_pace;http_max=16777216UL;zero(netstate,sizeof(netstate));}
 else{if(!core_config())return 0;
 #include "DOSSETUP.H"
 if(!util_options())return 0;}
 activity_tx=activity_rx=0;has_prefetch=empty_wait=0;set16(netstate+4,tcpport);set16(netstate+18,n);copy(netstate+20,dest,n);netstate[20+n]=0;
 if(nictype==3?rs_open_socket(dest,tcpport,timeout):net_open()){gui_neterror=get16(netstate+3884);core_capture_failure();backend_close();return 0;}return 1;}
int util_send(const void*p,unsigned n){return backend_send(p,n)==0;}
int util_recv(void*p,unsigned n){return backend_recv(p,n);}
void util_close(void){core_capture_failure();backend_close();}
u16 util_timeout(void){return timeout;}
u32 util_limit(void){return http_max;}
