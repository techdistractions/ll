/* Shared bounded HTTP PUT client. No CRT, TLS, or automatic retries.
 * Caller provides file/network adapters. One 512-byte buffer, two file passes.
 * Success requires 201 and matching X-CRC32 from Lite Link receiver. */
static char pp_host[254],pp_path[256],pp_line[512];
static unsigned pp_port;
#ifdef LLD_FULL
#define pp_buf lld_filebuf
#else
static unsigned char pp_buf[512];
#endif
static unsigned pp_pos,pp_count;
#ifdef LLD_FULL
#define pp_crc crcstep
#else
static unsigned long pp_crc(unsigned long c,const unsigned char *p,unsigned n){unsigned i;while(n--){c^=*p++;for(i=0;i<8;i++)c=(c>>1)^((c&1)?0xedb88320UL:0);}return c;}
#endif
#ifdef LLD_FULL
#define pp_len len
#else
static unsigned pp_len(const char*s){unsigned n=0;while(s[n])n++;return n;}
#endif
#ifdef LLD_FULL
#define pp_copy cp
#else
static void pp_copy(char*d,const char*s){while((*d++=*s++)!=0);}
#endif
#ifdef LLD_FULL
#define pp_upper upper
#else
static char pp_upper(char c){return c>='a'&&c<='z'?c-32:c;}
#endif
#ifdef LLD_FULL
#define pp_prefix prefix
#else
static int pp_prefix(const char*a,const char*b){while(*b)if(pp_upper(*a++)!=pp_upper(*b++))return 0;return 1;}
#endif
static int pp_num(const char*s,unsigned long*v,int hex){unsigned long n=0;unsigned d,k=0;char c;while(*s){c=pp_upper(*s++);if(c>='0'&&c<='9')d=c-'0';else if(hex&&c>='A'&&c<='F')d=c-'A'+10;else return 0;if(hex){if(n>0xfffffffUL)return 0;n=(n<<4)+d;}else{if(n>429496729UL||(n==429496729UL&&d>5))return 0;n=(n<<3)+(n<<1)+d;}k++;}*v=n;return k!=0;}
#ifdef LLD_FULL
#define pp_hex hex32
#else
static void pp_hex(char*s,unsigned long n){unsigned i;for(i=0;i<8;i++){s[7-i]="0123456789ABCDEF"[n&15];n>>=4;}s[8]=0;}
#endif
#ifdef LLD_FULL
static void pp_dec(char*s,unsigned long n){*s=0;lld_decimal(s,n);}
#else
static void pp_dec(char*s,unsigned long n){static const unsigned long powers[]={1000000000UL,100000000UL,10000000UL,1000000UL,100000UL,10000UL,1000UL,100UL,10UL,1UL};unsigned i;int start=0;for(i=0;i<10;i++){char c='0';while(n>=powers[i]){n-=powers[i];c++;}if(c!='0'||start||i==9){*s++=c;start=1;}}*s=0;}
#endif
static int pp_url(const char*s){unsigned i=0;unsigned long p;char b[6],c;if(pp_prefix(s,"http://"))s+=7;pp_port=80;while(*s&&*s!=':'&&*s!='/'){c=*s++;if(i==253||!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='.'||c=='-'))return 0;pp_host[i++]=c;}pp_host[i]=0;if(!i)return 0;if(*s==':'){s++;i=0;while(*s&&*s!='/'){if(i==5)return 0;b[i++]=*s++;}b[i]=0;if(!pp_num(b,&p,0)||!p||p>65535UL)return 0;pp_port=(unsigned)p;}if(*s!='/'||!s[1]||pp_len(s)>254)return 0;for(i=0;s[i];i++)if((unsigned char)s[i]<=32||(unsigned char)s[i]>=127||s[i]=='#'||s[i]=='?')return 0;pp_copy(pp_path,s);return 1;}
static int pp_str(const char*s){unsigned n=pp_len(s),z;while(n){z=n>128?128:n;if(!pp_send(s,z))return 0;s+=z;n-=z;}return 1;}
static int pp_byte(void){int n;while(pp_pos==pp_count){n=pp_recv(pp_buf,sizeof(pp_buf));if(n<=0||n>(int)sizeof(pp_buf))return -1;pp_pos=0;pp_count=n;}return pp_buf[pp_pos++];}
static int pp_readline(void){unsigned n=0;int c;while((c=pp_byte())>=0){if(c=='\r'){if(pp_byte()!='\n')return 0;pp_line[n]=0;return 1;}if(c=='\n'||!c||n+1==sizeof(pp_line))return 0;pp_line[n++]=(char)c;}return 0;}
static const char* pp_upload(const char*file,const char*url,unsigned long max){unsigned long size=0,crc=0xffffffffUL,done=0,check=0xffffffffUL,reply;unsigned headers=0;int f=-1,n,opened=0,seen=0;char dec[12],hex[9],*v;const char*err="Invalid HTTP URL";
 if(!pp_url(url))return err;err="Cannot read source";f=pp_openfile(file);if(f<0)return err;
 while((n=pp_readfile(f,pp_buf,sizeof(pp_buf)))>0){if((unsigned long)n>max-size){err="File exceeds upload limit";goto end;}size+=n;crc=pp_crc(crc,pp_buf,n);}if(n<0)goto end;if(pp_closefile(f)<0){f=-1;goto end;}f=-1;crc^=0xffffffffUL;
 f=pp_openfile(file);if(f<0)goto end;err="Network open failed";if(!pp_connect(pp_host,pp_port))goto end;opened=1;err="HTTP PUT send failed";
 pp_dec(dec,size);pp_hex(hex,crc);if(!pp_str("PUT ")||!pp_str(pp_path)||!pp_str(" HTTP/1.0\r\nHost: ")||!pp_str(pp_host))goto end;
 if(pp_port!=80){char port[12];pp_dec(port,pp_port);if(!pp_str(":")||!pp_str(port))goto end;}
 if(!pp_str("\r\nContent-Length: ")||!pp_str(dec)||!pp_str("\r\nX-CRC32: ")||!pp_str(hex)||!pp_str("\r\nConnection: close\r\n\r\n"))goto end;
 while(done<size){unsigned want=(size-done)>sizeof(pp_buf)?sizeof(pp_buf):(unsigned)(size-done);n=pp_readfile(f,pp_buf,want);if(n<=0||n>(int)want){err="Source changed during upload";goto end;}check=pp_crc(check,pp_buf,n);if(!pp_send(pp_buf,n))goto end;done+=n;pp_progress(done);}
 if(pp_readfile(f,pp_buf,1)!=0||(check^0xffffffffUL)!=crc){err="Source changed during upload";goto end;}n=pp_closefile(f);f=-1;if(n<0){err="Source close failed";goto end;}
 pp_pos=pp_count=0;err="No verified HTTP reply; check host before retry";if(!pp_readline()||(!pp_prefix(pp_line,"HTTP/1.0 201 ")&&!pp_prefix(pp_line,"HTTP/1.1 201 ")))goto end;
 while(pp_readline()){headers+=pp_len(pp_line)+2;if(headers>8192)goto end;if(!pp_line[0]){if(seen){pp_complete(size,hex);err=0;}goto end;}if(pp_prefix(pp_line,"X-CRC32:")){v=pp_line+8;while(*v==' '||*v=='\t')v++;if(seen||pp_len(v)!=8||!pp_num(v,&reply,1)||reply!=crc)goto end;seen=1;}}
 end:if(f>=0)pp_closefile(f);if(opened)pp_disconnect();return err;}
