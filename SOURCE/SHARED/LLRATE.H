#ifndef LL_RATE_H
#define LL_RATE_H
/* Exact floor(bytes*1000/ms), saturating at 32 bits. No 64-bit or CRT.
 * 32-bit long division followed by three decimal remainder digits. */
static unsigned long ll_rate(unsigned long n,unsigned long ms){unsigned long q=0,r=0,t;unsigned i,j,d;if(!ms)return 0;for(i=0;i<32;i++){t=(n&0x80000000UL)?1:0;n=(n<<1)&0xffffffffUL;q<<=1;if(r>=ms-r-t){r=r-(ms-r-t);q|=1;}else r=r+r+t;}for(i=0;i<3;i++){t=r;r=0;d=0;for(j=0;j<10;j++){if(r>=ms-t){r-=ms-t;d++;}else r+=t;}if(q>429496729UL||(q==429496729UL&&d>5))return 0xffffffffUL;q=(q<<3)+(q<<1)+d;}return q;}

#endif
