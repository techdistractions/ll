/* b30 W01: EOF-framed, plain TCP text queries. Included by LLNETCLI.C only.
 * Reuse COMMON.C's config, transport and the existing 512-byte file buffer.
 * EOF-aware TCP receive shared across native Ethernet and RS2WiFi.
 */
static int lookup_main(int finger){
 const char *q,*dest;char *at;unsigned n,i;int got,rc=5;u16 tick,p;
 u32 total=0;
 args();
 if(finger){
  if(ac<1||ac>2)return 2;
  q=av[0];at=av[0];while(*at&&*at!='@')at++;
  if(!*at)return 2;*at++=0;dest=at;p=79;
  if(ac==2&&(!number(av[1],&p,10)||!p))return 2;
 }else{
  if(ac<1||ac>3)return 2;
  q=av[0];dest=ac>1?av[1]:"whois.iana.org";p=43;
  if(ac==3&&(!number(av[2],&p,10)||!p))return 2;
  if(!*q)return 2;
 }
 if(!rs_hostname(dest))return 2;
 n=len(q);if(n+3>sizeof(path))return 2;
 for(i=0;i<n;i++)if((u8)q[i]<33||(u8)q[i]>126||q[i]=='@')return 2;
 if(!config()){say("Invalid/missing LL.INI; no network operation.");return 3;}
 cp(host,dest);port=p;cp(path,q);path[n++]='\r';path[n++]='\n';path[n]=0;
 setup();
 if(util_open()){val("Connect failure code=",word(3884));rc=4;goto done;}
 if(util_send(path,n)){say("Query send failed.");goto done;}
 tick=net_ticks();
 for(;;){
  got=util_stream_recv(lld_filebuf,blocksize);
  if(got<0){if(got==-1)rc=0;else say("Receive failed; output may be incomplete.");break;}
  if(!got){if((u16)(net_ticks()-tick)>=timeout*18){say("Receive timeout; output may be incomplete.");break;}continue;}
  tick=net_ticks();
  if((unsigned)got>blocksize||total+(unsigned)got>65536UL){say("Response limit exceeded; output incomplete.");rc=7;break;}
  total+=(unsigned)got;
  /* No terminal escapes, DOS EOF bytes or arbitrary control codes. */
  for(i=0;i<(unsigned)got;i++)if((lld_filebuf[i]<32&&lld_filebuf[i]!=9&&lld_filebuf[i]!=10&&lld_filebuf[i]!=13)||lld_filebuf[i]>126)lld_filebuf[i]='?';
  if(wr(1,lld_filebuf,(unsigned)got)!=got){say("Output write failed.");rc=6;break;}
 }
 done:util_close();return rc;
}
