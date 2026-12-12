/* Win16 buffered serial adapter. All COMM calls are resolved on demand so an
 * unavailable serial API cannot stop the early NE from loading. No raw UART
 * access while Windows owns the port. COMM buffer retains binary 00/11/13/1A.
 * Windows 1/2/3 real-mode driver compatibility requires native qualification. */
#ifdef HOST_TEST
extern int win_comm_open(u16,u16),win_comm_read(u8*,unsigned),win_comm_write(u8),win_comm_close(void);
extern u16 win_comm_error;
#else
#ifdef LLWIN_COMM_API_TEST
#include "COMMAPI_MOCK.H"
#else
#include <windows.h>
#endif
static u16 win_comm_error;
static int win_cid=-1;
typedef int (FAR PASCAL *WC_OPEN)(LPCSTR,UINT,UINT);
typedef int (FAR PASCAL *WC_BUILD)(LPCSTR,DCB FAR*);
typedef int (FAR PASCAL *WC_STATE)(DCB FAR*);
typedef int (FAR PASCAL *WC_ERR)(int,COMSTAT FAR*);
typedef int (FAR PASCAL *WC_READ)(int,void FAR*,int);
typedef int (FAR PASCAL *WC_WRITE)(int,const void FAR*,int);
typedef int (FAR PASCAL *WC_CLOSE)(int);
static WC_OPEN wc_open;static WC_BUILD wc_build;static WC_STATE wc_state;static WC_ERR wc_err;static WC_READ wc_read;static WC_WRITE wc_write;static WC_CLOSE wc_close;
static int win_comm_open(u16 com,u16 baud){HMODULE h;DCB d;char portname[]="COM1";char mode[]="COM1:9600,N,8,1";int r;win_comm_error=0;h=GetModuleHandle("USER");if(!h){win_comm_error=0xff01;return 0;}
 /* Historical USER ordinals: OpenComm, SetCommState, GetCommError,
  * ReadComm, WriteComm, CloseComm, BuildCommDCB. */
 wc_open=(WC_OPEN)GetProcAddress(h,MAKEINTRESOURCE(200));wc_state=(WC_STATE)GetProcAddress(h,MAKEINTRESOURCE(201));wc_err=(WC_ERR)GetProcAddress(h,MAKEINTRESOURCE(203));wc_read=(WC_READ)GetProcAddress(h,MAKEINTRESOURCE(204));wc_write=(WC_WRITE)GetProcAddress(h,MAKEINTRESOURCE(205));wc_close=(WC_CLOSE)GetProcAddress(h,MAKEINTRESOURCE(207));wc_build=(WC_BUILD)GetProcAddress(h,MAKEINTRESOURCE(213));
 if(!wc_open||!wc_state||!wc_err||!wc_read||!wc_write||!wc_close||!wc_build){win_comm_error=0xff02;return 0;}
 if(com<1||com>2){win_comm_error=0xff03;return 0;}
 portname[3]=mode[3]=(char)('0'+com);zero(&d,sizeof(d));
 r=wc_open(portname,1024,256);if(r<0){win_comm_error=(u16)r;return 0;}win_cid=r;
 r=wc_build(mode,&d);if(!r){d.Id=(u8)win_cid;d.BaudRate=baud;d.ByteSize=8;d.Parity=0;d.StopBits=0;d.fBinary=1;d.fParity=d.fOutX=d.fInX=d.fNull=d.fPeChar=d.fOutxCtsFlow=d.fOutxDsrFlow=0;d.RlsTimeout=d.CtsTimeout=d.DsrTimeout=0;r=wc_state(&d);}
 if(r){win_comm_error=(u16)r;wc_close(win_cid);win_cid=-1;return 0;}return 1;}
/* Any reported driver error invalidates the stream. Negative read/write
 * may have transferred bytes: never retry a partially accepted operation. */
static int win_comm_read(u8*p,unsigned n){COMSTAT s;int e,r;if(win_cid<0)return -1;e=wc_err(win_cid,&s);if(e){win_comm_error=(u16)e;return -1;}if(!s.cbInQue)return 0;if(n>s.cbInQue)n=s.cbInQue;r=wc_read(win_cid,p,(int)n);e=wc_err(win_cid,&s);if(r<0||e||r>(int)n){win_comm_error=e?(u16)e:0xff04;return -1;}return r;}
static int win_comm_write(u8 c){COMSTAT s;int e,r;if(win_cid<0)return -1;r=wc_write(win_cid,&c,1);if(r==1)return 1;e=wc_err(win_cid,&s);if(r<0||e||r>1){win_comm_error=e?(u16)e:0xff05;return -1;}return 0;}
/* Positive partial writes consume only the accepted prefix. Negative or
 * driver-error results make the stream ambiguous and must not be retried. */
static int win_comm_write_block(const u8 *p,unsigned n){COMSTAT s;int r,e;if(win_cid<0)return -1;
 r=wc_write(win_cid,p,(int)n);e=wc_err(win_cid,&s);
 if(r<0||e||r>(int)n){win_comm_error=e?(u16)e:0xff05;return -1;}return r;
}
static int win_comm_close(void){int r=0;if(win_cid>=0){r=wc_close(win_cid);if(r)win_comm_error=(u16)r;win_cid=-1;}return r;}
#endif
