/* Host-side deterministic protocol tests; no DOS or NIC emulation. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;
static u16 ll_udp_source;
static u8 ll_udp_rx[516];
static u16 clocktick;
static int scenario,sendcount,reads,writes,finished,rxstep,errcount,acks,data1,data2,request,send_fail,close_fail;
static unsigned wrote,readlen;
static u16 txop,txblock,txport;
static u8 saved[516];static unsigned savedlen;
static u16 net_ticks(void){return clocktick;}
static int ll_udp_send(const void *p,unsigned n,u16 port){const u8 *b=p;u16 op=(b[0]<<8)|b[1],block=(b[2]<<8)|b[3];++sendcount;if(send_fail)return -1;assert(n>=4&&n<=516);if(op==5){++errcount;assert(block==5||block==3||block==0);return 0;}txop=op;txblock=block;txport=port;if(op==1||op==2){request++;assert(port==69);assert(!strcmp((char*)b+2,"FILE.BIN"));assert(!strcmp((char*)b+11,"octet"));}else{assert(port==4321);if(op==4)++acks;if(op==3){if(block==1){++data1;if(data1==1){memcpy(saved,p,n);savedlen=n;}else assert(n==savedlen&&!memcmp(saved,p,n));}if(block==2)++data2;}}return 0;}
static int packet(u16 op,u16 block,int n,u16 src){ll_udp_source=src;ll_udp_rx[0]=(u8)(op>>8);ll_udp_rx[1]=(u8)op;ll_udp_rx[2]=(u8)(block>>8);ll_udp_rx[3]=(u8)block;if(n>4)memset(ll_udp_rx+4,0x5a,n-4);if(op==5)ll_udp_rx[n-1]=0;return n;}
static int ll_udp_poll(void){++clocktick;
 switch(scenario){
 case 0: /* short GET and lost final ACK */
  if(txop==1)return packet(3,1,13,4321);if(acks==1&&rxstep++==0)return packet(3,1,13,4321);break;
 case 1: /* 512 bytes + zero terminator; duplicate DATA and wrong TID */
  if(txop==1)return packet(3,1,516,4321);if(txop==4&&txblock==1){if(rxstep++==0)return packet(3,2,4,9999);if(rxstep==2)return packet(3,1,516,4321);return packet(3,2,4,4321);}break;
 case 2: /* initial request lost then successful */
  if(txop==1&&request>=2)return packet(3,1,5,4321);break;
 case 3: /* remote error */ return packet(5,1,5,4321);
 case 4: /* timeout */ break;
 case 5: /* PUT exact multiple; ignore duplicate ACK, retransmit DATA1 on timeout */
  if(txop==2)return packet(4,0,4,4321);if(txop==3&&txblock==1){if(data1==1)return packet(4,0,4,4321);return packet(4,1,4,4321);}if(txop==3&&txblock==2){assert(savedlen==516);return packet(4,2,4,4321);}break;
 case 6: /* invalid initial response should not lock TID */
  if(txop==1){if(rxstep++==0)return packet(3,2,10,9999);return packet(3,1,10,4321);}break;
 case 7: return -1;
 case 8: if(txop==1)return packet(3,1,516,4321);break;
 case 9: if(txop==2)return packet(4,0,4,4321);if(txop==3)return packet(4,1,4,4321);break;
 case 10: if(txop==1){if(rxstep++==0)return packet(5,1,4,9999);return packet(3,1,4,4321);}break;
 case 12: if(txop==1)return packet(3,1,8,4321);break;
 case 11: if(txop==2){if(rxstep++==0)return packet(4,0,5,9999);return packet(4,0,4,4321);}if(txop==3)return packet(4,1,4,4321);break;
 }return 0;}
static int tf_file_read(void *p,unsigned n){unsigned i,z;assert(n==512);++reads;if(readlen==65535U)return -1;z=readlen>512?512:readlen;readlen-=z;for(i=0;i<z;i++)((u8*)p)[i]=(u8)i;return z;}
static int tf_file_write(const void *p,unsigned n){const u8*b=p;unsigned i;++writes;for(i=0;i<n;i++)assert(b[i]==0x5a);if(scenario==12)return -1;wrote+=n;return n;}
static int tf_file_finish(void){++finished;return close_fail?-1:0;}
#include "../SOURCE/DOS/LL/TFTP_CORE.H"
#include "../SOURCE/DOS/LLNETCLI.H"
static void reset(int s){scenario=s;sendcount=reads=writes=finished=rxstep=errcount=acks=data1=data2=request=send_fail=close_fail=0;wrote=readlen=0;txop=txblock=txport=0;clocktick=0;}
#define RUN(u,rc,max) assert(tf_run(u,"FILE.BIN",69,6,2,max)==rc)
int main(void){int cases=0;char *get[]={"/TFTP","GET","HOST","F.BIN"};char *put[]={"/tftp","put","HOST","A.BIN","B.BIN","1069"};char *bad[]={"/TFTP","DEL","HOST","F.BIN"};
 reset(0);RUN(0,0,10000);assert(wrote==9&&writes==1&&finished==1&&acks==2);cases++;
 reset(1);RUN(0,0,10000);assert(wrote==512&&writes==1&&finished==1&&errcount==1&&acks>=3);cases++;
 reset(2);RUN(0,0,10000);assert(request==2&&wrote==1);cases++;
 reset(3);RUN(0,7,10000);assert(tf_remote_error==1&&!finished);cases++;
 reset(4);RUN(0,5,10000);assert(request==3&&!writes);cases++;
 reset(5);readlen=512;RUN(1,0,10000);assert(reads==2&&data1==2&&data2==1&&tf_total==512&&finished==1);cases++;
 reset(6);RUN(0,0,10000);assert(tf_tid==4321&&wrote==6);cases++;
 reset(7);RUN(0,5,10000);assert(request==1);cases++;
 reset(8);RUN(0,8,100);assert(!writes&&errcount==1);cases++;
 reset(9);readlen=17;RUN(1,0,10000);assert(reads==1&&data1==1&&tf_total==17&&finished==1);cases++;
 reset(9);readlen=0;RUN(1,0,10000);assert(reads==1&&savedlen==4&&tf_total==0);cases++;
 reset(9);readlen=65535U;RUN(1,6,10000);assert(errcount==1&&!finished);cases++;
 reset(9);readlen=17;RUN(1,8,10);assert(!data1&&errcount==1);cases++;
 reset(12);RUN(0,6,10000);assert(!acks&&errcount==1&&!finished);cases++;
 reset(0);close_fail=1;RUN(0,6,10000);assert(!acks&&errcount==1);cases++;
 reset(0);send_fail=1;RUN(0,5,10000);assert(!writes);cases++;
 reset(0);clocktick=65534U;RUN(0,0,10000);assert(wrote==9);cases++;
 reset(10);RUN(0,0,10000);assert(tf_tid==4321&&tf_total==0&&finished==1);cases++;
 reset(11);readlen=7;RUN(1,0,10000);assert(tf_tid==4321&&tf_total==7);cases++;
 reset(0);assert(tf_run(0,"BAD\rNAME",69,6,2,1000)==2&&!sendcount);cases++;
 assert(llnet_select(4,get,0)==LLNET_TFTP);cases++;
 assert(llnet_select(6,put,0)==LLNET_TFTP);cases++;
 assert(llnet_select(4,bad,0)==LLNET_BAD);cases++;
 assert(llnet_select(3,get,0)==LLNET_BAD);cases++;
 assert(llnet_select(4,get,1)==LLNET_BAD);cases++;
 printf("PASS: %d TFTP protocol and CLI cases\n",cases);return 0;
}
