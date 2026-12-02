/* Minimal 8086-friendly Telnet NVT and Gopher framing; C89, no OS calls.
 * Caller supplies tc_send(), tc_output() (zero success). */
#ifndef LL_TELCORE_H
#define LL_TELCORE_H
#define TC_IAC 255
#define TC_WILL 251
#define TC_WONT 252
#define TC_DO 253
#define TC_DONT 254
#define TC_SB 250
#define TC_SE 240
#define TC_ECHO 1
#define TC_SGA 3
#define TC_TTYPE 24
#define TC_NAWS 31
typedef struct { unsigned char state,verb,remote_echo,remote_sga,local_sga,cr,terminal,ttype,naws,sbopt,sbcmd,sbn; } TelState;
static int tc_reply(unsigned char verb,unsigned char opt){unsigned char b[3];b[0]=TC_IAC;b[1]=verb;b[2]=opt;return tc_send(b,3);}
static int tc_negotiate(TelState *t,unsigned char c){unsigned char *flag=0;switch(t->verb){
 case TC_WILL:if(c==TC_ECHO)flag=&t->remote_echo;else if(c==TC_SGA)flag=&t->remote_sga;if(!flag)return tc_reply(TC_DONT,c);if(!*flag){*flag=1;return tc_reply(TC_DO,c);}break;
 case TC_WONT:if(c==TC_ECHO)flag=&t->remote_echo;else if(c==TC_SGA)flag=&t->remote_sga;if(flag&&*flag){*flag=0;return tc_reply(TC_DONT,c);}break;
 case TC_DO:if(t->terminal&&c==TC_TTYPE){if(!t->ttype){t->ttype=1;return tc_reply(TC_WILL,c);}break;}
  if(t->terminal&&c==TC_NAWS){if(!t->naws){static const unsigned char b[]={255,250,31,0,80,0,25,255,240};t->naws=1;if(tc_reply(TC_WILL,c))return -1;return tc_send(b,sizeof(b));}break;}
  if(c!=TC_SGA)return tc_reply(TC_WONT,c);if(!t->local_sga){t->local_sga=1;return tc_reply(TC_WILL,c);}break;
 case TC_DONT:if(c==TC_TTYPE&&t->ttype){t->ttype=0;return tc_reply(TC_WONT,c);}if(c==TC_NAWS&&t->naws){t->naws=0;return tc_reply(TC_WONT,c);}if(c==TC_SGA&&t->local_sga){t->local_sga=0;return tc_reply(TC_WONT,c);}break;
 }return 0;}
static int tc_data(TelState*t,unsigned char c){if(t->cr){t->cr=0;if(!c)return 0;}t->cr=(c==13);return tc_output(c);}
static int tc_feed(TelState*t,unsigned char c){switch(t->state){
 case 0:if(c==TC_IAC){t->state=1;return 0;}return tc_data(t,c);
 case 1:t->state=0;if(c==TC_IAC)return tc_data(t,c);if(c>=TC_WILL&&c<=TC_DONT){t->verb=c;t->state=2;}else if(c==TC_SB){t->state=3;t->sbn=0;t->sbopt=t->sbcmd=0;}return 0;
 case 2:t->state=0;return tc_negotiate(t,c);
 case 3:if(c==TC_IAC)t->state=4;else {if(!t->sbn)t->sbopt=c;else if(t->sbn==1)t->sbcmd=c;if(t->sbn<3)t->sbn++;}return 0;
 case 4:if(c==TC_SE){t->state=0;if(t->ttype&&t->sbn==2&&t->sbopt==TC_TTYPE&&t->sbcmd==1){static const unsigned char b[]={255,250,24,0,'A','N','S','I',255,240};return tc_send(b,sizeof(b));}}else{t->state=3;t->sbn=3;}return 0;
 }return -1;}
static int tc_key(TelState*t,unsigned char c){unsigned char b[2];unsigned n=1;b[0]=c;if(c==13){b[1]=10;n=2;}else if(c==TC_IAC){b[1]=TC_IAC;n=2;}if(tc_send(b,n))return -1;if(!t->remote_echo){if(tc_output(c))return -1;if(c==13&&tc_output(10))return -1;}return 0;}
/* Gopher menu/text terminates with a line containing only a dot. Dot-stuffed
 * lines lose their first dot. State persists across arbitrary TCP splits. */
typedef struct { unsigned char start,dot,done; } GopherState;
static int gc_feed(GopherState*g,unsigned char c){if(g->done)return 0;if(g->dot==2){g->dot=0;if(c==10){g->done=1;return 0;}if(tc_output('.')||tc_output(13))return -1;g->start=0;}else if(g->dot==1){g->dot=0;if(c==13){g->dot=2;return 0;}g->start=0;if(c!='.'&&tc_output('.'))return -1;}else if(g->start&&c=='.'){g->dot=1;return 0;}g->start=(c==10);return tc_output(c);}
static int gc_selector(const char*s){unsigned char c;while(*s){c=(unsigned char)*s++;if(c<32||c>126)return 0;}return 1;}
static int gc_filename(const char*s){unsigned a=0,b=0,dot=0;char base[9];unsigned char c;while(*s){c=(unsigned char)*s++;if(c=='.'){if(dot||!a)return 0;dot=1;continue;}if(c>='a'&&c<='z')c-=32;if(!((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return 0;if(dot){if(++b>3)return 0;}else{if(a==8)return 0;base[a++]=(char)c;}}if(!a||(dot&&!b))return 0;base[a]=0;if(a==3&&((base[0]=='C'&&base[1]=='O'&&base[2]=='N')||(base[0]=='P'&&base[1]=='R'&&base[2]=='N')||(base[0]=='A'&&base[1]=='U'&&base[2]=='X')||(base[0]=='N'&&base[1]=='U'&&base[2]=='L')))return 0;if(a==4&&base[3]>='0'&&base[3]<='9'&&((base[0]=='C'&&base[1]=='O'&&base[2]=='M')||(base[0]=='L'&&base[1]=='P'&&base[2]=='T')))return 0;return 1;}
#endif
