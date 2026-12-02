/* LLDNET-only native UDP adapter and DOS file lifecycle. */
u16 ll_udp_active,ll_udp_local,ll_udp_source,ll_udp_length;
u8 ll_udp_rx[516];
extern int __cdecl ll_udp_send(const void *,unsigned,u16);
extern int __cdecl ll_udp_poll(void);
static int tf_fd=-1;
static int tf_file_read(void *p,unsigned n){return rd(tf_fd,p,n);}
static int tf_file_write(const void *p,unsigned n){return wr(tf_fd,p,n);}
static int tf_file_finish(void){int rc=cl(tf_fd);tf_fd=-1;return rc;}
#include "TFTP_CORE.H"
static int tftp_main(void){int upload,rc=5,owned=0;u16 serverport=69,interval;const char *local,*remote;u32 maxbytes;
 args();
 if(ac<3||ac>5||(!ieq(av[0],"GET")&&!ieq(av[0],"PUT"))){say("Usage: LLDNET /TFTP GET|PUT HOST FILE [OTHERFILE [PORT]]");return 2;}
 upload=ieq(av[0],"PUT");
 remote=upload?(ac>=4?av[3]:av[2]):av[2];local=upload?av[2]:(ac>=4?av[3]:av[2]);
 if(!rs_hostname(av[1])||!diag_outputname(local)||!tf_remote_valid(remote)||(ac==5&&(!number(av[4],&serverport,10)||!serverport)))return 2;
 if(!config()){say("Invalid/missing LL.INI.");return 3;}
 if(nictype==3){say("TFTP needs datagram/TID support; RS2WIFI route not implemented yet.");return 7;}
 cp(host,av[1]);port=serverport;setup();
 /* Shared create-new wrapper avoids overwriting existing local files. Only delete
  * a file that this invocation created. Source filenames exclude devices. */
 tf_fd=upload?op(local):create(local);if(tf_fd<0){say(upload?"Cannot open source.":"Cannot create new destination.");return 6;}owned=!upload;
 if(ll_prepare()){val("UDP prepare failure code=",word(3884));rc=4;goto done;}
 ll_udp_local=(u16)(49152U+(net_ticks()&0x3fffU));ll_udp_active=1;
 interval=(u16)((timeout>5?5:timeout)*18);
 /* Stop before 16-bit block-number wrap; respect [GET] MAXKB. */
 maxbytes=limit>33553919UL?33553919UL:limit;
 rc=tf_run(upload,remote,serverport,interval,retries,maxbytes);
 val("TFTP bytes=",tf_total);if(rc==7)val("TFTP remote error=",tf_remote_error);
 done:ll_udp_active=0;net_close();
 if(tf_fd>=0&&tf_file_finish()&&!rc)rc=6;
 if(rc&&owned)del(local);
 say(rc?"TFTP FAIL":"TFTP PASS");return rc;
}
