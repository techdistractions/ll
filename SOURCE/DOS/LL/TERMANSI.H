/* Small ANSI/VT100-style terminal subset, fixed 80x25. No OS dependencies.
 * Caller provides ta_cell(x,y,c,attr), ta_erase(start,count,attr),
 * ta_scroll(attr). All input, including malformed escape sequences, is bounded. */
#ifndef LL_TERMANSI_H
#define LL_TERMANSI_H
typedef struct {unsigned x,y,sx,sy;unsigned p[6];unsigned np;unsigned char state,priv,fg,bg,bold,blink,rev,wrap,changed;} TermAnsi;
static unsigned ta_attr(const TermAnsi*t){unsigned f=t->fg,b=t->bg;if(t->rev){unsigned tmp=f;f=b;b=tmp;}return (f&7)|(t->bold?8:0)|((b&7)<<4)|(t->blink?128:0);}
static void ta_reset(TermAnsi*t){unsigned i;t->x=t->y=t->sx=t->sy=t->np=0;for(i=0;i<6;i++)t->p[i]=0;t->state=t->priv=t->bold=t->blink=t->rev=t->wrap=0;t->fg=7;t->bg=0;t->changed=1;}
static void ta_down(TermAnsi*t){if(t->y<24)t->y++;else ta_scroll(ta_attr(t));t->wrap=0;t->changed=1;}
static unsigned ta_param(TermAnsi*t,unsigned n,unsigned def){return n<=t->np&&t->p[n]?t->p[n]:def;}
static void ta_sgr(TermAnsi*t){static const unsigned char colors[]={0,4,2,6,1,5,3,7};unsigned i,n;for(i=0;i<=t->np;i++){n=t->p[i];if(!n){t->fg=7;t->bg=t->bold=t->blink=t->rev=0;}else if(n==1)t->bold=1;else if(n==5)t->blink=1;else if(n==7)t->rev=1;else if(n==22)t->bold=0;else if(n==25)t->blink=0;else if(n==27)t->rev=0;else if(n>=30&&n<=37)t->fg=colors[n-30];else if(n>=40&&n<=47)t->bg=colors[n-40];else if(n==39)t->fg=7;else if(n==49)t->bg=0;else if(n==38||n==48){/* Skip unsupported indexed/RGB color tuples, not accidental blink. */if(i<t->np&&t->p[i+1]==5){i+=2;if(i>t->np)i=t->np;}else if(i<t->np&&t->p[i+1]==2){i+=4;if(i>t->np)i=t->np;}}else if(n>=90&&n<=97){t->fg=colors[n-90];t->bold=1;}}}
static void ta_csi(TermAnsi*t,unsigned char c){unsigned n=ta_param(t,0,1),v=ta_param(t,1,1),pos=t->y*80+t->x,a=ta_attr(t);if(t->priv)return;
 switch(c){case 'A':t->y=n>t->y?0:t->y-n;break;case 'B':t->y=n>=25-t->y?24:t->y+n;break;case 'C':t->x=n>=80-t->x?79:t->x+n;break;case 'D':t->x=n>t->x?0:t->x-n;break;
 case 'H':case 'f':t->y=n>25?24:n-1;t->x=v>80?79:v-1;break;case 'G':t->x=n>80?79:n-1;break;case 'd':t->y=n>25?24:n-1;break;
 case 'J':if(!t->p[0])ta_erase(pos,2000-pos,a);else if(t->p[0]==1)ta_erase(0,pos+1,a);else if(t->p[0]==2)ta_erase(0,2000,a);break;
 case 'K':if(!t->p[0])ta_erase(pos,80-t->x,a);else if(t->p[0]==1)ta_erase(t->y*80,t->x+1,a);else if(t->p[0]==2)ta_erase(t->y*80,80,a);break;
 case 'm':ta_sgr(t);return;case 's':t->sx=t->x;t->sy=t->y;break;case 'u':t->x=t->sx;t->y=t->sy;break;default:return;}
 t->wrap=0;t->changed=1;}
static void ta_feed(TermAnsi*t,unsigned char c){unsigned i;
 if(c==27){if(t->state==3)t->state=4;else t->state=1;return;}
 if(t->state==3){if(c==7)t->state=0;return;}if(t->state==4){t->state=c=='\\'?0:3;return;}
 if(t->state==5){t->state=0;return;} /* one-character charset designator */
 if(t->state==1){t->state=0;if(c=='['){t->state=2;t->np=t->priv=0;for(i=0;i<6;i++)t->p[i]=0;}else if(c==']'||c=='P'||c=='^'||c=='_')t->state=3;else if(c=='('||c==')')t->state=5;else if(c=='7'){t->sx=t->x;t->sy=t->y;}else if(c=='8'){t->x=t->sx;t->y=t->sy;t->wrap=0;t->changed=1;}else if(c=='D')ta_down(t);else if(c=='E'){t->x=0;ta_down(t);}else if(c=='c'){ta_reset(t);ta_erase(0,2000,ta_attr(t));}return;}
 if(t->state==2){if(c>='0'&&c<='9'){i=t->p[t->np];if(i>999)t->p[t->np]=9999;else t->p[t->np]=i*10+c-'0';return;}if(c==';'){if(t->np<5)t->np++;else t->priv=1;return;}if(c>=0x40&&c<=0x7e){ta_csi(t,c);t->state=0;return;}t->priv=1;return;}
 if(c==13){t->x=t->wrap=0;t->changed=1;return;}if(c==10||c==11||c==12){ta_down(t);return;}if(c==8){if(t->x)t->x--;t->wrap=0;t->changed=1;return;}if(c==9){i=(t->x+8)&~7U;t->x=i>=80?79:i;t->wrap=0;t->changed=1;return;}if(c<32||c==127)return;
 if(t->wrap){t->x=0;ta_down(t);}ta_cell(t->x,t->y,c,ta_attr(t));if(t->x==79)t->wrap=1;else t->x++;t->changed=1;
}
#endif
