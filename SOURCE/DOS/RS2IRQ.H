/* Experimental Watcom DOS port of LLFAST 0.5's dedicated 8250 IRQ transport.
 * Include after rs_in/rs_out and before rs_collect. No DOS or BIOS in ISR.
 * Dedicated COM1/IRQ4 or COM2/IRQ3 only. Not a shared IRQ handler. */
RS2_LINK u16 rs_irq_rx=1,rs_irq_tx=1;
typedef void (__interrupt __far *rs_vector)(void);
static rs_vector irq_old,irq_oldbreak;
static volatile u8 irq_active,irq_rxon,irq_txon,irq_ier,irq_error,irq_lsr;
static volatile u8 irq_rhead,irq_rtail,irq_thead,irq_ttail;
static volatile u8 irq_rbuf[256],irq_tbuf[256];
static volatile u16 irq_count,irq_rcount,irq_tcount;
static u8 irq_mask,irq_oldpic,irq_vec;
static u16 irq_lock(void);static void irq_unlock(u16);
#pragma aux irq_lock="pushf" "pop ax" "cli" value [ax] modify exact [ax];
#pragma aux irq_unlock="push ax" "popf" parm [ax] modify exact [];
static void __interrupt __far irq_break(void) { /* no Ctrl-C exit with installed vectors */ }
static void __interrupt __far irq_serial(void){
 u8 i,l,c,n;unsigned limit=256;
 ++irq_count;
 while(limit--){i=rs_in(rs_base+2);if(i&1)break;
  switch(i&6){
   case 2:
    if(irq_ttail!=irq_thead){rs_out(rs_base,irq_tbuf[irq_ttail]);++irq_ttail;++irq_tcount;}
    else{irq_ier&=(u8)~2;rs_out(rs_base+1,irq_ier);}break;
   case 0:(void)rs_in(rs_base+6);break;
   default:
    l=rs_in(rs_base+5);if(l&30){irq_lsr=l;irq_error=1;}
    if(l&1){c=rs_in(rs_base);n=(u8)(irq_rhead+1);if(n==irq_rtail)irq_error=2;else{irq_rbuf[irq_rhead]=c;irq_rhead=n;++irq_rcount;}}break;
  }
 }
 rs_out(0x20,0x20);
}
static int irq_start(void){
 volatile rs_vector __far *v;u16 f;
 irq_active=irq_rxon=irq_txon=0;irq_error=irq_lsr=0;
 irq_rhead=irq_rtail=irq_thead=irq_ttail=0;irq_count=irq_rcount=irq_tcount=0;
 if(!rs_irq_rx&&!rs_irq_tx)return 1;
 if(rs_com==1&&rs_base==0x3f8){irq_mask=16;irq_vec=12;}
 else if(rs_com==2&&rs_base==0x2f8){irq_mask=8;irq_vec=11;}
 else return 0;
 f=irq_lock();irq_oldpic=rs_in(0x21);rs_out(0x21,irq_oldpic|irq_mask);
 v=(volatile rs_vector __far *)(unsigned long)(irq_vec*4);irq_old=*v;*v=irq_serial;
 v=(volatile rs_vector __far *)0x8cUL;irq_oldbreak=*v;*v=irq_break;
 irq_rxon=(u8)rs_irq_rx;irq_txon=(u8)rs_irq_tx;irq_active=1;
 irq_ier=irq_rxon?5:0;rs_out(rs_base+4,0x0b);rs_out(rs_base+1,irq_ier);
 rs_out(0x21,irq_oldpic&~irq_mask);irq_unlock(f);return 1;
}
static void irq_stop(void){
 volatile rs_vector __far *v;u16 f;u8 p;
 if(!irq_active)return;
 f=irq_lock();p=rs_in(0x21);rs_out(0x21,p|irq_mask);rs_out(rs_base+1,0);rs_out(rs_base+4,3);
 v=(volatile rs_vector __far *)(unsigned long)(irq_vec*4);*v=irq_old;
 v=(volatile rs_vector __far *)0x8cUL;*v=irq_oldbreak;
 rs_out(0x21,(p&~irq_mask)|(irq_oldpic&irq_mask));irq_active=irq_rxon=irq_txon=0;irq_unlock(f);
}
static int irq_check(void){if(irq_error){if(irq_error==1){rs_lsr=irq_lsr;return rs_error(801);}return rs_error(802);}return 0;}
static int irq_get(void){u8 c;if(irq_rtail==irq_rhead)return -2;c=irq_rbuf[irq_rtail];++irq_rtail;return c;}
/* Enqueue or return full, never wait with IF clear. Kick THR before arming IER. */
static int irq_put(u8 c){u8 n,l;u16 f=irq_lock();n=(u8)(irq_thead+1);
 if(n==irq_ttail){irq_unlock(f);return 0;}irq_tbuf[irq_thead]=c;irq_thead=n;
 if(!(irq_ier&2)){l=rs_in(rs_base+5);if(l&30){irq_lsr=l;irq_error=1;}
  if(l&32){rs_out(rs_base,irq_tbuf[irq_ttail]);++irq_ttail;++irq_tcount;}
  irq_ier|=2;rs_out(rs_base+1,irq_ier);}
 irq_unlock(f);return 1;
}
