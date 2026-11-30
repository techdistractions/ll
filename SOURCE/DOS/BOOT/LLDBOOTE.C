/* Single-file LAN bootstrap, no INI, DNS, TSR, UI or external driver.
 * Direct polled Lite Link transport. DOS 2+ calls only. */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned long u32;
u8 netstate[5120];
extern int __cdecl net_open(void), __cdecl net_send(const void*,unsigned), __cdecl net_recv(void*,unsigned);
extern void __cdecl net_close(void); extern u16 __cdecl net_ticks(void);
static int absent(const char*),makefile(const char*),writefile(int,const void*,unsigned),closefile(int),renamefile(const char*,const char*);
static void erase(const char*),tail(char*),say(const char*);
/* DOS 2: PSP from AH=51h (AH=62h requires DOS 3). */
#pragma aux tail="push es" "mov ah,51h" "int 21h" "mov es,bx" "xor cx,cx" "mov cl,es:[80h]" "mov si,81h" "jcxz short L2" "L1:" "mov al,es:[si]" "mov [di],al" "inc si" "inc di" "loop L1" "L2:" "mov byte ptr [di],0" "pop es" parm [di] modify [ax bx cx si di];
#pragma aux absent="mov ax,3d00h" "int 21h" "jc short E" "mov bx,ax" "mov ah,3eh" "int 21h" "xor ax,ax" "jmp short X" "E:" "cmp ax,2" "mov ax,0" "jne short X" "inc ax" "X:" parm [dx] value [ax] modify [ax bx];
#pragma aux makefile="mov ah,3ch" "xor cx,cx" "int 21h" "jnc short L" "mov ax,-1" "L:" parm [dx] value [ax] modify [ax cx];
#pragma aux writefile="mov ah,40h" "int 21h" "jnc short L" "mov ax,-1" "L:" parm [bx] [dx] [cx] value [ax] modify [ax];
#pragma aux closefile="mov ah,3eh" "int 21h" "sbb ax,ax" parm [bx] value [ax] modify [ax];
#pragma aux erase="mov ah,41h" "int 21h" parm [dx] modify [ax];
#pragma aux renamefile="push es" "push ds" "pop es" "mov ah,56h" "int 21h" "sbb ax,ax" "pop es" parm [dx] [di] value [ax] modify [ax];
#pragma aux say="mov ah,9" "int 21h" parm [dx] modify [ax];
static char cmd[128],*av[8],line[128],req[80]; static u8 buf[512];
static const char stage[]="LLBOOT.$$$";
static unsigned pos,avail; static u16 tick; static int timedout;
static unsigned len(const char*s){unsigned n=0;while(s[n])n++;return n;}
static char *copy(char*d,const char*s){while((*d=*s++)!=0)d++;return d;}
static int pref(const char*s,const char*t){while(*t)if(*s++!=*t++)return 0;return 1;}
static int number(const char*s,u32*v,unsigned base){u32 n=0;unsigned d;if(!*s)return 0;while(*s){d=(u8)*s++;if(d>='0'&&d<='9')d-='0';else{d&=0xdf;if(d<'A'||d>'F')return 0;d=d-'A'+10;}if(d>=base||n>(0xffffffffUL-d)/base)return 0;n=n*base+d;}*v=n;return 1;}
static int ip(const char*s,u8*p){unsigned i,j,n;for(i=0;i<4;i++){n=j=0;while(*s>='0'&&*s<='9'){if(++j>3)return 0;n=n*10+*s++-'0';}if(!j||n>255)return 0;*p++=(u8)n;if(i<3){if(*s++!='.')return 0;}else if(*s)return 0;}return 1;}
static int nameok(const char*s){unsigned n=0,dot=0;while(*s){unsigned c=(u8)*s++;if(c=='.'){if(dot||!n)return 0;dot=1;n=0;continue;}if(c!='_'&&c!='-'&&!(c>='0'&&c<='9')){c&=0xdf;if(c<'A'||c>'Z')return 0;}if(++n>(dot?3:8))return 0;}return n!=0;}
static void put(unsigned o,u16 n){netstate[o]=(u8)n;netstate[o+1]=(u8)(n>>8);}
static int fill(void){int n;while((n=net_recv(buf,sizeof(buf)))==0){if((u16)(net_ticks()-tick)>=546){timedout=1;return 0;}}if(n<0)return 0;tick=net_ticks();pos=0;avail=n;return 1;}
static int bytein(void){if(pos==avail&&!fill())return -1;return buf[pos++];}
static int getline1(void){unsigned n=0;int c;while((c=bytein())>=0){if(c==13){if(bytein()!=10)return 0;line[n]=0;return 1;}if(c<32||n==sizeof(line)-1)return 0;line[n++]=(char)c;}return 0;}
static u32 crcstep(u32 c,const u8*p,unsigned n){unsigned j;while(n--){c^=*p++;for(j=0;j<8;j++)c=(c>>1)^((c&1)?0xedb88320UL:0);}return c;}
int __cdecl agent_main(void){unsigned ac=0,i,head=0,n;char *p,*q;u32 base,length=0,v,want=0,crc=0xffffffffUL;int f=-1,rc=2,haslen=0,hascrc=0,staged=0,connected=0;u8 target[4];
 say("LLDBOOTE 0.0.29\r\n$");tail(cmd);p=cmd;while(*p){while(*p==' '||*p=='\t')p++;if(!*p)break;if(ac==8)goto usage;av[ac++]=p;while(*p&&*p!=' '&&*p!='\t')p++;if(*p)*p++=0;}
 if(ac<6||ac>7||len(av[0])!=1||av[0][0]<'0'||av[0][0]>'2'||!number(av[1],&base,16)||base<0x200||base>0x3e0||(base&15)||!ip(av[2],netstate+3996)||!ip(av[3],netstate+4000)||!ip(av[4],target)||!nameok(av[5]))goto usage;
 if(av[0][0]!='2'&&(base&31))goto usage;
 if(ac==7){if(len(av[6])!=8||!number(av[6],&want,16))goto usage;hascrc=1;}
 /* Same subnet only, no gateway/DNS; transport routes direct to peer. */
 for(i=0;i<4;i++)if((netstate[3996+i]&netstate[4000+i])!=(target[i]&netstate[4000+i]))goto usage;
 put(3912,(u16)base);put(4052,av[0][0]-'0');put(4054,0x110);if(av[0][0]=='1')put(4050,2);put(4,8000);put(6,546);put(18,len(av[4]));for(i=0;i<len(av[4]);i++)netstate[20+i]=av[4][i];
 rc=6;if(!absent(av[5])||!absent(stage))goto done;f=makefile(stage);if(f<0)goto done;staged=1;
 rc=4;say("Connecting...\r\n$");connected=1;if(net_open())goto done;
 p=copy(req,"GET /");p=copy(p,av[5]);p=copy(p," HTTP/1.0\r\n\r\n");if(net_send(req,len(req)))goto done;tick=net_ticks();rc=7;
 if(!getline1()||!pref(line,"HTTP/1.0 200 "))goto done;
 while(1){if(!getline1())goto done;if(!*line)break;head+=len(line)+2;if(head>2048)goto done;if(pref(line,"Content-Length:")){q=line+15;while(*q==' ')q++;if(!number(q,&v,10)||v>16777216UL||(haslen&&v!=length))goto done;length=v;haslen=1;}if(pref(line,"Transfer-Encoding:")||pref(line,"Content-Encoding:"))goto done;}
 if(!haslen)goto done;
 while(length){if(pos==avail&&!fill())goto done;n=avail-pos;if(length<n)n=(unsigned)length;if(hascrc)crc=crcstep(crc,buf+pos,n);rc=6;if(writefile(f,buf+pos,n)!=(int)n)goto done;pos+=n;length-=n;rc=7;}
 if(pos!=avail)goto done;
 rc=8;if(hascrc&&(crc^0xffffffffUL)!=want)goto done;
 rc=6;if(closefile(f)){f=-1;goto done;}f=-1;if(renamefile(stage,av[5]))goto done;staged=0;rc=0;
 done:if(connected)net_close();if(f>=0)closefile(f);if(staged)erase(stage);if(timedout)rc=5;say(rc?"GET failed\r\n$":"OK\r\n$");return rc;
 usage:say("LLDBOOTE NIC BASE LOCAL-IP MASK HOST-IP FILE [CRC32]\r\n0=NE2000 1=PicoMEM 2=3C509B; BASE hex; same subnet\r\n$");say("Open Watcom runtime source: Sybase Open Watcom Public License 1.0; see LICENSES/WATCOM.TXT.\r\nhttps://github.com/open-watcom/open-watcom-v2/tree/master/bld/clib\r\n$");return 2;
}
