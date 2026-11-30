#ifndef LLD_CURSOR_H
#define LLD_CURSOR_H
/* Maintain a valid selection and visible viewport even when a list shrinks. */
static void lld_clamp(unsigned n,unsigned rows,unsigned *sel,unsigned *top){if(!n){*sel=*top=0;return;}if(*sel>=n)*sel=n-1;if(*top>*sel)*top=*sel;if(*sel-*top>=rows)*top=*sel-rows+1;}
#endif
