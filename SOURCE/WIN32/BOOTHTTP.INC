/* LL32 W013: single-client, bounded nonblocking HTTP on a dedicated GUI timer.
 * Uses the host's Winsock session. Never touches peer, basedir or AUAT buffers.
 * Explicit opt-in; serve only flat regular DOS 8.3 files in localbase. */
#include "HTTPPATH.H"
#include "HTTPPUT.H"
#define HTTP_TIMER 2
#define HTTP_START 4300
#define HTTP_STOP 4301
#define HTTP_CRC 4302
#define HTTP_INFO 4303
#define HTTP_UPLOAD 4304
#define HTTP_INI 4305
static int http_allow_ini;
static SOCKET hs=INVALID_SOCKET,hc=INVALID_SOCKET;
static HANDLE hf=INVALID_HANDLE_VALUE;
static unsigned hstate,hn,hpos,hout;
static DWORD hlast,hleft,hsize;
static char hrequest[2048],hbuf[4096],hname[13],hroot[260];
static int pu_enabled,pu_staged;
static DWORD pu_size,pu_left;static u32 pu_crc,pu_want;
static char pu_tmp[260],pu_dst[260];
/* Independent HTTP status line: the main status remains owned by AUAT. */
static unsigned hbody;
static void http_view_display(const char*s){if(listener_label)SetWindowTextA(listener_label,s);}
#define HV_LOG(s) logline(s)
#include "HTTPVIEW.H"
static void http_close_client(void){hv_closed();hbody=0;if(hf!=INVALID_HANDLE_VALUE){CloseHandle(hf);hf=INVALID_HANDLE_VALUE;}if(pu_staged){DeleteFileA(pu_tmp);pu_staged=0;}if(hc!=INVALID_SOCKET){closesocket(hc);hc=INVALID_SOCKET;}hstate=hn=hpos=hout=0;hleft=0;}
static int http_nonblock(SOCKET s){u_long v=1;return ioctlsocket(s,FIONBIO,&v)==0;}
static HANDLE http_file(const char *name,DWORD *sz){char p[260];DWORD attr,high;HANDLE f;BY_HANDLE_FILE_INFORMATION info;
 if(!http_get83(name,http_allow_ini)||slen(hroot)+slen(name)+2>=sizeof(p))return INVALID_HANDLE_VALUE;
 textcopy(p,hroot);textcopy(p+slen(p),"\\");textcopy(p+slen(p),name);
 attr=GetFileAttributesA(p);if(attr==0xffffffffUL||(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_HIDDEN|FILE_ATTRIBUTE_SYSTEM|0x400UL)))return INVALID_HANDLE_VALUE;
 f=CreateFileA(p,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);if(f==INVALID_HANDLE_VALUE)return f;
 if(!GetFileInformationByHandle(f,&info)||(info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_HIDDEN|FILE_ATTRIBUTE_SYSTEM|0x400UL))){CloseHandle(f);return INVALID_HANDLE_VALUE;}
 *sz=GetFileSize(f,&high);if(high||*sz>0x7fffffffUL){CloseHandle(f);return INVALID_HANDLE_VALUE;}return f;}
static void http_header(const char *status,DWORD size){if(status[0]!='2')hv_error(status);textcopy(hbuf,"HTTP/1.0 ");textcopy(hbuf+slen(hbuf),status);textcopy(hbuf+slen(hbuf),"\r\nContent-Length: ");numberstr(hbuf+slen(hbuf),size);textcopy(hbuf+slen(hbuf),"\r\nContent-Type: application/octet-stream\r\nConnection: close\r\n\r\n");hout=slen(hbuf);hpos=0;hstate=2;}
#define HTTP_ACTIVITY 1
#include "HTTPSTORE.INC"
#undef HTTP_ACTIVITY
static void http_tick(void){unsigned i,j;int n;DWORD z;struct sockaddr_in a;int al=sizeof(a);
 if(hs==INVALID_SOCKET)return;
 if(hc==INVALID_SOCKET){hc=accept(hs,(struct sockaddr*)&a,&al);if(hc==INVALID_SOCKET)return;if(!http_nonblock(hc)){http_close_client();return;}hlast=GetTickCount();hstate=1;hn=0;}
 if(GetTickCount()-hlast>=90000UL){logline("HTTP timeout; connection closed");http_close_client();return;}
 if(hstate==1){n=recv(hc,hrequest+hn,sizeof(hrequest)-hn,0);if(n==0){http_close_client();return;}if(n<0){if(WSAGetLastError()!=WSAEWOULDBLOCK)http_close_client();return;}hn+=(unsigned)n;hlast=GetTickCount();
  for(i=3;i<hn;i++)if(hrequest[i-3]=='\r'&&hrequest[i-2]=='\n'&&hrequest[i-1]=='\r'&&hrequest[i]=='\n')break;
  if(i>=hn){if(hn==sizeof(hrequest))http_header("431 Request Too Large",0);else return;}
  else if(hn>=4&&hrequest[0]=='P'&&hrequest[1]=='U'&&hrequest[2]=='T'&&hrequest[3]==' '){pu_begin(i+1);}
  else if(!http_request_mode(hrequest,hn,hname,http_allow_ini)){logline("HTTP rejected request");http_header("400 Bad Request",0);}
  else {hf=http_file(hname,&hsize);if(hf==INVALID_HANDLE_VALUE){logline("HTTP missing/denied file");http_header("404 Not Found",0);}else{hleft=hsize;hv_begin(1,hname,hsize);logline("HTTP GET");logline(hname);http_header("200 OK",hsize);}}
 }
 if(hstate==3){n=recv(hc,hbuf,sizeof(hbuf),0);if(n==0){http_close_client();return;}if(n<0){if(WSAGetLastError()!=WSAEWOULDBLOCK)http_close_client();return;}hlast=GetTickCount();pu_body(hbuf,(unsigned)n);}
 for(j=0;j<16&&hstate==4;j++)pu_readback();
 /* Up to four small sends per timer turn. Keep GUI and AUAT responsive. */
 for(j=0;j<4&&hstate==2;j++){
  if(hpos==hout){if(!hleft){if(hf!=INVALID_HANDLE_VALUE){lognum("HTTP complete bytes",hsize);}hv_finish();http_close_client();return;}
   z=hleft>sizeof(hbuf)?sizeof(hbuf):hleft;if(!ReadFile(hf,hbuf,z,&z,0)||!z){logline("HTTP disk read failure");http_close_client();return;}hout=z;hpos=0;hleft-=z;hbody=1;}
  n=send(hc,hbuf+hpos,hout-hpos,0);if(n<=0){if(n==0||WSAGetLastError()!=WSAEWOULDBLOCK){logline("HTTP socket send failure");http_close_client();}return;}hpos+=(unsigned)n;hlast=GetTickCount();if(hbody)hv_progress(hv_done+(DWORD)n,"Sending",0);}
}
#ifndef HTTP_VIEW_TEST
static void http_stop(void){pu_enabled=0;http_allow_ini=0;if(hs==INVALID_SOCKET)return;KillTimer(window,HTTP_TIMER);http_close_client();closesocket(hs);hs=INVALID_SOCKET;logline("HTTP bootstrap stopped");http_view_display("HTTP 8000 | Stopped");}
static void http_start(void){struct sockaddr_in a;int e;char b[100];if(hs!=INVALID_SOCKET){MessageBoxA(window,"Already listening on TCP 8000.","Lite Link bootstrap",MB_OK);return;}
 if(slen(localbase)>=sizeof(hroot)){MessageBoxA(window,"Serving root too long.","Lite Link bootstrap",MB_OK);return;}textcopy(hroot,localbase);
 hs=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);if(hs==INVALID_SOCKET)goto fail;
 zero(&a,sizeof(a));a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_ANY);a.sin_port=htons(8000);
 if(bind(hs,(struct sockaddr*)&a,sizeof(a))==SOCKET_ERROR||listen(hs,2)==SOCKET_ERROR||!http_nonblock(hs))goto fail;
 if(!SetTimer(window,HTTP_TIMER,20,0)){closesocket(hs);hs=INVALID_SOCKET;MessageBoxA(window,"Cannot create HTTP timer.","Lite Link bootstrap",MB_OK);return;}
 logline("HTTP bootstrap listening 0.0.0.0:8000");logline(hroot);gui_status("Bootstrap HTTP listening on port 8000");http_view_display("HTTP 8000 | Listening | Uploads OFF");return;
 fail:e=WSAGetLastError();if(hs!=INVALID_SOCKET)closesocket(hs);hs=INVALID_SOCKET;textcopy(b,"HTTP start failed. Winsock error ");numberstr(b+slen(b),e);MessageBoxA(window,b,"Lite Link bootstrap",MB_OK|MB_ICONEXCLAMATION);logline(b);}
static void http_crc(void){LRESULT idx;char b[180],hex[9];HANDLE f;DWORD size,n,done=0;u32 c=0xffffffffUL;unsigned i;
 if(active||localrel[0]){MessageBoxA(window,"Select a file in the local root pane first.","Bootstrap CRC32",MB_OK);return;}
 idx=SendMessageA(leftbox,LB_GETCARETINDEX,0,0);if(idx<0||(unsigned)idx>=nl||locals[idx].attr&16||!http_get83(locals[idx].name,http_allow_ini)){MessageBoxA(window,"Select an eligible DOS 8.3 file.","Bootstrap CRC32",MB_OK);return;}
 textcopy(hroot,localbase);f=http_file(locals[idx].name,&size);if(f==INVALID_HANDLE_VALUE){MessageBoxA(window,"File unavailable or denied.","Bootstrap CRC32",MB_OK);return;}
 /* Separate buffer: HTTP may have an unsent block. Modal box only after close. */
 {char block[4096];while(done<size){DWORD want=size-done;if(want>sizeof(block))want=sizeof(block);if(!ReadFile(f,block,want,&n,0)||!n){CloseHandle(f);MessageBoxA(window,"File read failed.","Bootstrap CRC32",MB_OK);return;}c=crcstep(c,(u8*)block,n);done+=n;}}
 CloseHandle(f);c^=0xffffffffUL;for(i=0;i<8;i++){hex[7-i]="0123456789ABCDEF"[c&15];c>>=4;}hex[8]=0;
 textcopy(b,"URL: http://<host-IP>:8000/");textcopy(b+slen(b),locals[idx].name);textcopy(b+slen(b),"\r\nSave as: ");textcopy(b+slen(b),locals[idx].name);textcopy(b+slen(b),"\r\nCRC32: ");textcopy(b+slen(b),hex);textcopy(b+slen(b),"\r\nBytes: ");numberstr(b+slen(b),size);MessageBoxA(window,b,"Lite Link bootstrap",MB_OK);}
static void http_menu(void){HMENU m=CreateMenu(),p=CreatePopupMenu();if(!m||!p){if(m)DestroyMenu(m);if(p)DestroyMenu(p);return;}AppendMenuA(p,MF_STRING,HTTP_START,"Start HTTP server (8000)");AppendMenuA(p,MF_STRING,HTTP_STOP,"Stop HTTP server");AppendMenuA(p,MF_STRING,HTTP_CRC,"Selected file CRC32...");AppendMenuA(p,MF_STRING,HTTP_INFO,"Server information...");AppendMenuA(p,MF_STRING,HTTP_UPLOAD,"Toggle uploads (default OFF)");AppendMenuA(p,MF_STRING,HTTP_INI,"Toggle LL.INI downloads (default OFF)");AppendMenuA(m,MF_POPUP,(UINT)p,"&Bootstrap");AppendMenuA(m,MF_STRING,4310,"&Profiles...");AppendMenuA(m,MF_STRING,4311,"Clear &Queue...");if(!SetMenu(window,m)){DestroyMenu(m);return;}DrawMenuBar(window);}
static int http_command(unsigned id){if(id<HTTP_START||id>HTTP_INI)return 0;if(busy)return 1;
 /* Do not enter a modal dialog while an AUAT transaction is active. */
 if(id==HTTP_START)http_start();else if(id==HTTP_STOP){http_stop();gui_status("Bootstrap HTTP stopped");}else if(id==HTTP_UPLOAD){if(hs==INVALID_SOCKET){gui_status("Start HTTP server first");return 1;}if(hc!=INVALID_SOCKET){gui_status("HTTP transfer active; retry after completion");return 1;}pu_enabled=!pu_enabled;gui_status(pu_enabled?"HTTP uploads enabled - UPLOADS folder":"HTTP uploads disabled");logline(pu_enabled?"HTTP PUT enabled":"HTTP PUT disabled");http_view_display(pu_enabled?"HTTP 8000 | Listening | Uploads ON":"HTTP 8000 | Listening | Uploads OFF");}else if(id==HTTP_INI){if(hs==INVALID_SOCKET){gui_status("Start HTTP server first");return 1;}if(hc!=INVALID_SOCKET){gui_status("HTTP transfer active; retry after completion");return 1;}if(!http_allow_ini){int answer;busy=1;answer=MessageBoxA(window,"Allow GET of LL.INI in the HTTP serving root? Confirm it is a client configuration, not the private host INI.","Bootstrap configuration",MB_YESNO|MB_ICONEXCLAMATION);busy=0;if(answer!=IDYES)return 1;}http_allow_ini=!http_allow_ini;gui_status(http_allow_ini?"HTTP LL.INI downloads enabled":"HTTP LL.INI downloads disabled");logline(http_allow_ini?"HTTP LL.INI GET enabled":"HTTP LL.INI GET disabled");}else if(id==HTTP_CRC){busy=1;http_crc();busy=0;}else{char b[512];textcopy(b,hs==INVALID_SOCKET?"Stopped":"Listening on TCP 8000 (all IPv4 interfaces)");textcopy(b+slen(b),"\r\nRoot: ");textcopy(b+slen(b),localbase);textcopy(b+slen(b),"\r\nFlat 8.3 files only. Trusted LAN only.");textcopy(b+slen(b),pu_enabled?"\r\nUploads: ON":"\r\nUploads: OFF");textcopy(b+slen(b),http_allow_ini?"\r\nLL.INI GET: ON":"\r\nLL.INI GET: OFF");busy=1;MessageBoxA(window,b,"Lite Link bootstrap",MB_OK);busy=0;}return 1;}
#endif /* HTTP_VIEW_TEST */
