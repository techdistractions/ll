/* Prototype: the GET reader and PUT sender run exclusively. Reuse their
 * parser helpers, CRC, host/path/line storage and one network buffer. */
#define pp_host site
#define pp_path requestpath
#define pp_line http_line
#define pp_port siteport
#define pp_buf receivebuf
#define pp_pos pos
#define pp_count available
#define pp_crc crcstep
#define pp_len slen
#define pp_copy textcopy
#define pp_prefix http_prefix
#define pp_num http_num
#define pp_hex http_hex
#define pp_dec dec32
#define pp_str http_sendstr
static int pp_url(const char*s){unsigned i;if(!pp_prefix(s,"http://"))return 0;if(!http_url(s)||pp_path[0]!='/'||!pp_path[1])return 0;for(i=0;pp_path[i];i++)if(pp_path[i]=='?')return 0;return 1;}
static const char* pp_upload(const char*file,const char*url,unsigned long max){unsigned long size=0,crc=0xffffffffUL,done=0,check=0xffffffffUL,reply;unsigned headers=0;int f=-1,n,opened=0,seen=0;char dec[12],hex[9],*v;const char*err="Invalid HTTP URL";
 if(!pp_url(url))return err;err="Cannot read source";f=pp_openfile(file);if(f<0)return err;
 while((n=pp_readfile(f,pp_buf,sizeof(pp_buf)))>0){if((unsigned long)n>max-size){err="File exceeds upload limit";goto end;}size+=n;crc=pp_crc(crc,pp_buf,n);}if(n<0)goto end;if(pp_closefile(f)<0){f=-1;goto end;}f=-1;crc^=0xffffffffUL;
 f=pp_openfile(file);if(f<0)goto end;err="Network open failed";if(!pp_connect(pp_host,pp_port))goto end;opened=1;err="HTTP PUT send failed";
 pp_dec(dec,size);pp_hex(hex,crc);if(!pp_str("PUT ")||!pp_str(pp_path)||!pp_str(" HTTP/1.0\r\nHost: ")||!pp_str(pp_host))goto end;
 if(pp_port!=80){char port[12];pp_dec(port,pp_port);if(!pp_str(":")||!pp_str(port))goto end;}
 if(!pp_str("\r\nContent-Length: ")||!pp_str(dec)||!pp_str("\r\nX-CRC32: ")||!pp_str(hex)||!pp_str("\r\nConnection: close\r\n\r\n"))goto end;
 while(done<size){unsigned want=(size-done)>sizeof(pp_buf)?sizeof(pp_buf):(unsigned)(size-done);n=pp_readfile(f,pp_buf,want);if(n<=0||n>(int)want){err="Source changed during upload";goto end;}check=pp_crc(check,pp_buf,n);if(!pp_send(pp_buf,n))goto end;done+=n;pp_progress(done);}
 if(pp_readfile(f,pp_buf,1)!=0||(check^0xffffffffUL)!=crc){err="Source changed during upload";goto end;}n=pp_closefile(f);f=-1;if(n<0){err="Source close failed";goto end;}
 pp_pos=pp_count=0;lasttick=net_ticks();err="No verified HTTP reply; check host before retry";if(!readline(pp_line,sizeof(pp_line))||(!pp_prefix(pp_line,"HTTP/1.0 201 ")&&!pp_prefix(pp_line,"HTTP/1.1 201 ")))goto end;
 while(readline(pp_line,sizeof(pp_line))){headers+=pp_len(pp_line)+2;if(headers>8192)goto end;if(!pp_line[0]){if(seen){pp_complete(size,hex);err=0;}goto end;}if(pp_prefix(pp_line,"X-CRC32:")){v=pp_line+8;while(*v==' '||*v=='\t')v++;if(seen||pp_len(v)!=8||!pp_num(v,&reply,1)||reply!=crc)goto end;seen=1;}}
 end:if(f>=0)pp_closefile(f);if(opened)pp_disconnect();return err;}
