#ifndef LLD_TIME_H
#define LLD_TIME_H
/* IBM BIOS 18.2065 Hz ticks, reset at midnight (1800B0h). Transfers <24h. */
#define LLD_DAY_TICKS 0x1800b0UL
static u32 lld_ticks_between(u32 a,u32 b){return b>=a?b-a:LLD_DAY_TICKS-a+b;}
/* Deciseconds rounded down. 182065/10000 Hz; 100/182 approximation <0.04%. */
static u32 lld_elapsed_ds(u32 a,u32 b){return (lld_ticks_between(a,b)*100UL)/182UL;}
/* Quotient/remainder avoids bytes*10 overflow. At zero elapsed, report 0. */
static u32 lld_rate(u32 bytes,u32 ds){u32 q,r;if(!ds)return 0;q=bytes/ds;r=bytes%ds;if(q>429496729UL)return 0xffffffffUL;r=(r*10UL)/ds;if(q==429496729UL&&r>5)return 0xffffffffUL;return q*10UL+r;}
#endif
