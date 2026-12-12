#ifndef LLXFER_H
#define LLXFER_H
/* Bounded percentage without a 32-bit multiplication overflow. */
static unsigned ll_percent(unsigned long done,unsigned long total){
 if(!total||done>=total)return 100;
 while(total>42949672UL){total=(total>>1)+(total&1);done>>=1;}
 return (unsigned)((done*100UL)/total);
}
static unsigned long ll_eta(unsigned long done,unsigned long total,unsigned long rate){
 unsigned long n;if(!rate||done>=total)return 0;n=total-done;return n/rate+(n%rate!=0);
}
#endif
