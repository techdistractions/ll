/* Host-only HTTP status presentation. No socket or disk operations.
 * GET counts body bytes accepted by send(), not an XT-side verification.
 * PUT reports received bytes, verification, and durable commit separately.
 * A completed/failed request remains visible until the next actual request. */
static unsigned hv_method,hv_final,hv_saved,hv_success;
static DWORD hv_size,hv_done,hv_paint,hv_start,hv_end;
#include "../SHARED/LLRATE.H"
#ifndef HV_LOG
#define HV_LOG(s) ((void)0)
#endif
static char hv_name[13];
static void hv_emit(const char*phase,int count){char b[160];
 textcopy(b,"HTTP 8000 | ");
 if(hv_method){textcopy(b+slen(b),hv_method==1?"GET ":"PUT ");textcopy(b+slen(b),hv_name);textcopy(b+slen(b)," | ");}
 textcopy(b+slen(b),phase);
 if(count){textcopy(b+slen(b)," ");numberstr(b+slen(b),hv_done);textcopy(b+slen(b)," / ");numberstr(b+slen(b),hv_size);textcopy(b+slen(b)," bytes");}
 if(hv_method&&hv_success&&count&&hv_end!=hv_start&&hv_done==hv_size){textcopy(b+slen(b)," | ");numberstr(b+slen(b),ll_rate(hv_done,hv_end-hv_start));textcopy(b+slen(b)," B/s");}
 http_view_display(b);
}
static void hv_reset(void){hv_method=hv_final=hv_saved=hv_success=0;hv_size=hv_done=hv_paint=hv_start=hv_end=0;hv_name[0]=0;}
static void hv_begin(unsigned method,const char*name,DWORD size){hv_reset();hv_method=method;hv_size=size;textcopy(hv_name,name);hv_start=hv_paint=GetTickCount();hv_emit(method==1?"Sending":"Receiving",1);}
static void hv_progress(DWORD done,const char*phase,int force){DWORD now=GetTickCount();if(!hv_method||hv_final)return;hv_done=done;if(force||now-hv_paint>=150UL){hv_paint=now;hv_emit(phase,1);}}
static void hv_committed(void){hv_saved=1;hv_done=hv_size;hv_emit("Saved / CRC verified; replying",1);}
static void hv_log_rate(const char*result){char b[180];textcopy(b,hv_method==1?"HTTP GET TX ":"HTTP PUT RX ");textcopy(b+slen(b),hv_name);textcopy(b+slen(b)," ");textcopy(b+slen(b),result);textcopy(b+slen(b)," start_ms=");numberstr(b+slen(b),hv_start);textcopy(b+slen(b)," end_ms=");numberstr(b+slen(b),hv_end);textcopy(b+slen(b)," elapsed_ms=");numberstr(b+slen(b),hv_end-hv_start);textcopy(b+slen(b)," bytes=");numberstr(b+slen(b),hv_done);if(hv_end!=hv_start){textcopy(b+slen(b)," Bps=");numberstr(b+slen(b),ll_rate(hv_done,hv_end-hv_start));}HV_LOG(b);}
static void hv_finish(void){if(!hv_method||hv_final)return;hv_end=GetTickCount();hv_final=hv_success=1;hv_done=hv_size;hv_emit(hv_method==1?"Sent (TCP)":"Saved / CRC verified",1);hv_log_rate("PASS");}
static void hv_error(const char*reason){hv_end=GetTickCount();hv_final=1;hv_emit(reason,0);if(hv_method)hv_log_rate("FAIL");}
static void hv_closed(void){if(hv_method&&!hv_final){hv_end=GetTickCount();hv_final=1;hv_emit(hv_saved?"Saved / CRC verified; reply interrupted":"Interrupted",1);hv_log_rate("INTERRUPTED");}hv_reset();}
