static int config(void){int f,n;char*s,*e,*v;u16 seen=0,tmp;int skipsection=0;
#ifdef LITELINK
f=ll_open_master();
#else
f=dopen("AUTOUAT.INI");
#endif
if(f<0)return 0;n=dread(f,inibuf,sizeof(inibuf)-1);dclose(f);if(n<1||n==sizeof(inibuf)-1)return 0;inibuf[n]=0;s=inibuf;
 while(*s){while(*s=='\r'||*s=='\n')s++;if(!*s)break;e=s;while(*e&&*e!='\r'&&*e!='\n')e++;if(*e)*e++=0;
 if(*s=='['){
#ifdef LITELINK
 skipsection=!(same(s,"[NETWORK]")||same(s,"[SHELL]")||same(s,"[EXECUTION]"));
#endif
 s=e;continue;}if(*s==';'||*s=='#'||skipsection){s=e;continue;}v=s;while(*v&&*v!='=')v++;if(!*v)return 0;*v++=0;
 if(same(s,"DNS")||same(s,"IRQ")){}
 else if(same(s,"BLOCKSIZE")){if(!number(v,&transferblock,0)||(transferblock!=128&&transferblock!=256&&transferblock!=512))return 0;}
 else if(same(s,"MAC")){if(!macconfig(v))return 0;textcopy(macoverride,v);}
 else if(same(s,"MACFORMAT")){macformat_seen=1;if(same(v,"AUTO"))macmode=0;else if(same(v,"DOUBLED"))macmode=1;else if(same(v,"PACKED"))macmode=2;else return 0;}
 else if(same(s,"NIC")){if(same(v,"NE2000"))nictype=0;else if(same(v,"PICOMEM"))nictype=1;else if(same(v,"3C509")||same(v,"3C509B"))nictype=2;else if(same(v,"RS2WIFI"))nictype=3;else return 0;}
 else if(same(s,"COM")){if(!number(v,&rs_com,0)||rs_com<1||rs_com>2)return 0;}
 else if(same(s,"RXPACK")){
#ifdef LLD_SHARED_RS
 if(!number(v,&rs_rxpack,0)||(rs_rxpack!=128&&rs_rxpack!=256))return 0;
#else
 if(!number(v,&tmp,0)||(tmp!=128&&tmp!=256))return 0; /* LLW keeps its 128-byte packet limit */
#endif
 }
 else if(same(s,"IRQRX")||same(s,"IRQTX")){if(!same(v,"ON")&&!same(v,"OFF"))return 0; /* DOS-only IRQ toggles; Windows owns COMM interrupts. */}
 else if(same(s,"PACE")){if(!number(v,&rs_pace,0)||rs_pace>20)return 0;}
 else if(same(s,"BAUD")){if(!number(v,&rs_baud,0)||(rs_baud!=1200&&rs_baud!=2400&&rs_baud!=4800&&rs_baud!=9600&&rs_baud!=19200&&rs_baud!=38400))return 0;}
 else if(same(s,"IDPORT")){if(!number(v,&idport,1)||idport<0x100||idport>0x1f0||(idport&15))return 0;}
 else if(same(s,"NICBASE")){if(!number(v,&nic,1)||nic<0x200||nic>0x3e0||(nic&15))return 0;seen|=1;}
 else if(same(s,"IP")){if(!addr(v,ip))return 0;seen|=2;}
 else if(same(s,"NETMASK")){if(!addr(v,mask))return 0;seen|=4;}
 else if(same(s,"GATEWAY")){if(!addr(v,gate))return 0;seen|=8;}
 else if(same(s,"HOST")){u8 a[4];if(slen(v)>15||!addr(v,a))return 0;textcopy(host,v);seen|=16;}
 else if(same(s,"PORT")){if(!number(v,&port,0)||!port)return 0;seen|=32;}
 else if(same(s,"ROOT")){if(!*v||slen(v)>63)return 0;textcopy(root,v);seen|=64;}
 else if(same(s,"TIMEOUT")){if(!number(v,&tmp,0)||tmp<2||tmp>300)return 0;timeout=tmp*18;seen|=128;}
 else if(same(s,"RETRIES")){if(!number(v,&retries,0)||retries>100)return 0;seen|=256;}
 else if(same(s,"RETRYDELAY")){if(!number(v,&tmp,0)||tmp>60)return 0;retryticks=tmp*18;seen|=512;}
 else if(same(s,"ALLOWRUN")){if(same(v,"ON"))allowrun=1;else if(same(v,"OFF"))allowrun=0;else return 0;}
 else if(same(s,"RUNTIMEOUT")){if(!number(v,&tmp,0))return 0;}
 else if(same(s,"OUTPUTLIMIT")){if(!number(v,&tmp,0))return 0;}
 else if(same(s,"JOBMEM")){if(same(v,"ON"))jobmem=1;else if(same(v,"OFF"))jobmem=0;else return 0;}
 else if(same(s,"MODE")){if(same(v,"MANAGER"))manager_mode=1;else if(same(v,"AGENT"))manager_mode=0;else return 0;}
 else if(same(s,"REQUEST")){if(*v&&!valid(v))return 0;textcopy(request,v);}
 else return 0;s=e;
 }if(nictype==3){return (seen&1008)==1008;}if(nictype!=2&&(nic&31))return 0;if(nictype==1&&!macformat_seen)macmode=2;return seen==1023;}
static int wireout(const u8*p,unsigned n){return net_send(p,n)==0;}
/* RS2WIFI is a foreground pull transport: an empty response means the
 * complete modem packet has been consumed and no payload is in flight.
 * Service BIOS keys/rendering here, not inside UART byte receive loops.
 * Limit empty pulls to roughly one per BIOS tick. Native Ethernet retains
 * its existing assembly-level UI servicing and timing. */
static int wirein(u8*p,unsigned n){u16 t=net_ticks(),idle;int r;while(n){
 r=net_recv(p,n);if(r<0)return 0;
 if(r){n-=r;p+=r;t=net_ticks();}
 else if(nictype==3){
  idle=net_ticks();++rs_ui_waits;ui_idle();
  while((u16)(net_ticks()-idle)<1)ui_idle();
  if(rs_ui_boundary()){rs_boundary_abort();return 0;}
  if((u16)(net_ticks()-t)>=rs_waitlimit){rs_phase="AUAT inactivity after empty packets";rs_abort_safe=1;rs_error(809);return 0;}
 }else{
#ifdef LLD_SHARED_RS
  if(ui_waiting_command)ui_idle();
#endif
  if((u16)(net_ticks()-t)>=timeout)return 0;
 }
 }return 1;}
static int exists(const char*s){int f=dopen(s);if(f<0)return 0;dclose(f);return 1;}
#ifdef LLD_SHARED_RS
#define recvfile lld_recvfile_raw
#define sendfile lld_sendfile_raw
#endif
static int recvfile(void){char name[13];u32 size,cwant,c=0xffffffffUL,total=0,acked=0;int f,k,err=OK,n;
 last_file_status=INVALID;if(plen!=21)return statusout(READY,INVALID);copy(name,payload,13);if(name[12]!=0||!valid(name))return statusout(READY,INVALID);size=get32(payload+13);cwant=get32(payload+17);
 if(exists(name)){last_file_status=EXISTS;return statusout(READY,EXISTS);}
 /* A single DOS process owns this fixed reserved staging name. It is never a valid remote name. */
 if(exists("AUTOUAT.$$$")){last_file_status=IOERR;return statusout(READY,IOERR);}
 f=dcreate("AUTOUAT.$$$");if(f<0){last_file_status=IOERR;return statusout(READY,IOERR);}
 if(!statusout(READY,OK)){dclose(f);ddelete("AUTOUAT.$$");return 0;}
 transferstatus("Receiving",name,0,size);
 while(1){k=framein();if(k==END&&plen==0)break;if(k!=DATA||!plen){err=PROTOCOL;break;}n=plen;if(total>size||(u32)n>size-total){err=INTEGRITY;break;}if(dwrite(f,payload,n)!=n){err=IOERR;break;}
#ifdef LLD_SHARED_RS
 xfer_bytes=total+(u32)n;
#endif
 total+=n;c=crcstep(c,payload,n);if(llflow_enabled&&llflow_due(total,acked)){if(!llflow_ack_out(total)){err=IOERR;break;}acked=total;if(total<size)transferstatus("Receiving",name,total,size);}else if(!llflow_enabled&&total<size&&((nictype==3&&((total>>10)!=((total-(u32)n)>>10)))||(nictype!=3&&total&&!(total&8191UL))))transferstatus("Receiving",name,total,size);
#ifdef LLD_SHARED_RS
 xfer_step(total,0);
#endif
 }
 if(total==size&&err==OK)transferstatus("Verifying CRC",name,total,size);
 if(dclose(f)<0)err=IOERR;if(total!=size||(c^0xffffffffUL)!=cwant)err=INTEGRITY;
 if(err==OK){if(drename("AUTOUAT.$$$",name)<0)err=IOERR;}
 if(err!=OK){ddelete("AUTOUAT.$$$");screenerror("Receive failed",err);}else{transferstatus("Received",name,total,size);screenline("Receive complete; CRC verified. Waiting for host requests.");}last_file_status=err;lognum(name,err);if(k<0||k==DATA)return 0;return statusout(RESULT,err);}
static int sendfile(const char*name){int f,n,st;u32 size=0,sent=0,c=0xffffffffUL,acked=0;u8 meta[21];
 last_file_status=INVALID;if(!valid(name))return statusout(RESULT,INVALID);f=dopen(name);if(f<0){last_file_status=MISSING;return statusout(RESULT,MISSING);}
#ifdef LLD_SHARED_RS
 xfer_preparing(name);
#else
 transferstatus("Preparing CRC",name,0,0);
#endif
 while((n=dread(f,filebuf,transferblock))>0){size+=n;c=crcstep(c,filebuf,n);}dclose(f);if(n<0)return statusout(RESULT,IOERR);
 zero(meta,21);textcopy((char*)meta,name);set32(meta+13,size);set32(meta+17,c^0xffffffffUL);
 if(!frameout(PUT,meta,21))return 0;st=statusin(READY);last_file_status=st;if(st<0)return 0;if(st!=OK)return 1;f=dopen(name);if(f<0)return 0;
 transferstatus("Sending",name,0,size);
 while((n=dread(f,filebuf,transferblock))>0){if(!frameout(DATA,filebuf,n)){dclose(f);return 0;}
#ifdef LLD_SHARED_RS
 xfer_bytes=sent+(u32)n;
#endif
 sent+=n;if(llflow_enabled&&llflow_due(sent,acked)){if(!llflow_ack_in(sent)){dclose(f);return 0;}acked=sent;if(acked<size)transferstatus("Sending",name,acked,size);}else if(!llflow_enabled&&sent<size&&((nictype==3&&((sent>>10)!=((sent-(u32)n)>>10)))||(nictype!=3&&sent&&!(sent&8191UL))))transferstatus("Sending",name,sent,size);
#ifdef LLD_SHARED_RS
 xfer_step(sent,0);
#endif
 }dclose(f);if(n<0)return 0;
 if(sent==size)transferstatus("Verifying CRC",name,sent,size);
 if(!frameout(END,0,0))return 0;st=statusin(RESULT);last_file_status=st;lognum(name,(u16)st);if(st==OK){transferstatus("Sent",name,sent,size);screenline("Send complete; host verified CRC. Waiting for host requests.");}else screenerror("Send failed",(u16)st);return st>=0;}

#ifdef LLD_SHARED_RS
#undef recvfile
#undef sendfile
static int recvfile (void){int r;xfer_begin(0);r=lld_recvfile_raw();xfer_end(r);return r;}
static int sendfile(const char*name){int r;xfer_begin(1);r=lld_sendfile_raw(name);xfer_end(r);return r;}
#endif
