#ifdef LLD_FULL
#define RS2_LINK
#else
#define RS2_LINK static
#endif
/* Shared foreground RS2WIFI socket transport, DOS 8088 / Watcom small model.
 * Command-mode socket (ATC), bounded binary ATTn sends and ATF3 pull packets.
 * No IRQ hooks, resident driver, TCP/IP stack, or firmware change required.
 * Include after AGENT config/utility declarations, before wireout/wirein.
 * Keep existing AUAT framing/CRC untouched. Never retry ambiguous writes.
 */
RS2_LINK u16 rs_com=2, rs_baud=9600;
static u16 rs_base,rs_id,rs_saved_div;
static u8 rs_saved_lcr,rs_saved_ier,rs_saved_mcr,rs_on,rs_fault,rs_eof;
static u8 rs_queue[64],rs_head,rs_tail;
#ifdef LLD_FULL
RS2_LINK u16 rs_rxpack=128; /* opt-in 256, same per-byte pacing */
static u8 rs_packet[256];
#else
static u8 rs_packet[128];
#endif
static u16 rs_pos,rs_len;
static char rs_line[96];
/* W006: capture in RAM, report only after failure (never during UART RX). */
RS2_LINK const char *rs_phase;
static u16 rs_lsr,rs_txbytes,rs_rxbytes,rs_pulls,rs_empty,rs_expected,rs_got;
RS2_LINK u16 rs_pace=0;
RS2_LINK u16 rs_ui_waits,rs_last_frame,rs_frames;
/* Bound local modem response waits independently of the host TCP timeout.
 * Five seconds is deliberately generous at 9600 baud with S44 pacing.
 * Dial may need the configured longer network timeout. */
static u16 rs_deadline=90,rs_previous_id,rs_code;
#define RS_IDLE_TICKS 180U
#define RS_TRANSFER_TICKS 540U
RS2_LINK u16 rs_waitlimit=RS_TRANSFER_TICKS;
RS2_LINK u8 rs_closing,rs_abort_safe;
static int rs_ui_wait(void); /* keyboard-only, no DOS or screen I/O */
static int rs_ui_boundary(void); /* only after a complete modem response */
RS2_LINK void rs_report(void){
 logline("RS2WIFI diagnostic");
 logline(rs_phase?rs_phase:"not started");
 lognum("RS2 error",rs_code);
 lognum("UART LSR",rs_lsr);
 lognum("TX payload bytes",rs_txbytes);
 lognum("RX payload bytes",rs_rxbytes);
 lognum("Pull requests",rs_pulls);
#ifdef LLD_FULL
 lognum("RX packet limit",rs_rxpack);
#endif
 lognum("Empty packets",rs_empty);
 lognum("Idle UI services",rs_ui_waits);
 lognum("Last inbound frame type",rs_last_frame);
 lognum("Inbound frames",rs_frames);
 lognum("Packet expected",rs_expected);
 lognum("Packet received",rs_got);
 logline("Last modem line:");logline(rs_line);
}
static u8 rs_in(u16);
#pragma aux rs_in="in al,dx" parm [dx] value [al] modify [ax];
static void rs_out(u16,u8);
#pragma aux rs_out="out dx,al" parm [dx] [al] modify [];
static u16 rs_biosbase(u16);
#pragma aux rs_biosbase="push es" "mov ax,40h" "mov es,ax" "shl bx,1" "mov ax,es:[bx]" "pop es" parm [bx] value [ax] modify [ax bx];
static void rs_set_error(u16 code){rs_code=code;RS2_ERROR_HOOK(code);}
RS2_LINK int rs_error(u16 code){rs_fault=1;rs_set_error(code);return -1;}
RS2_LINK int rs_boundary_abort(void){rs_abort_safe=1;return rs_error(810);}
#include "RS2IRQ.H"
static int rs_collect(void){u8 l=rs_in(rs_base+5),next;if(irq_check())return -1;if(l&0x1e){rs_lsr=l;return rs_error(801);}if((l&1)&&!irq_rxon){next=(rs_head+1)&63;if(next==rs_tail)return rs_error(802);rs_queue[rs_head]=rs_in(rs_base);rs_head=next;}return l;}
static int rs_tx(u8 c){u16 t=net_ticks(),now;int l;
 if(irq_txon){for(;;){if(irq_check())return -1;if(!irq_rxon&&rs_collect()<0)return -1;if(irq_put(c))return 0;now=net_ticks();if((u16)(now-t)>=36)return rs_error(803);if(!rs_closing&&(u16)(now-t)>=2&&rs_ui_wait())return rs_error(810);}}do{l=rs_collect();if(l<0)return -1;if(l&0x20){rs_out(rs_base,c);return 0;}now=net_ticks();if(!rs_closing&&(u16)(now-t)>=2&&rs_ui_wait())return rs_error(810);}while((u16)(now-t)<36);return rs_error(803);}
/* Foreground receive: queue bytes collected during TX have priority.
 * Ready bytes go directly from the UART, without copying through the ring
 * or calling the BIOS tick helper. Wait/error semantics remain bounded. */
static int rs_rx(void){u16 t,now;u8 l,c;int k;
 if(irq_rxon){t=net_ticks();for(;;){if(irq_check())return -1;k=irq_get();if(k>=0)return k;now=net_ticks();if(!rs_closing&&(u16)(now-t)>=2&&rs_ui_wait())return rs_error(810);if((u16)(now-t)>=rs_deadline)return rs_error(804);}}
 if(irq_check())return -1;
 if(rs_head!=rs_tail){c=rs_queue[rs_tail];rs_tail=(rs_tail+1)&63;return c;}
 l=rs_in(rs_base+5);if(l&0x1e){rs_lsr=l;return rs_error(801);}if(l&1)return rs_in(rs_base);
 t=net_ticks();for(;;){l=rs_in(rs_base+5);if(l&0x1e){rs_lsr=l;return rs_error(801);}if(l&1)return rs_in(rs_base);now=net_ticks();if(!rs_closing&&(u16)(now-t)>=2&&rs_ui_wait())return rs_error(810);if((u16)(now-t)>=rs_deadline)return rs_error(804);}}

static int rs_text(const char*s){while(*s)if(rs_tx((u8)*s++))return -1;return 0;}
static int rs_readline(void){unsigned n=0;u16 t=net_ticks();int c;rs_line[0]=0;for(;;){if((u16)(net_ticks()-t)>=rs_deadline)return rs_error(804);c=rs_rx();if(c<0)return -1;if(c==10){rs_line[n]=0;return 0;}if(c==13||c==17||c==19)continue;if(c<32||c>126||n==sizeof(rs_line)-1)return rs_error(805);rs_line[n++]=(char)c;rs_line[n]=0;}}
static int rs_reply(int connect){unsigned i;for(i=0;i<8;i++){if(rs_readline())return -1;if(!rs_line[0]||(rs_line[0]=='A'&&rs_line[1]=='T'))continue;if(!connect&&same(rs_line,"OK"))return 0;if(connect&&rs_line[0]=='C'&&rs_line[1]=='O'&&rs_line[2]=='N'&&rs_line[3]=='N'&&rs_line[4]=='E'&&rs_line[5]=='C'&&rs_line[6]=='T'){
 /* Extended CONNECT includes a channel ID. A bare CONNECT is rejected. */
 if(rs_line[7]==' '&&number(rs_line+8,&rs_id,0)&&rs_id)return 0;
 }return rs_error(806);}return rs_error(806);}
static int rs_cmd(const char*s){rs_phase=s;if(rs_text(s)||rs_tx(13)||rs_reply(0))return -1;if(!rs_closing&&rs_ui_boundary())return rs_boundary_abort();return 0;}
static int rs_decimal(u16 n){char b[5];unsigned i=0;do{b[i++]=(char)('0'+n%10);n/=10;}while(n);while(i)if(rs_tx((u8)b[--i]))return -1;return 0;}
static void rs_drain(void){u16 t=net_ticks();u8 l;rs_head=rs_tail=0;do{l=rs_in(rs_base+5);if(l&1)(void)rs_in(rs_base);}while((u16)(net_ticks()-t)<18);}
static int rs_retire(void){
 /* Dedicated modem: after a valid command-mode reply, retire ALL old
  * channels, including those left behind by a reboot. Never send commands
  * into a known incomplete binary response. ERROR may mean no channels. */
 rs_phase="Retire previous connections";
 if(rs_text("ATH0")||rs_tx(13))return -1;
 if(rs_reply(0)){if(!same(rs_line,"ERROR"))return -1;rs_fault=0;rs_set_error(0);}
 rs_previous_id=0;
 return 0;
}
static int rs_begin(void){u16 d;rs_eof=rs_fault=rs_on=rs_closing=rs_abort_safe=0;rs_deadline=90;rs_waitlimit=RS_TRANSFER_TICKS;rs_set_error(0);rs_pos=rs_len=rs_id=0;rs_lsr=rs_txbytes=rs_rxbytes=rs_pulls=rs_empty=rs_expected=rs_got=0;rs_ui_waits=rs_frames=0;rs_last_frame=65535;rs_line[0]=0;rs_phase="UART init";rs_base=rs_biosbase(rs_com-1);if(!rs_base)return rs_error(800);/* Fixed 115200 Hz UART clock divisors, no 32-bit C runtime division. */
 switch(rs_baud){case 1200:d=96;break;case 2400:d=48;break;case 4800:d=24;break;case 9600:d=12;break;case 19200:d=6;break;case 38400:d=3;break;default:return rs_error(800);}
 rs_saved_lcr=rs_in(rs_base+3);rs_out(rs_base+3,rs_saved_lcr&127);rs_saved_ier=rs_in(rs_base+1);rs_out(rs_base+1,0);rs_out(rs_base+3,128);rs_saved_div=rs_in(rs_base)|((u16)rs_in(rs_base+1)<<8);rs_out(rs_base,(u8)d);rs_out(rs_base+1,(u8)(d>>8));rs_out(rs_base+3,3);rs_saved_mcr=rs_in(rs_base+4);rs_out(rs_base+4,3);rs_on=1;rs_drain();
 /* Match the tested modem settings; no AT&W. Pull packets only when ready. */
 if(!irq_start())logline("Nonstandard UART: IRQ unavailable, using polling.");
 if(rs_cmd("ATE0"))return -1;
 if(rs_cmd("ATS44=20"))return -1;
 if(rs_retire())return -1;
 if(rs_cmd("ATQ0")||rs_cmd("ATV1")||rs_cmd("ATR1")||rs_cmd("ATX1")||rs_cmd("AT&P0")||rs_cmd("ATS45=0"))return -1;
 /* Pace modem-to-XT output, not the UART clock. At 9600 the original 8250
  * has no FIFO; even header parsing can take longer than one character.
  * ATS44 is supported by HAL firmware. Default conservative 4ms; 0 restores
  * unpaced operation for faster UARTs. Do not save modem configuration. */
 #ifdef LLD_FULL
 if(rs_cmd(rs_rxpack==256?"ATS40=256":"ATS40=128"))return -1;
#else
 if(rs_cmd("ATS40=128"))return -1;
#endif
 if(rs_cmd("AT&M")||rs_cmd("AT&D")||rs_cmd("AT&Y"))return -1;
 rs_phase="ATS44 pacing";
 if(rs_text("ATS44=")||rs_decimal(!irq_rxon&&rs_pace<10?10:rs_pace)||rs_tx(13)||rs_reply(0))return -1;
 if(rs_cmd("ATF3"))return -1;
 return 0;}
RS2_LINK int rs_open_socket(const char*dest,u16 tcpport,u16 dial_ticks){if(rs_begin())return -1;
 rs_phase="TCP connect";rs_deadline=dial_ticks;
 if(rs_text("ATC\"")||rs_text(dest)||rs_tx(':')||rs_decimal(tcpport)||rs_text("\"")||rs_tx(13)||rs_reply(1))return -1;
 rs_previous_id=rs_id;rs_deadline=90;return 0;}
RS2_LINK int rs_send(const void*data,unsigned n){const u8*p=data;unsigned z,i;if(rs_fault||rs_eof||!rs_on||!rs_id)return -1;while(n){z=n>128?128:n;rs_phase="ATT command";if(rs_text("ATT")||rs_decimal(z)||rs_tx(13))return -1;rs_phase="ATT binary TX";for(i=0;i<z;i++){if(rs_tx(*p++))return -1;++rs_txbytes;}rs_phase="ATT response";if(rs_reply(0))return -1;if(rs_ui_boundary())return rs_boundary_abort();n-=z;}return 0;}
static void rs_space(char**p){while(**p==' '||**p=='\t')++*p;}
static int rs_field(char**p,u16*out){u16 n=0,d;rs_space(p);if(**p<'0'||**p>'9')return 0;while(**p>='0'&&**p<='9'){d=**p-'0';if(n>6553U||(n==6553U&&d>5U))return 0;n=n*10+d;++*p;}*out=n;return 1;}
/* ATX1 identifies the socket in a NO CARRIER event. Only a complete,
 * matching notice at an ATF3 header boundary can indicate remote EOF. */
static int rs_close_notice(char*s,u16 expected){const char*t="NO CARRIER ";u16 id;while(*t){if(*s++!=*t++)return 0;}return rs_field(&s,&id)&&!*s&&id==expected&&id!=0;}
RS2_LINK int rs_recv(void*data,unsigned n){u8*p=data;u16 id,len,check,i;char*s;int c;if(rs_fault||!rs_on||!rs_id)return -1;if(!n)return 0;if(rs_eof)return -1;
 if(rs_pos==rs_len){rs_pos=rs_len=0;rs_expected=rs_got=0;rs_phase="ATF3 pull";++rs_pulls;if(rs_tx(17))return -1;rs_phase="ATF3 header";for(i=0;i<4;i++){if(rs_readline())return -1;if(rs_line[0])break;}if(rs_close_notice(rs_line,rs_id)){rs_phase="Remote socket closed";rs_eof=1;return -1;}rs_phase="ATF3 header parse";s=rs_line;rs_space(&s);if(*s++!='['||!rs_field(&s,&id)||!rs_field(&s,&len)||!rs_field(&s,&check))return rs_error(807);rs_space(&s);if(*s++!=']'||*s||len>sizeof(rs_packet)
#ifdef LLD_FULL
 ||len>rs_rxpack
#endif
 ||check>255)return rs_error(807);if(!len){if(id||check)return rs_error(807);++rs_empty;if(rs_ui_boundary())return rs_boundary_abort();return 0;}if(id!=rs_id)return rs_error(808);
 /* Do not interpret control bytes inside payload. AUAT verifies CRC32 on
  * the reassembled stream; modem header check is not used as a substitute. */
 rs_phase="ATF3 binary RX";rs_expected=len;for(i=0;i<len;i++){c=rs_rx();if(c<0)return -1;rs_packet[i]=(u8)c;++rs_got;++rs_rxbytes;}rs_len=len;if(rs_ui_boundary())return rs_boundary_abort();}
 i=0;while(i<n&&rs_pos<rs_len)p[i++]=rs_packet[rs_pos++];return i;}
RS2_LINK void rs_close(void){if(!rs_on)return;rs_closing=1;rs_deadline=90;
 /* Only issue a command when command framing is still known. On failure,
  * leave modem for user reset rather than send bytes into unknown framing. */
 if((!rs_fault||rs_abort_safe)&&rs_id){rs_fault=0;if(!rs_cmd("ATH0")){rs_previous_id=0;(void)rs_cmd("AT&K4");if(!rs_fault)(void)rs_cmd("ATS44=10");}}
 irq_stop();rs_out(rs_base+3,128);rs_out(rs_base,(u8)rs_saved_div);rs_out(rs_base+1,(u8)(rs_saved_div>>8));rs_out(rs_base+3,rs_saved_lcr&127);rs_out(rs_base+1,rs_saved_ier);rs_out(rs_base+4,rs_saved_mcr);rs_out(rs_base+3,rs_saved_lcr);rs_on=0;rs_id=0;}

#undef RS2_LINK
