/* IRC wire and formatting helpers. C89, no operating-system dependencies. */
#ifndef LL_IRCCORE_H
#define LL_IRCCORE_H
#define IRC_MAX 510
#define IRC_ARGS 15
typedef struct {char *prefix,*verb,*arg[IRC_ARGS];unsigned argc;} IrcMsg;
static unsigned char irc_fold(unsigned char c){if(c>='A'&&c<='Z')return c+32;if(c=='['||c==']'||c=='\\')return c+32;if(c=='^')return '~';return c;}
static int irc_eq(const char*a,const char*b){while(*a&&irc_fold((unsigned char)*a)==irc_fold((unsigned char)*b)){++a;++b;}return !*a&&!*b;}
static int irc_atom(const char*s,unsigned max){unsigned n=0;while(*s){unsigned char c=(unsigned char)*s++;if(c<=32||c>=127||c==':'||c==',')return 0;if(++n>max)return 0;}return n!=0;}
/* RFC nickname syntax; server may impose a shorter NICKLEN or other rules. */
static int irc_nick_special(unsigned char c){return c=='['||c==']'||c=='\\'||c=='`'||c=='_'||c=='^'||c=='{'||c=='|'||c=='}';}
static int irc_nick_ok(const char*s){unsigned n=0;unsigned char c;while((c=(unsigned char)*s++)!=0){if(!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||irc_nick_special(c)||(n&&((c>='0'&&c<='9')||c=='-'))))return 0;if(++n>IRC_MAX)return 0;}return n!=0;}
static int irc_parse(char*s,IrcMsg*m){m->prefix="";m->argc=0;while(*s==' ')++s;if(*s=='@'){while(*s&&*s!=' ')++s;while(*s==' ')++s;}if(*s==':'){m->prefix=++s;while(*s&&*s!=' ')++s;if(!*s)return 0;*s++=0;}while(*s==' ')++s;m->verb=s;while(*s&&*s!=' ')++s;if(!*m->verb)return 0;if(*s)*s++=0;while(*s){while(*s==' ')++s;if(!*s)break;if(m->argc==IRC_ARGS)return 0;if(*s==':'){m->arg[m->argc++]=s+1;break;}m->arg[m->argc++]=s;while(*s&&*s!=' ')++s;if(*s)*s++=0;}return 1;}
typedef struct {char line[IRC_MAX+1];unsigned n;unsigned char bad,cr;} IrcRx;
/* 1 = complete line; -1 = malformed/oversized line discarded; 0 = more. */
static int irc_byte(IrcRx*r,unsigned char c){int ok;if(c==10){ok=!r->bad&&r->cr&&r->n;r->line[r->n]=0;r->n=0;r->bad=r->cr=0;return ok?1:-1;}if(r->cr||!c)r->bad=1;if(c==13){r->cr=1;return 0;}if(r->n==IRC_MAX)r->bad=1;else if(!r->bad)r->line[r->n++]=(char)c;return 0;}
typedef struct {unsigned char fg,bg,bold,reverse,underline,italic,strike,mono,def;} IrcFmt;
static const unsigned char irc_pal[16]={15,0,1,2,12,4,5,6,14,10,3,11,9,13,8,7};
/* The 16 classic mIRC colours are exact mappings to nearest CGA colours.
 * Extended colours are approximated to the DOS palette. 99 = default. */
static const unsigned char irc_ext[83]={4,6,6,2,2,2,3,1,1,5,5,4,4,6,6,2,2,2,3,1,1,5,5,4,12,6,14,10,10,10,11,9,9,13,13,12,12,6,14,10,10,10,11,9,9,13,13,12,12,6,14,10,10,10,11,9,9,13,13,12,12,6,14,10,10,10,11,9,9,13,13,12,0,8,8,8,7,7,7,7,15,15,15};
static void irc_reset(IrcFmt*f,unsigned char attr){f->def=attr;f->fg=attr&15;f->bg=(attr>>4)&15;f->bold=f->reverse=f->underline=f->italic=f->strike=f->mono=0;}
static int irc_digit(unsigned char c){return c>='0'&&c<='9';}
static unsigned irc_num(const unsigned char**p){unsigned n=*(*p)++-'0';if(irc_digit(**p))n=n*10+*(*p)++-'0';return n;}
static unsigned char irc_colour(unsigned n,unsigned char d){return n<16?irc_pal[n]:n<99?irc_ext[n-16]:d;}
static int irc_hex(unsigned char c){if(c>='0'&&c<='9')return c-'0';if(c>='A'&&c<='F')return c-'A'+10;if(c>='a'&&c<='f')return c-'a'+10;return -1;}
static int irc_rgb(const unsigned char*p,unsigned char*out){unsigned i,rgb[3],j,best=65535;int a,b,d;static const unsigned char v[16][3]={{0,0,0},{0,0,170},{0,170,0},{0,170,170},{170,0,0},{170,0,170},{170,85,0},{170,170,170},{85,85,85},{85,85,255},{85,255,85},{85,255,255},{255,85,85},{255,85,255},{255,255,85},{255,255,255}};for(i=0;i<3;i++){a=irc_hex(*p++);if(a<0)return 0;b=irc_hex(*p++);if(b<0)return 0;rgb[i]=(unsigned)(a*16+b)/4;}for(i=0;i<16;i++){unsigned score=0;for(j=0;j<3;j++){d=(int)rgb[j]-(int)(v[i][j]/4);score+=(unsigned)(d*d);}if(score<best){best=score;*out=(unsigned char)i;}}return 1;}
/* Consume a formatting sequence or emit a printable character. No terminal escapes. */
static int irc_format(IrcFmt*f,const unsigned char**p,unsigned char*out){unsigned char c=*(*p)++,v;unsigned n;switch(c){case 2:f->bold^=1;return 0;case 15:irc_reset(f,f->def);return 0;case 22:f->reverse^=1;return 0;case 31:f->underline^=1;return 0;case 29:f->italic^=1;return 0;case 30:f->strike^=1;return 0;case 17:f->mono^=1;return 0;case 3:if(!irc_digit(**p)){f->fg=f->def&15;f->bg=f->def>>4;return 0;}n=irc_num(p);f->fg=irc_colour(n,f->def&15);if(**p==','&&irc_digit((*p)[1])){++*p;n=irc_num(p);f->bg=irc_colour(n,f->def>>4);}return 0;case 4:if(!irc_rgb(*p,&v)){f->fg=f->def&15;f->bg=f->def>>4;return 0;}f->fg=v;*p+=6;if(**p==','&&irc_rgb(*p+1,&v)){f->bg=v;*p+=7;}return 0;default:if(c==9)c=' ';if(c<32||c==127)return 0;*out=c;return 1;}}
static unsigned char irc_attr(const IrcFmt*f){unsigned char a=f->fg,b=f->bg,t;if(f->bold)a|=8;/* Underline/italic/strike have no text-mode glyph style; use intensity. */if(f->underline||f->italic||f->strike)a|=8;if(f->reverse){t=a;a=b;b=t;}return (unsigned char)((b<<4)|a);}
static int irc_wire_ok(const char*s){unsigned n=0;while(*s){if(*s=='\r'||*s=='\n'||++n>IRC_MAX)return 0;++s;}return n!=0;}
#endif
