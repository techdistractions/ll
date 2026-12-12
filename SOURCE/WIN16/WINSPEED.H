/* Win16 uptime-based file measurement; call log only outside wire turns. */
#include "../SHARED/LLRATE.H"
#include "../SHARED/LLXFER.H"

#ifdef GetCurrentTime
#undef GetCurrentTime
#endif
extern DWORD FAR PASCAL GetCurrentTime(void);
static u32 speed_start,speed_end,speed_bytes,speed_sample,speed_ms,speed_bps,speed_wall,speed_finish;static int speed_active,speed_good,speed_frozen;
static char speed_kind[10],speed_name[14];
extern char ll_command[128];
extern const char* core_transport_name(void);
extern u16 core_transport_baud(void);
static int speed_open(const char*);
#pragma aux speed_open="mov ax,3d02h" "int 21h" "jnc short L" "mov ax,-1" "L:" parm [dx] value [ax] modify [ax];
static int speed_seek(int);
#pragma aux speed_seek="mov ax,4202h" "xor cx,cx" "xor dx,dx" "int 21h" "sbb ax,ax" parm [bx] value [ax] modify [ax cx dx];
static void speed_add(char*b,const char*s){textcopy(b+slen(b),s);}
static void speed_num(char*b,u32 n){dec32(b+slen(b),n);}
static void speed_begin(const char*k,const char*name){speed_wall=speed_start=GetCurrentTime();speed_sample=speed_start;speed_ms=speed_bps=0;speed_bytes=0;speed_good=speed_frozen=0;speed_active=1;textcopy(speed_kind,k);textcopy(speed_name,name);}
static void speed_end_op(int ok){if(speed_active){speed_finish=GetCurrentTime();if(!speed_frozen)speed_end=speed_finish;speed_good=ok;}}
static void speed_stage(const char*v,u32 done){if(!speed_active)return;if(!done&&(same(v,"Sending")||same(v,"Receiving"))){speed_start=speed_sample=GetCurrentTime();speed_ms=speed_bps=0;}if(same(v,"Verifying CRC")){speed_end=GetCurrentTime();speed_frozen=1;}}
static void speed_live_text(char*b){u32 now;if(!speed_active)return;now=speed_frozen?speed_end:GetCurrentTime();if((u32)(now-speed_sample)>=1000UL){speed_sample=now;speed_ms=(u32)(now-speed_start);speed_bps=ll_rate(speed_bytes,speed_ms);}speed_add(b," | ");speed_num(b,speed_bps);speed_add(b," B/s ");speed_num(b,ll_rate(speed_ms,1000000UL));speed_add(b,"s");}
static void speed_rate_text(char*b){if(!speed_active||!speed_good)return;speed_add(b," | ");if(speed_end==speed_start)speed_add(b,"<1 tick");else{speed_num(b,ll_rate(speed_bytes,(u32)(speed_end-speed_start)));speed_add(b," B/s");}speed_add(b," | ");speed_num(b,ll_rate((u32)(speed_end-speed_start),1000000UL));speed_add(b,"s");}
static int speed_log(void){char b[256];int f,ok=0;if(!speed_active)return 1;textcopy(b,speed_kind);speed_add(b," ");speed_add(b,speed_name);speed_add(b,speed_good?" PASS":" FAIL");speed_add(b," start_ms=");speed_num(b,speed_start);speed_add(b," end_ms=");speed_num(b,speed_end);speed_add(b," elapsed_ms=");speed_num(b,(u32)(speed_end-speed_start));speed_add(b," total_ms=");speed_num(b,(u32)(speed_finish-speed_wall));speed_add(b," bytes=");speed_num(b,speed_bytes);if(speed_end!=speed_start){speed_add(b," Bps=");speed_num(b,ll_rate(speed_bytes,(u32)(speed_end-speed_start)));}if(speed_good){speed_add(b," NIC=");speed_add(b,core_transport_name());if(core_transport_baud()){speed_add(b," baud=");speed_num(b,core_transport_baud());}}speed_add(b,"\r\n");f=speed_open("LLSPEED.LOG");if(f<0)f=plat_create("LLSPEED.LOG");if(f>=0){if(!speed_seek(f))ok=plat_write(f,b,slen(b))==(int)slen(b);if(plat_close(f)<0)ok=0;}speed_active=0;return ok;}
static int batch_result(const char*name,int ok){int f;const char*s=ok?"PASS\r\n":"FAIL\r\n";plat_delete(name);f=plat_create(name);if(f<0)return 0;ok=plat_write(f,s,slen(s))==(int)slen(s);if(plat_close(f)<0)ok=0;return ok;}
