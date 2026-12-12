/* Foreground legacy DOS clock diagnostics. No ISR hooks, EOI, PIT
 * reprogramming or writes to the BIOS data area. Channel 0 latch is
 * read-only with respect to timer configuration (8253 and 8254).
 */
typedef struct {u16 flags,mask,isr,irr,pit,bda,net;u32 vector8,vector1c;} ClockDiag;
static u16 clk_flags(void);
#pragma aux clk_flags="pushf" "pop ax" value [ax] modify exact [ax];
static void clk_enable(void);
#pragma aux clk_enable="sti" "nop" modify exact [];
static u16 clk_mask(void);
#pragma aux clk_mask="in al,21h" "xor ah,ah" value [ax] modify exact [ax];
static u16 clk_isr(void);
#pragma aux clk_isr="pushf" "cli" "mov al,0bh" "out 20h,al" "in al,20h" "mov ah,al" "mov al,0ah" "out 20h,al" "mov al,ah" "xor ah,ah" "popf" value [ax] modify exact [ax];
static u16 clk_irr(void);
#pragma aux clk_irr="pushf" "cli" "mov al,0ah" "out 20h,al" "in al,20h" "xor ah,ah" "popf" value [ax] modify exact [ax];
static u16 clk_pit(void);
#pragma aux clk_pit="pushf" "cli" "xor al,al" "out 43h,al" "in al,40h" "mov ah,al" "in al,40h" "xchg al,ah" "popf" value [ax] modify exact [ax];
static u16 clk_bda(void);
#pragma aux clk_bda="push es" "pushf" "cli" "xor ax,ax" "mov es,ax" "mov ax,es:[046ch]" "popf" "pop es" value [ax] modify exact [ax];
static u32 clk_vector(u16);
#pragma aux clk_vector="push es" "pushf" "cli" "xor ax,ax" "mov es,ax" "mov ax,es:[bx]" "mov dx,es:[bx+2]" "popf" "pop es" parm [bx] value [dx ax] modify exact [ax dx];
static void clk_unmask(void);
#pragma aux clk_unmask="pushf" "cli" "in al,21h" "and al,0feh" "out 21h,al" "popf" modify exact [ax];
static void clk_remask(void);
#pragma aux clk_remask="pushf" "cli" "in al,21h" "or al,1" "out 21h,al" "popf" modify exact [ax];
static int clk_restore_mask;
static void clk_sample(ClockDiag *s){
 s->flags=clk_flags();s->mask=clk_mask();s->isr=clk_isr();s->irr=clk_irr();
 s->pit=clk_pit();s->bda=clk_bda();s->net=net_ticks();
 s->vector8=clk_vector(0x20);s->vector1c=clk_vector(0x70);
}
static void clk_hex(char *b,u16 v){int i;unsigned n=slen(b);const char *h="0123456789ABCDEF";for(i=12;i>=0;i-=4)b[n++]=h[(v>>i)&15];b[n]=0;}
static void clk_log(const char *where,const ClockDiag *s){
 char b[144];textcopy(b,"CLOCK ");textcopy(b+slen(b),where);textcopy(b+slen(b)," F=");clk_hex(b,s->flags);
 textcopy(b+slen(b)," IF=");textcopy(b+slen(b),(s->flags&0x200)?"1":"0");
 textcopy(b+slen(b)," IMR=");clk_hex(b,s->mask);textcopy(b+slen(b)," ISR=");clk_hex(b,s->isr);
 textcopy(b+slen(b)," IRR=");clk_hex(b,s->irr);textcopy(b+slen(b)," PIT=");clk_hex(b,s->pit);
 textcopy(b+slen(b)," BDA=");clk_hex(b,s->bda);textcopy(b+slen(b)," NET=");clk_hex(b,s->net);logline(b);
 textcopy(b,"CLOCK INT08=");clk_hex(b,(u16)(s->vector8>>16));textcopy(b+slen(b),":");clk_hex(b,(u16)s->vector8);
 textcopy(b+slen(b)," INT1C=");clk_hex(b,(u16)(s->vector1c>>16));textcopy(b+slen(b),":");clk_hex(b,(u16)s->vector1c);logline(b);
}
static void clk_trace(const char *where){ClockDiag s;if(!dos_legacy)return;clk_sample(&s);clk_log(where,&s);}
/* Bounded CPU loop, not a BIOS-timed wait. Test the same clock the
 * serial engine actually consumes. No synthetic elapsed ticks. */
static int clk_moves(void){u16 t=net_ticks(),i,j;for(i=0;i<4;i++)for(j=0;j<65535U;j++)if(net_ticks()!=t)return 1;return 0;}
static int clk_pit_moves(void){u16 first=clk_pit(),i;for(i=0;i<256;i++)if(clk_pit()!=first)return 1;return 0;}
static int legacy_clock_ready(void){
 ClockDiag s;int pitok;
 clk_sample(&s);clk_log("precheck",&s);
 if(clk_moves()){clk_trace("running");return 1;}
 clk_sample(&s);clk_log("stalled",&s);
 /* IF should be set in a foreground DOS task. Never STI in an ISR. */
 if(!(s.flags&0x200)){logline("CLOCK RECOVERY: foreground STI");clk_enable();
  if(clk_moves()){clk_trace("STI restored tick");return 1;}
  clk_sample(&s);clk_log("after STI",&s);}
 pitok=clk_pit_moves();logline(pitok?"CLOCK PIT counter moves":"CLOCK PIT counter static");
 /* IRQ0 only. Never issue a speculative EOI or disturb another IRQ.
  * Require a live PIT, installed INT08 and no in-service interrupt. */
 if((s.mask&1)&&!s.isr&&s.vector8&&pitok){
  logline("CLOCK RECOVERY: temporarily unmask IRQ0");clk_restore_mask=1;clk_unmask();clk_enable();
  if(clk_moves()){clk_trace("IRQ0 restored tick");return 1;}
  clk_trace("IRQ0 recovery failed");clk_remask();clk_restore_mask=0;
 }
 clk_trace("unrecovered");return 0;
}
static void clk_finish(void){if(clk_restore_mask){clk_remask();clk_restore_mask=0;}}
