/* Win16 adaptation of Lite Link LLGET's HTTP/1.x bounded reader and
 * exclusive staging + CRC/disk readback algorithm. No TLS, no redirects,
 * no close-delimited body in this first utility qualification build.
 * The actual socket transport and CRC32 are shared with LLWSHELL/DOS. */
static char site[254],requestpath[256],http_line[512];static u16 siteport;
static u8 receivebuf[512],diskbuf[512];static unsigned pos,available,used;
static u32 total,crc,limit;static u16 lasttick;
static int http_eq(const char*a,const char*b){char x,y;do{x=*a++;y=*b++;if(x>='a'&&x<='z')x-=32;if(y>='a'&&y<='z')y-=32;if(x!=y)return 0;}while(x);return 1;}
static int http_prefix(const char*a,const char*b){char x,y;while(*b){x=*a++;y=*b++;if(x>='a'&&x<='z')x-=32;if(y>='a'&&y<='z')y-=32;if(x!=y)return 0;}return 1;}
static char* http_trim(char*s){char*e;while(*s==' '||*s=='\t')s++;e=s+slen(s);while(e>s&&(e[-1]==' '||e[-1]=='\t'))*--e=0;return s;}
/* Bounded decimal/hex parsing, no long division runtime dependency. */
static int http_num(const char*s,u32*out,unsigned hex){u32 v=0;unsigned d,n=0;while(*s){char c=*s++;if(c>='0'&&c<='9')d=c-'0';else if(hex&&c>='a'&&c<='f')d=c-'a'+10;else if(hex&&c>='A'&&c<='F')d=c-'A'+10;else return 0;if(hex){if(v>0x0fffffffUL)return 0;v=(v<<4)+d;}else{if(v>429496729UL||(v==429496729UL&&d>5))return 0;v=(v<<3)+(v<<1)+d;}n++;}if(!n)return 0;*out=v;return 1;}
static int http_url(const char*s){unsigned i=0;u32 p;char b[6];if(!http_prefix(s,"http://"))return 0;s+=7;siteport=80;while(*s&&*s!='/'&&*s!=':'&&*s!='?'){char c=*s++;if(i==253||!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'||c=='.'))return 0;site[i++]=c;}site[i]=0;if(!i)return 0;if(*s==':'){s++;i=0;while(*s&&*s!='/'&&*s!='?'){if(i==5)return 0;b[i++]=*s++;}b[i]=0;if(!http_num(b,&p,0)||!p||p>65535UL)return 0;siteport=(u16)p;}i=slen(s);if(i>254)return 0;if(!*s)textcopy(requestpath,"/");else{requestpath[0]=0;if(*s=='?')textcopy(requestpath,"/");textcopy(requestpath+slen(requestpath),s);}for(i=0;requestpath[i];i++)if((unsigned char)requestpath[i]<=32||(unsigned char)requestpath[i]>=127||requestpath[i]=='#')return 0;return 1;}
static int http_sendstr(const char*s){unsigned n=slen(s),z;while(n){z=n>128?128:n;if(!util_send(s,z))return 0;s+=z;n-=z;}return 1;}
static int nextbyte(void){int n;while(pos==available){n=util_recv(receivebuf,sizeof(receivebuf));if(n<0||n>(int)sizeof(receivebuf))return -1;if(!n){if((u16)(net_ticks()-lasttick)>=util_timeout())return -1;continue;}lasttick=net_ticks();pos=0;available=n;}return receivebuf[pos++];}
static int readline(char*s,unsigned cap){unsigned n=0;int c;while((c=nextbyte())>=0){if(c=='\r'){if(nextbyte()!='\n')return 0;s[n]=0;return 1;}if(c=='\n'||!c||n+1==cap)return 0;s[n++]=(char)c;}return 0;}
static int flushdisk(int f){if(!used)return 1;if(plat_write(f,diskbuf,used)!=(int)used)return 0;used=0;http_progress(total);return 1;}
static int bodybyte(int f,int c){if(c<0||total>=limit)return 0;diskbuf[used++]=(u8)c;crc=crcstep(crc,diskbuf+used-1,1);total++;return used!=sizeof(diskbuf)||flushdisk(f);}
static void http_hex(char*s,u32 n){unsigned i;const char*h="0123456789ABCDEF";for(i=0;i<8;i++){s[7-i]=h[(unsigned)n&15];n>>=4;}s[8]=0;}
static int http_fetch(const char*url,const char*out,int boot,u16 com,u16 baud,const char*expected){unsigned status,headerbytes=0;u32 length=0,chunk,left,want=0,diskcrc=0xffffffffUL,size=0;int n,f=-1,good=0,haslength=0,chunked=0,staged=0,opened=0;char *v,b[8];const char*err="Invalid HTTP URL";const char *tmp=http_stage;
 total=used=pos=available=0;crc=0xffffffffUL;if(!http_url(url))goto done;if(boot&&!*expected){err="CRC32 required (8 hex digits)";goto done;}if(*expected&&(slen(expected)!=8||!http_num(expected,&want,1))){err="Invalid CRC32 (8 hex digits)";goto done;}
 if(plat_attr(out)>=0||http_eq(out,tmp)){err="Destination exists or reserved";goto done;}err="Cannot open network / check LL.INI";if(!util_open(site,siteport,boot,com,baud))goto done;opened=1;limit=util_limit();err="HTTP request failed";
 if(!http_sendstr("GET ")||!http_sendstr(requestpath)||!http_sendstr(" HTTP/1.0\r\nHost: ")||!http_sendstr(site))goto done;
 if(siteport!=80){unsigned j=6;u16 p=siteport;b[6]=0;do{b[--j]=(char)('0'+p%10);p/=10;}while(p);if(!http_sendstr(":")||!http_sendstr(b+j))goto done;}
 if(!http_sendstr("\r\nUser-Agent: LiteLink-LLW/" LL_VERSION "\r\nAccept-Encoding: identity\r\nConnection: close\r\n\r\n"))goto done;
 lasttick=net_ticks();err="HTTP status/header failure";if(!readline(http_line,sizeof(http_line))||!http_prefix(http_line,"HTTP/1.")||slen(http_line)<12||http_line[8]!=' '||http_line[9]<'0'||http_line[9]>'9'||http_line[10]<'0'||http_line[10]>'9'||http_line[11]<'0'||http_line[11]>'9')goto done;
 status=(http_line[9]-'0')*100+(http_line[10]-'0')*10+http_line[11]-'0';if(status<200||status>=300){err="HTTP non-2xx (redirects not followed)";goto done;}
 while(1){if(!readline(http_line,sizeof(http_line)))goto done;headerbytes+=slen(http_line)+2;if(headerbytes>8192)goto done;if(!*http_line)break;if(http_prefix(http_line,"Content-Length:")){u32 a;if(!http_num(http_trim(http_line+15),&a,0)||a>limit||(haslength&&a!=length))goto done;length=a;haslength=1;}else if(http_prefix(http_line,"Transfer-Encoding:")){if(chunked||!http_eq(http_trim(http_line+18),"chunked"))goto done;chunked=1;}else if(http_prefix(http_line,"Content-Encoding:")&&!http_eq(http_trim(http_line+17),"identity"))goto done;}
 if(haslength==chunked){err="Require length or chunked response";goto done;}
 err="Cannot create exclusive staging file";f=plat_create(tmp);if(f<0)goto done;staged=1;err="Incomplete or invalid HTTP body";
 if(chunked){while(1){if(!readline(http_line,sizeof(http_line)))goto done;v=http_line;while(*v&&*v!=';')v++;*v=0;if(!http_num(http_trim(http_line),&chunk,1)||chunk>limit-total)goto done;if(!chunk){unsigned trailers=0;do{if(!readline(http_line,sizeof(http_line)))goto done;trailers+=slen(http_line)+2;if(trailers>8192)goto done;}while(*http_line);break;}for(left=0;left<chunk;left++)if(!bodybyte(f,nextbyte()))goto done;if(nextbyte()!='\r'||nextbyte()!='\n')goto done;}}
 else for(left=0;left<length;left++)if(!bodybyte(f,nextbyte()))goto done;
 if(!flushdisk(f))goto done;n=plat_close(f);f=-1;if(n<0)goto done;util_close();opened=0;
 err="Disk readback failed";f=plat_open(tmp);if(f<0)goto done;while((n=plat_read(f,diskbuf,sizeof(diskbuf)))>0){diskcrc=crcstep(diskcrc,diskbuf,n);size+=n;}if(n<0||size!=total||diskcrc!=crc)goto done;n=plat_close(f);f=-1;if(n<0)goto done;
 err="Expected CRC32 mismatch";if(*expected&&(crc^0xffffffffUL)!=want)goto done;err="Cannot commit destination";if(plat_attr(out)>=0||plat_rename(tmp,out)<0)goto done;staged=0;good=1;
 done:if(f>=0)plat_close(f);if(opened)util_close();if(staged)plat_delete(tmp);if(good){char result[9];http_hex(result,crc^0xffffffffUL);http_complete(total,result);}else http_error(err);return good;}
