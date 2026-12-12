#ifndef LLPROFILE_H
#define LLPROFILE_H
/* C89, no CRT or Windows dependencies; shared DOS and host configuration rules.
 * Strict common subset: exact uppercase section/key names, ASCII, no inline comments.
 * The shell parser has a 2048 byte buffer and rejects a read of 2047 bytes. */
#define LP_MAX 2046
#include "LLPROFILES.H"
static unsigned lp_len(const char*s){unsigned n=0;while(s[n])++n;return n;}
static void lp_copy(char*d,const char*s){while((*d++=*s++)!=0){}}
static int lp_eq(const char*a,const char*b){while(*a&&*a==*b){++a;++b;}return *a==*b;}
static int lp_num(const char*s,unsigned base,unsigned long*o){unsigned long n=0;unsigned d;if(!*s)return 0;if(base==16&&s[0]=='0'&&(s[1]=='x'||s[1]=='X'))s+=2;if(!*s)return 0;while(*s){char c=*s++;if(c>='0'&&c<='9')d=c-'0';else if(c>='A'&&c<='F')d=c-'A'+10;else if(c>='a'&&c<='f')d=c-'a'+10;else return 0;if(d>=base||n>(65535UL-d)/base)return 0;n=n*base+d;}*o=n;return 1;}
static int lp_ip(const char*s){unsigned i,n,d;for(i=0;i<4;i++){n=0;d=0;while(*s>='0'&&*s<='9'){if(++d>3)return 0;n=n*10+*s++-'0';}if(!d||n>255)return 0;if(i<3&&*s++!='.')return 0;}return !*s;}
static int lp_one(const char*s,const char*choices){const char*p;while(*choices){p=s;while(*p&&*choices&&*choices!='|'&&*p==*choices){p++;choices++;}if(!*p&&(!*choices||*choices=='|'))return 1;while(*choices&&*choices!='|')choices++;if(*choices)choices++;}return 0;}
/* DOS-safe profile basename, no path or device aliases. */
static int lp_name(const char*s){unsigned n=lp_len(s),i;if(!n||n>8)return 0;for(i=0;i<n;i++)if(!((s[i]>='A'&&s[i]<='Z')||(s[i]>='0'&&s[i]<='9')||s[i]=='_'))return 0;if(lp_one(s,"CON|PRN|AUX|NUL|CLOCK$|AUTOUAT|COM0|COM1|COM2|COM3|COM4|COM5|COM6|COM7|COM8|COM9|LPT0|LPT1|LPT2|LPT3|LPT4|LPT5|LPT6|LPT7|LPT8|LPT9"))return 0;return 1;}
static const char*lp_sections[]={"NETWORK","SHELL","EXECUTION","TIME","GET","FILESYSTEM","ISO"};
/* Required bits for common shell fields; Ethernet adds IP/mask/gateway/base. */
typedef struct {unsigned char sec;const char*key;unsigned char type;unsigned min,max;unsigned req;const char*opts;} LPField;
#define LPN 0
#define LPH 1
#define LPI 2
#define LPE 3
#define LPT 4
#define LPZ 5
#define LPM 6
#define LPR 7
static const LPField lp_fields[]={
{0,"NIC",LPE,0,0,1,"RS2WIFI|PICOMEM|NE2000|3C509|3C509B"},
{0,"NICBASE",LPH,0x200,0x3e0,2,0},{0,"IRQ",LPN,0,15,0,0},{0,"IDPORT",LPH,0x100,0x1f0,0,0},
{0,"MACFORMAT",LPE,0,0,0,"AUTO|PACKED|DOUBLED"},{0,"MAC",LPM,0,0,0,0},
{0,"IP",LPI,0,0,4,0},{0,"NETMASK",LPI,0,0,8,0},{0,"GATEWAY",LPI,0,0,16,0},{0,"DNS",LPI,0,0,0,0},
{0,"COM",LPN,1,2,0,0},{0,"BAUD",LPE,0,0,0,"1200|2400|4800|9600|19200|38400"},{0,"PACE",LPN,0,20,0,0},{0,"IRQRX",LPE,0,0,0,"ON|OFF"},{0,"IRQTX",LPE,0,0,0,"ON|OFF"},{0,"RXPACK",LPE,0,0,0,"128|256"},
{0,"TIMEOUT",LPN,2,300,32,0},{0,"RETRIES",LPN,0,5,64,0},{0,"RETRYDELAY",LPN,0,60,128,0},{0,"BLOCKSIZE",LPE,0,0,0,"128|256|512"},
{1,"MODE",LPE,0,0,0,"MANAGER|AGENT"},{1,"HOST",LPI,0,0,256,0},{1,"PORT",LPN,1,65535,512,0},{1,"ROOT",LPT,1,63,1024,0},{1,"REQUEST",LPR,0,12,0,0},
{2,"ALLOWRUN",LPE,0,0,0,"ON|OFF"},{2,"JOBMEM",LPE,0,0,0,"ON|OFF"},{2,"RUNTIMEOUT",LPN,0,65535,0,0},{2,"OUTPUTLIMIT",LPN,0,65535,0,0},
{3,"SERVER",LPT,1,253,0,0},{3,"PORT",LPN,1,65535,0,0},{3,"UTCOFFSET",LPZ,0,0,0,0},
{4,"MAXKB",LPN,1,65535,0,0},{5,"DRIVE",LPT,1,2,0,0},{5,"SHARE",LPE,0,0,0,"FILES"},{5,"READONLY",LPE,0,0,0,"ON|OFF"},{5,"TIMEOUT",LPN,2,60,0,0},{6,"ENABLED",LPE,0,0,0,"OFF"}};
#define LP_COUNT (sizeof(lp_fields)/sizeof(lp_fields[0]))
static int lp_find(int sec,const char*k){unsigned i;for(i=0;i<LP_COUNT;i++)if(lp_fields[i].sec==sec&&lp_eq(k,lp_fields[i].key))return (int)i;return -1;}
static int lp_section(const char*s){unsigned i;for(i=0;i<sizeof(lp_sections)/sizeof(lp_sections[0]);i++)if(lp_eq(s,lp_sections[i]))return (int)i;return -1;}
static int lp_value(unsigned i,const char*s){const LPField*f=lp_fields+i;unsigned long n;unsigned j,z=lp_len(s);char b[3];int any=0;for(j=0;j<z;j++)if((unsigned char)s[j]<32||(unsigned char)s[j]>126||s[j]==';'||s[j]=='#')return 0;
 if(f->type==LPI)return lp_ip(s);if(f->type==LPE)return lp_one(s,f->opts);if(f->type==LPN||f->type==LPH)return lp_num(s,f->type==LPH?16:10,&n)&&n>=f->min&&n<=f->max&&(f->type!=LPH||!(n&15));
 if(f->type==LPZ){int neg=*s=='-';if(neg||*s=='+')s++;return lp_num(s,10,&n)&&n<=(neg?720:840);}
 if(f->type==LPM){if(z!=17)return 0;b[2]=0;for(j=0;j<6;j++){b[0]=s[j*3];b[1]=s[j*3+1];if(!lp_num(b,16,&n)||(j<5&&s[j*3+2]!=':')||(!j&&(n&1)))return 0;any|=(int)n;}return any!=0;}
 if(f->sec==5&&lp_eq(f->key,"DRIVE"))return (z==1||(z==2&&s[1]==':'))&&s[0]>='C'&&s[0]<='Z';
 if(f->type==LPR){unsigned a=0,ext=0;char base[9];if(!z)return 1;for(j=0;j<z;j++){char c=s[j];if(c=='.'){if(!a||ext)return 0;ext=1;continue;}if(!((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'))return 0;if(ext){if(++ext>4)return 0;}else{if(a==8)return 0;base[a++]=c;}}base[a]=0;return lp_name(base)&&ext!=1;}
 return z>=f->min&&z<=f->max&&(!z||(s[0]!=' '&&s[z-1]!=' '));}
/* Return error text and line number; 0 means a valid common client profile. */
static const char*lp_validate(const char*s,unsigned*line){char b[256],*v;unsigned req=0,n,j,kind=0,base=0,seen[LP_COUNT],sections=0;int sec=-1,i;*line=0;for(j=0;j<LP_COUNT;j++)seen[j]=0;if(lp_len(s)>LP_MAX||!*s)return "Profile must contain 1..2046 bytes";
 while(*s){++*line;n=0;while(*s&&*s!='\r'&&*s!='\n'){if((unsigned char)*s<32||(unsigned char)*s>126)return "Use printable ASCII";if(n==255)return "Line too long";b[n++]=*s++;}b[n]=0;if(*s=='\r'){s++;if(*s=='\n')s++;}else if(*s=='\n')s++;if(!n||b[0]==';'||b[0]=='#')continue;
 if(b[0]=='['){if(n<3||b[n-1]!=']')return "Invalid section";b[n-1]=0;sec=lp_section(b+1);if(sec<0)return "Unknown or private host section";if(sections&(1U<<sec))return "Duplicate section";sections|=1U<<sec;continue;}
 v=b;while(*v&&*v!='=')v++;if(!*v)return "Expected KEY=VALUE";*v++=0;i=lp_find(sec,b);if(i<0)return "Unknown key or wrong section";if(seen[i]++)return "Duplicate key";if(!lp_value((unsigned)i,v))return "Invalid value";req|=lp_fields[i].req;
 if(sec==0&&lp_eq(b,"NIC"))kind=lp_eq(v,"RS2WIFI")?1:lp_one(v,"3C509|3C509B")?2:3;
 if(sec==0&&lp_eq(b,"NICBASE")){unsigned long x;lp_num(v,16,&x);base=(unsigned)x;}}
 if((req&(kind==1?2017U:2047U))!=(kind==1?2017U:2047U)){*line=0;return "Missing required NETWORK or SHELL settings";}if(kind==3&&(base&31)){*line=0;return "NE2000/PicoMEM address must be 20h aligned";}return 0;}
/* Replace an existing key in its section, or insert before the next section.
 * Preserves every other byte/comment. Caller supplies separate output buffer. */
static int lp_set(const char*s,char*out,unsigned id,const char*value){const char *p=s,*a=0,*b=0,*insert=0,*end;const LPField*f;int sec=-1;unsigned n,k,z,sep;char ln[256];if(id>=LP_COUNT||!lp_value(id,value))return 0;f=lp_fields+id;
 while(*p){const char*start=p;n=0;while(*p&&*p!='\r'&&*p!='\n'){if(n<255)ln[n++]=*p;p++;}ln[n]=0;if(*p=='\r')p++;if(*p=='\n')p++;if(ln[0]=='['&&n>2&&ln[n-1]==']'){if(sec==f->sec&&!insert)insert=start;ln[n-1]=0;sec=lp_section(ln+1);}else if(sec==f->sec){k=0;while(ln[k]&&ln[k]!='=')k++;if(ln[k]=='='){ln[k]=0;if(lp_eq(ln,f->key)){a=start;b=p;break;}}}}
 if(!a){if(sec==f->sec&&!insert)insert=p;if(!insert)return 0;a=b=insert;}end=s+lp_len(s);sep=(a==b&&a>s&&a[-1]!='\n'&&a[-1]!='\r')?2:0;z=(unsigned)(a-s)+lp_len(f->key)+1+lp_len(value)+2+(unsigned)(end-b)+sep;if(z>LP_MAX)return 0;while(s<a)*out++=*s++;if(sep){*out++='\r';*out++='\n';}
 lp_copy(out,f->key);out+=lp_len(out);*out++='=';lp_copy(out,value);out+=lp_len(out);*out++='\r';*out++='\n';lp_copy(out,b);return 1;}
#endif
