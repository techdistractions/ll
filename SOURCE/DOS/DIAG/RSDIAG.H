/* Foreground, exclusive serial diagnostics. Probe deliberately does not call
 * rs_begin: no ATH, AT&W, echo, pacing, flow or modem setting changes.
 * Use only with a disconnected data session and a dedicated serial modem.
 * Restore UART registers after every candidate, including failure. */
static char nd_text[512],nd_version[96],nd_ip[96];
static u16 nd_com,nd_div;
static u32 nd_baud;
static int nd_cancel(void);
#pragma aux nd_cancel="mov ah,1" "int 16h" "jz short N" "xor ah,ah" "int 16h" "cmp al,27" "jne short N" "mov ax,1" "jmp short D" "N:" "xor ax,ax" "D:" value [ax] modify [ax];
static int nd_rename(const char*,const char*);
#pragma aux nd_rename="push es" "push ds" "pop es" "mov ah,56h" "int 21h" "sbb ax,ax" "pop es" parm [dx] [di] value [ax] modify [ax];
static int nd_uart(u16 c,u16 d)
{
 rs_on=rs_fault=rs_closing=rs_abort_safe=0;rs_id=0;rs_head=rs_tail=0;rs_lsr=0;rs_set_error(0);
 rs_base=rs_biosbase(c-1);if(!rs_base||rs_base==65535)return 0;
 rs_saved_lcr=rs_in(rs_base+3);rs_out(rs_base+3,rs_saved_lcr&127);
 rs_saved_ier=rs_in(rs_base+1);rs_out(rs_base+1,0);
 rs_out(rs_base+3,128);rs_saved_div=rs_in(rs_base)|((u16)rs_in(rs_base+1)<<8);
 rs_out(rs_base,(u8)d);rs_out(rs_base+1,(u8)(d>>8));rs_out(rs_base+3,3);
 rs_saved_mcr=rs_in(rs_base+4);rs_out(rs_base+4,rs_saved_mcr|3);rs_on=1;
 /* Clear stale receive bytes while allowing the UART to settle. */
 {u16 start=net_ticks();while((u16)(net_ticks()-start)<3){if(rs_in(rs_base+5)&1)(void)rs_in(rs_base);}}
 return 1;
}
/* Collect complete text reply before printing. CR, LF and CRLF accepted;
 * exact echo ignored. Numeric OK supported, quiet mode is not detectable. */
static int nd_reply(const char*command,u16 deadline)
{
 unsigned n=0,total=0;u16 start;int c,l;char b[160];
 nd_text[0]=0;rs_phase=command;rs_fault=0;rs_set_error(0);
 if(rs_text(command)||rs_tx(13))return 0;
 start=net_ticks();
 while((u16)(net_ticks()-start)<deadline){
  if(rs_head==rs_tail){l=rs_collect();if(l<0)return 0;if(rs_head==rs_tail)continue;}
  c=rs_queue[rs_tail];rs_tail=(rs_tail+1)&63;
  if(c==13||c==10){if(!n)continue;b[n]=0;n=0;
   if(eq(b,command))continue;
   if(eq(b,"OK")||eq(b,"0"))return 1;
   if(eq(b,"ERROR")||eq(b,"4")||eq(b,"NO CARRIER"))return 0;
   {unsigned z=len(b),i;if(total+z+3>=sizeof(nd_text))return 0;
    if(total){nd_text[total++]='\r';nd_text[total++]='\n';}
    for(i=0;i<z;i++)nd_text[total++]=b[i];nd_text[total]=0;}
  }else if(c==17||c==19){continue;}
  else if(c<32||c>126||n>=sizeof(b)-1)return 0;
  else b[n++]=(char)c;
 }
 return 0;
}
static int nd_isversion(const char*s){unsigned dots=0,digits=0;while(*s){if(*s=='.'){if(!digits)return 0;dots++;digits=0;}else if(*s>='0'&&*s<='9')digits++;else return 0;s++;}return dots>=1&&digits!=0;}
static int nd_identify(u16 c,u16 d)
{
 int ok=0;if(!nd_uart(c,d))return 0;
 /* A plain AT followed by version query avoids treating any echoed command
  * or arbitrary OK from a different serial device as a detected modem. */
 if(nd_reply("AT",36)&&nd_reply("ATI4",54)&&len(nd_text)<sizeof(nd_version)&&nd_isversion(nd_text)){
  cp(nd_version,nd_text);nd_com=c;nd_div=d;nd_baud=115200UL/d;ok=1;
 }
 rs_close();return ok;
}
static u16 nd_bauddiv(u32 b){if(b==1200)return 96;if(b==2400)return 48;if(b==4800)return 24;if(b==9600)return 12;if(b==19200)return 6;if(b==38400)return 3;if(b==57600)return 2;if(b==115200UL)return 1;return 0;}
static int nd_find(int scan)
{
 static const u16 divisors[]={12,6,3,24,48,96,2,1};
 unsigned c,i;u16 first=nd_bauddiv(rs_baud);
 nd_com=0;
 if(rs_com>=1&&rs_com<=2&&first){val("First candidate COM=",rs_com);val("First candidate baud=",rs_baud);if(nd_identify(rs_com,first))return 1;}
 if(!scan)return 0;
 for(c=1;c<=4;c++){u16 base=rs_biosbase(c-1);if(!base)continue;val("BIOS COM=",c);val("UART base (decimal)=",base);
  for(i=0;i<sizeof(divisors)/sizeof(divisors[0]);i++){if(c==rs_com&&divisors[i]==first)continue;if(nd_cancel()){say("Probe cancelled.");return 0;}val("Trying baud=",115200UL/divisors[i]);if(nd_identify(c,divisors[i]))return 1;}
 }
 return 0;
}
static int nd_info(int detailed)
{
 int ipok=0;u8 a[4];
 val("Detected COM=",nd_com);val("Detected baud=",nd_baud);say("Firmware version:");say(nd_version);
 if(!nd_uart(nd_com,nd_div))return 0;
 if(nd_reply("ATI2",54)&&len(nd_text)<sizeof(nd_ip)){cp(nd_ip,nd_text);ipok=address(nd_ip,a)&&(a[0]|a[1]|a[2]|a[3]);say("Modem IP:");say(nd_ip);say(ipok?"Wi-Fi: IP assigned (Internet not tested).":"Wi-Fi: no valid nonzero IP reported.");}else say("Modem IP unavailable.");
 if(detailed){if(nd_reply("ATI",90)){say("Modem identification:");say(nd_text);}else say("Identification unavailable.");
  if(nd_reply("ATI3",90)){say("Wireless router connection:");say(nd_text);}else say("Wireless router information unavailable.");
  if(nd_reply("ATI6",54)){say("MAC:");say(nd_text);}else say("MAC unavailable.");
  if(nd_reply("ATI8",54)){say("Firmware build:");say(nd_text);}else say("Firmware build unavailable.");}
 rs_close();return ipok;
}
/* Atomic-ish DOS rename transaction. No changes to other sections or keys.
 * Restrict saves to an existing RS2WIFI config; do not convert Ethernet.
 * Use same directory as master, retain LL.BAK and refuse existing backup. */
static char nd_tmp[128],nd_backup[128];
#ifdef LLD_FULL
#define nd_new lld_scratch.diag
#else
static char nd_new[4352];
#endif
static int nd_append(unsigned*pos,const char*s,unsigned n){unsigned i;if(*pos+n>=sizeof(nd_new))return 0;for(i=0;i<n;i++)nd_new[(*pos)++]=s[i];return 1;}
static int nd_save(void)
{
 int f,n,network=0,sections=0,serial=0;unsigned j,used=0;char *p,*e,*q,*v;char key[64];
 if(nd_com>2||nd_baud>38400UL){say("Detected setting is outside current Lite Link transport limits; not saved.");return 0;}
 f=ll_open_master();if(f<0){say("No existing LL.INI; no save performed.");return 0;}
 n=rd(f,ini,sizeof(ini)-1);cl(f);if(n<=0||n==sizeof(ini)-1)return 0;ini[n]=0;
 j=len(ll_masterpath);while(j&&ll_masterpath[j-1]!='\\'&&ll_masterpath[j-1]!=':')j--;
 if(j+7>=sizeof(nd_tmp))return 0;cp(nd_tmp,ll_masterpath);cp(nd_backup,ll_masterpath);cp(nd_tmp+j,"LL.$$$");cp(nd_backup+j,"LL.BAK");
 p=ini;while(*p){unsigned count;int skip=0;e=p;while(*e&&*e!='\r'&&*e!='\n')e++;count=e-p;
  if(count<sizeof(key)){for(j=0;j<count;j++)key[j]=p[j];key[count]=0;q=trim(key);
   if(*q=='['){network=ieq(q,"[NETWORK]");if(network)sections++;}
   else if(network&&*q!=';'&&*q!='#'){v=q;while(*v&&*v!='=')v++;if(*v){*v++=0;q=trim(q);v=trim(v);
    if(ieq(q,"NIC")){if(!ieq(v,"RS2WIFI"))return 0;serial++;}
    if(ieq(q,"COM")||ieq(q,"BAUD"))skip=1;}}
  }else if(network){say("Oversized NETWORK line; no save.");return 0;}
  if(*e=='\r')e++;if(*e=='\n')e++;
  if(!skip&&!nd_append(&used,p,e-p))return 0;
  if(count<sizeof(key)&&network&&ieq(trim(key),"[NETWORK]")){if(used&&nd_new[used-1]!='\n'&&!nd_append(&used,"\r\n",2))return 0;
   cp(line,"COM=");num(line,nd_com);cp(line+len(line),"\r\nBAUD=");num(line,nd_baud);cp(line+len(line),"\r\n");if(!nd_append(&used,line,len(line)))return 0;}
  p=e;
 }
 if(used>=sizeof(ini)-1){say("Updated INI would exceed parser capacity.");return 0;}
 if(sections!=1||serial!=1){say("Expected exactly one RS2WIFI NETWORK section; no save.");return 0;}
 f=op(nd_backup);if(f>=0){cl(f);say("LL.BAK exists; preserve or rename it before another save.");return 0;}
 f=create(nd_tmp);if(f<0){say("Cannot create LL.$$$; no save.");return 0;}
 n=wr(f,nd_new,used);if(cl(f)<0||n!=(int)used){del(nd_tmp);return 0;}
 f=op(nd_tmp);if(f<0){del(nd_tmp);return 0;}n=rd(f,ini,sizeof(ini)-1);cl(f);if(n!=(int)used){del(nd_tmp);return 0;}for(j=0;j<used;j++)if(ini[j]!=nd_new[j]){del(nd_tmp);return 0;}
 if(nd_rename(ll_masterpath,nd_backup)){del(nd_tmp);return 0;}
 if(nd_rename(nd_tmp,ll_masterpath)){if(nd_rename(nd_backup,ll_masterpath))say("RESTORE LL.BAK to LL.INI manually.");else del(nd_tmp);return 0;}
 say("LL.INI updated. Original retained as LL.BAK.");return 1;
}
/* HTTP diagnostic: no disk writes; bounded Content-Length response only.
 * Use LLGET for redirects, chunked responses and saving files. */
static int nd_http(int speed)
{
 u8 data[128];char h[256];unsigned hn=0,i,status=0,headers=0;int header=1,gotlen=0,good=0,n;u32 length=0,total=0;u16 start,last,elapsed;
 if(!rs_hostname(host)||util_open())return 0;
 start=last=net_ticks();cp(line,"GET ");cp(line+len(line),path);cp(line+len(line)," HTTP/1.0\r\nHost: ");cp(line+len(line),host);if(port!=80){cp(line+len(line),":");num(line,port);}cp(line+len(line),"\r\nAccept-Encoding: identity\r\nConnection: close\r\n\r\n");
 if(util_send(line,len(line)))goto finish;
 while(1){n=util_recv(data,sizeof(data));if(n<0)break;if(!n){if((u16)(net_ticks()-last)>=timeout*18)break;continue;}last=net_ticks();
  for(i=0;i<(unsigned)n;i++){int c=data[i];if(header){if(++headers>8192)goto finish;if(c=='\r')continue;if(c=='\n'){h[hn]=0;if(!status){if(hn<12||!prefix(h,"HTTP/1.")||h[9]<'0'||h[9]>'9'||h[10]<'0'||h[10]>'9'||h[11]<'0'||h[11]>'9')goto finish;status=(h[9]-'0')*100+(h[10]-'0')*10+h[11]-'0';if(status<200||status>=300)goto finish;}
   else if(!hn){if(!gotlen)goto finish;header=0;}
   else if(prefix(h,"Content-Length:")){char *s=trim(h+15);u32 z=0;if(!*s)goto finish;while(*s){if(*s<'0'||*s>'9'||z>6553UL)goto finish;z=z*10+*s++-'0';}if(z>65535UL||(gotlen&&z!=length))goto finish;length=z;gotlen=1;}
   else if(prefix(h,"Transfer-Encoding:"))goto finish;hn=0;}else{if(c<32||hn==sizeof(h)-1)goto finish;h[hn++]=(char)c;}}
   else {if(total>=length)goto finish;total++;}}
  if(!header&&total==length){good=1;break;}
 }
 finish:elapsed=net_ticks()-start;val("HTTP status=",status);val("Body bytes=",total);val("BIOS ticks=",elapsed);if(speed&&elapsed)val("Approx bytes/sec=",total*182UL/((u32)elapsed*10UL));val("Modem payload RX=",rs_rxbytes);val("UART LSR error bits=",rs_lsr);if(!good)rs_report();util_close();return good;
}
static int nd_run(int configured,int probe)
{
 int ok=0,na=0;const char *verb=ac?av[0]:"INFO";
 if(probe){if(ac>2||(ac==2&&!ieq(av[1],"/SAVE"))){say("Usage: NETDIAG PROBE [/SAVE]");goto done;}
  say("Dedicated modem in command mode only. ESC cancels between attempts.");if(!nd_find(1)){say("No responsive firmware found. Check cable, command mode, echo/result settings.");goto done;}
  (void)nd_info(1);say("Recommended settings:");say("NIC=RS2WIFI");val("COM=",nd_com);val("BAUD=",nd_baud);if(nd_com>2||nd_baud>38400UL)say("Detected, but outside current Lite Link transport support.");ok=ac==1||nd_save();goto done;}
 if(!configured){say("Invalid LL.INI. Use NETDIAG PROBE.");goto done;}
 if(ieq(verb,"ARP")||ieq(verb,"LOOP")||ieq(verb,"PING")){say("Not applicable or not qualified on RS2WIFI. Use TCP or GET.");na=1;goto done;}
 if(ieq(verb,"INFO")||ieq(verb,"WIFI")||ieq(verb,"MAC")){if(ac>1)goto done;if(!nd_find(0)){say("No modem at configured settings. Try PROBE.");goto done;}ok=nd_info(1);goto done;}
 if(ieq(verb,"TCP")){if(ac!=3||len(av[1])>253||!rs_hostname(av[1])||!number(av[2],&port,10)||!port){say("Usage: NETDIAG TCP host port");goto done;}cp(host,av[1]);ok=util_open()==0;if(ok){say("TCP connection established.");util_close();}goto done;}
 if(ieq(verb,"GET")||ieq(verb,"SPEED")){if(ac!=2||!url(av[1])){say("Usage: NETDIAG GET or SPEED http://host/file");goto done;}ok=nd_http(ieq(verb,"SPEED"));goto done;}
 say("Commands: PROBE [/SAVE], INFO, WIFI, MAC, TCP host port, GET url, SPEED url");
 done:say(na?"NETDIAG NOT APPLICABLE":(ok?"NETDIAG EXIT PASS":"NETDIAG EXIT FAIL"));if(lf>=0)cl(lf);
#ifdef LLD_FULL
 return na?7:(ok?0:1);
#else
 return na?2:(ok?0:1);
#endif
}
