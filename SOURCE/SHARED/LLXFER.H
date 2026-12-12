#ifndef LLXFER_H
#define LLXFER_H
/* Freestanding 8086/Win16 arithmetic: no 32-bit multiply, divide or
 * modulo operators, hence no Watcom __U4M/__U4D runtime dependency.
 * Compute two decimal quotient digits via bounded remainder addition. */
static unsigned ll_percent(unsigned long done,unsigned long total){
 unsigned i,j,p=0;unsigned long rem=done,r;
 if(!total||done>=total)return 100;
 for(i=0;i<2;i++){
  r=0;p=(p<<3)+(p<<1);
  for(j=0;j<10;j++){
   if(r>=total-rem){r-=total-rem;++p;}else r+=rem;
  }
  rem=r;
 }
 return p;
}
/* Ceiling division by shift/subtract; the aligned divisor never overflows. */
static unsigned long ll_eta(unsigned long done,unsigned long total,unsigned long rate){
 unsigned long n,d,bit=1,q=0;
 if(!rate||done>=total)return 0;
 n=total-done;d=rate;
 while(d<=(n>>1)){d<<=1;bit<<=1;}
 do{if(n>=d){n-=d;q|=bit;}d>>=1;bit>>=1;}while(bit);
 return q+(n!=0);
}
#endif
