/* W010 foreground utilities: the same RS2NET socket engine as LLShell.
 * Included after COMMON.C declarations. No persistent modem settings written. */
#ifdef LLD_FULL
static void logline(const char*s){if(lld_shell_mode)lld_shell_log(s);else say(s);}
static void lognum(const char*s,u16 n){if(lld_shell_mode)lld_shell_logn(s,n);else val(s,n);}
#else
static void logline(const char*s){say(s);}
static void lognum(const char*s,u16 n){val(s,n);}
#endif
static int same(const char*a,const char*b){return eq(a,b);}
/* RS2NET uses the agent's number convention: 0=decimal, 1=hex. */
static int rs_number(const char*s,u16*n,unsigned base){return number(s,n,base?16:10);}
#define number rs_number
#define RS2_ERROR_HOOK(code) put(3884,code)
#include "../RS2NET.H"
#undef number
#undef RS2_ERROR_HOOK
#ifdef LLD_FULL
static int rs_ui_wait(void){return lld_shell_mode&&lld_shell_wait();}
static int rs_ui_boundary(void){return lld_shell_mode&&lld_shell_boundary();}
#else
static int rs_ui_wait(void){return 0;}
static int rs_ui_boundary(void){return 0;}
#endif
static void rs_util_close(void){
 if(rs_on&&!rs_id&&!rs_fault){rs_closing=1;(void)rs_cmd("AT&K4");if(!rs_fault)(void)rs_cmd("ATS44=10");}
 rs_close();
}
static int rs_hostname(const char*s){unsigned n=0;while(*s){char c=*s++;if(!((c>='0'&&c<='9')||(c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='.'||c=='-'))return 0;if(++n>253)return 0;}return n!=0;}
static int rs_util_open(void){int r;if(!rs_hostname(host)){say("Invalid modem hostname.");return -1;}r=rs_open_socket(host,port,timeout*18);if(r){rs_report();rs_util_close();}return r;}
static int util_open(void){return nictype==3?rs_util_open():net_open();}
static int util_send(const void*p,unsigned n){return nictype==3?rs_send(p,n):net_send(p,n);}
static int util_recv(void*p,unsigned n){return nictype==3?rs_recv(p,n):net_recv(p,n);}
/* Stream consumers need to distinguish idle, EOF and failure. Preserve the
 * original util_recv contract for all existing HTTP/AUAT consumers. */
#ifdef LLD_FULL
static int util_stream_recv(void*p,unsigned n){int r=util_recv(p,n);if(r>=0)return r;if(nictype==3)return rs_eof&&!rs_fault?-1:-2;return !word(3884)&&word(3856)==4?-1:-2;}
#endif
static void util_close(void){if(nictype==3)rs_util_close();else net_close();}
/* Read a one-line ATI response completely before any DOS output. */
static int rs_query(const char*cmd,char*out){unsigned i;int got=0;rs_phase=cmd;out[0]=0;if(rs_text(cmd)||rs_tx(13))return 0;for(i=0;i<8;i++){if(rs_readline())return 0;if(!rs_line[0]||eq(rs_line,cmd))continue;if(eq(rs_line,"OK"))return got;if(eq(rs_line,"ERROR")||eq(rs_line,"NO CARRIER")||got){rs_error(806);return 0;}cp(out,rs_line);got=1;}rs_error(806);return 0;}
static int rs_probe(void){char response[96];int ok=0;val("COM=",rs_com);val("BAUD=",rs_baud);if(rs_begin())goto done;if(!rs_query("ATI4",response))goto done;say("Modem firmware:");say(response);if(!rs_query("ATI2",response))goto done;say("Modem IP:");say(response);{u8 a[4];if(!address(response,a)||!(a[0]|a[1]|a[2]|a[3]))goto done;}ok=1;done:if(!ok)rs_report();rs_util_close();return ok;}
