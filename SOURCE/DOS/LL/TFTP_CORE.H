/* RFC 1350 octet-mode client. No DOS/serial calls inside this core.
 * Caller owns one UDP channel and a local file. No option negotiation.
 * Transfer IDs are UDP ports, not TCP stream identifiers. */
#ifndef LL_TFTP_CORE_H
#define LL_TFTP_CORE_H
static u8 tf_tx[516];
static u16 tf_tid,tf_initial,tf_interval,tf_remote_error;
static unsigned tf_retries,tf_txlen;
static u32 tf_total,tf_limit;
static u16 tf_word(const u8 *p){return ((u16)p[0]<<8)|p[1];}
static void tf_header(u8 *p,u16 op,u16 block){p[0]=(u8)(op>>8);p[1]=(u8)op;p[2]=(u8)(block>>8);p[3]=(u8)block;}
static void tf_error(u16 tid,u16 code){u8 packet[5];tf_header(packet,5,code);packet[4]=0;(void)ll_udp_send(packet,5,tid);}
/* Wait for the exact next packet. Reuse the last outbound packet on timeout.
 * Duplicate DATA is ACKed without writing twice. Duplicate ACK is ignored.
 * Only a valid first response establishes the server transfer port. */
static int tf_wait(u16 opcode,u16 block,int *size){unsigned attempt;u16 start,op,b;int n;
 for(attempt=0;attempt<=tf_retries;attempt++){
  if(ll_udp_send(tf_tx,tf_txlen,tf_tid?tf_tid:tf_initial))return 5;
  start=net_ticks();
  while((u16)(net_ticks()-start)<tf_interval){
   n=ll_udp_poll();if(n<0)return 5;if(n<4||n>516||!ll_udp_source)continue;
   if(tf_tid&&ll_udp_source!=tf_tid){tf_error(ll_udp_source,5);continue;}
   op=tf_word(ll_udp_rx);b=tf_word(ll_udp_rx+2);
   if(op==5&&n>=5&&ll_udp_rx[n-1]==0){tf_remote_error=b;return 7;}
   if(op!=opcode||(opcode==4&&n!=4))continue;
   if(b==block){if(!tf_tid)tf_tid=ll_udp_source;*size=n;return 0;}
   if(tf_tid&&opcode==3&&b==(u16)(block-1)){
    if(ll_udp_send(tf_tx,tf_txlen,tf_tid))return 5;
   }
  }
 }
 return 5;
}
static void tf_dally(u16 block){u16 start=net_ticks();int n;
 /* Bounded final ACK replay; local file is already closed. */
 while((u16)(net_ticks()-start)<(u16)(tf_interval*2)){
  n=ll_udp_poll();if(n<0)break;if(n<4||n>516||!ll_udp_source)continue;
  if(ll_udp_source!=tf_tid){tf_error(ll_udp_source,5);continue;}
  if(tf_word(ll_udp_rx)==3&&tf_word(ll_udp_rx+2)==block)
   if(ll_udp_send(tf_tx,tf_txlen,tf_tid))break;
 }
}
static int tf_remote_valid(const char *s){unsigned n=0;if(!*s)return 0;while(*s){if((u8)*s<33||(u8)*s>126||++n>sizeof(tf_tx)-9)return 0;++s;}return 1;}
static int tf_run(int upload,const char *remote,u16 initial,u16 interval,unsigned retries,u32 maxbytes){
 unsigned i=2;int n,rc;u16 block=1;const char *s;
 tf_tid=0;tf_initial=initial;tf_interval=interval;tf_retries=retries;tf_limit=maxbytes;tf_total=0;tf_remote_error=0;
 if(!initial||!interval||interval>10000||retries>5||!tf_remote_valid(remote))return 2;
 tf_tx[0]=0;tf_tx[1]=(u8)(upload?2:1);
 for(s=remote;*s;s++)tf_tx[i++]=(u8)*s;
 tf_tx[i++]=0;for(s="octet";*s;s++)tf_tx[i++]=(u8)*s;tf_tx[i++]=0;tf_txlen=i;
 if(upload){
  rc=tf_wait(4,0,&n);if(rc)return rc;
  for(;;){
   n=tf_file_read(tf_tx+4,512);if(n<0||n>512){tf_error(tf_tid,0);return 6;}
   if(tf_total+(unsigned)n>tf_limit){tf_error(tf_tid,3);return 8;}
   tf_header(tf_tx,3,block);tf_txlen=(unsigned)n+4;
   /* Save data length: tf_wait reports received ACK length. */
   rc=tf_wait(4,block,&n);if(rc)return rc;
   tf_total+=tf_txlen-4;
   if(tf_txlen<516)return tf_file_finish()?6:0;
   if(block==65535U){tf_error(tf_tid,3);return 8;}++block;
  }
 }
 for(;;){
  rc=tf_wait(3,block,&n);if(rc)return rc;n-=4;
  if(tf_total+(unsigned)n>tf_limit){tf_error(tf_tid,3);return 8;}
  if(n&&tf_file_write(ll_udp_rx+4,(unsigned)n)!=n){tf_error(tf_tid,3);return 6;}
  tf_total+=(unsigned)n;tf_header(tf_tx,4,block);tf_txlen=4;
  if(n<512){
   if(tf_file_finish()){tf_error(tf_tid,3);return 6;}
   if(ll_udp_send(tf_tx,4,tf_tid))return 5;
   tf_dally(block);return 0;
  }
  if(block==65535U){tf_error(tf_tid,3);return 8;}++block;
 }
}
#endif
