/* One HTTP form and one exclusive socket owner; shell is offline while here. */
extern int util_open(const char*,u16,int,u16,u16),util_send(const void*,unsigned),util_recv(void*,unsigned);
extern void util_close(void);
extern u16 util_timeout(void);
extern u32 util_limit(void);
extern int plat_read(int,void*,unsigned),plat_rename(const char*,const char*);
static HWND hw,hl[5],he[5],hm[3],hg,hx,hs,hr,ht,hinfo,hlog;
static unsigned hmode;
static int hbusy,hregistered,hquit;
static u16 hlast,htx,hrx;
static char http_stage[272],destination[272],url[512],leaf[14],expected[32];
static const char hclass[]=LLW_HTTP_CLASS;
static const char *hrsl(void){return hmode==LLW_PUT?"LLWPUT.RSL":hmode==LLW_BOOT?"LLWBOOT.RSL":"LLWGET.RSL";}
static void hstatus(const char*s){if(hs){SetWindowText(hs,s);UpdateWindow(hs);if(!hbusy)log_add(hlog,s);}}
static void http_boundary(void){u16 t,r,n=net_ticks();if(!hbusy||(u16)(n-hlast)<4)return;hlast=n;core_activity(&t,&r);SetWindowText(hr,hmode!=LLW_PUT&&r!=hrx?"RX *":"RX");SetWindowText(ht,hmode==LLW_PUT&&t!=htx?"TX *":"TX");UpdateWindow(hr);UpdateWindow(ht);htx=t;hrx=r;}
static void hprogress(const char*s,u32 n){speed_bytes=n;textcopy(statusbuf,s);dec32(statusbuf+slen(statusbuf),n);append(statusbuf," B");speed_live_text(statusbuf);hstatus(statusbuf);}
static void http_progress(u32 n){hprogress("Received ",n);}
static void http_error(const char*s){hstatus(s);}
static void http_complete(u32 n,const char*c){speed_bytes=n;speed_end_op(1);textcopy(statusbuf,"Verified ");dec32(statusbuf+slen(statusbuf),n);append(statusbuf," bytes | CRC32 ");append(statusbuf,c);speed_rate_text(statusbuf);hstatus(statusbuf);}
#include "LLWGETP.H"
#include "GETINPUT.H"
#define pp_openfile plat_open
#define pp_readfile plat_read
#define pp_closefile plat_close
#define pp_send util_send
#define pp_disconnect util_close
#define pp_complete http_complete
static int pp_connect(const char*s,unsigned p){return util_open(s,(u16)p,0,0,0);}
static void pp_progress(u32 n){hprogress("Sent ",n);}
#include "LLWPP.H"
static void hfocus(unsigned i){SetFocus(he[i]);SendMessage(he[i],EM_SETSEL,0,MAKELONG(0,0xffff));}
static int hfield(unsigned i,char*d,unsigned cap){int n=GetWindowTextLength(he[i]);d[0]=0;if(n<0||(unsigned)n>=cap||GetWindowText(he[i],d,cap)!=n)return 0;d[cap-1]=0;field_trim(d);return 1;}
static int herror(unsigned i,const char*s){hstatus(s);hfocus(i);return 0;}
static int hpaths(void){unsigned n=GetModuleFileName(instance,exepath,sizeof(exepath));if(!n||n>=sizeof(exepath))exepath[0]=0;else{while(n&&exepath[n-1]!='\\')n--;exepath[n]=0;}if(!plat_cwd(localdir))return 0;if(!exepath[0]){if(slen(localdir)>=sizeof(exepath))return 0;textcopy(exepath,localdir);}if(slen(localdir)+13>=sizeof(destination))return 0;textcopy(http_stage,localdir);append(http_stage,"LLWGET.$$$");textcopy(destination,localdir);append(destination,leaf);return 1;}
static int hperform(void){u32 c=2,b=9600;char a[16];int ok=0;const char*err;if(hbusy)return 0;hbusy=1;
 if(!hfield(0,url,sizeof(url))||!field_url(url,sizeof(url))||(hmode==LLW_PUT&&!pp_url(url))){herror(0,"Invalid HTTP URL: host[:port]/file");goto done;}
 if(!hfield(1,leaf,sizeof(leaf))||!core_valid(leaf)||http_eq(leaf,"LLWGET.$$$")||http_eq(leaf,"LLWGET.LOG")||http_eq(leaf,hrsl())){herror(1,"Enter a DOS 8.3 filename");goto done;}
 expected[0]=0;if(hmode!=LLW_PUT&&(!hfield(2,expected,sizeof(expected))||!field_crc(expected,hmode==LLW_BOOT))){herror(2,hmode==LLW_BOOT&&!expected[0]?"CRC32 required (8 hex digits)":"Invalid CRC32 (8 hex digits)");goto done;}
 if(hmode==LLW_BOOT){if(!hfield(3,a,sizeof(a))||!field_com(a,&c)){herror(3,"COM must be 1 or 2");goto done;}if(!hfield(4,a,sizeof(a))||!field_baud(a,&b)){herror(4,"Invalid baud");goto done;}}
 if(!hpaths()){hstatus("Cannot resolve local folder");goto done;}hlast=net_ticks();htx=hrx=0;hstatus("Opening connection...");speed_begin(hmode==LLW_PUT?"PUT-TX":hmode==LLW_BOOT?"BOOT-RX":"GET-RX",leaf);
 if(hmode==LLW_PUT){err=pp_upload(destination,url,16777216UL);ok=!err;if(err)hstatus(err);}else ok=http_fetch(url,destination,hmode==LLW_BOOT,(u16)c,(u16)b,expected);
 if(!ok){int f;textcopy(pathbuf,localdir);append(pathbuf,"LLWGET.LOG");f=plat_create(pathbuf);if(f>=0){core_dump_failure(f);plat_close(f);}}
 done:if(hs){GetWindowText(hs,statusbuf,sizeof(statusbuf));log_add(hlog,statusbuf);}if(speed_active){if(!ok)speed_end_op(0);if(!speed_log())hstatus(ok?"Verified | speed log write failed":"Transfer failed | speed log write failed");}SetWindowText(hr,"RX");SetWindowText(ht,"TX");hbusy=0;return ok;}
static unsigned hn(void){return hmode==LLW_BOOT?5:hmode==LLW_PUT?2:3;}
static void hlayout(void){RECT r;int w,h,i,y,n=(int)hn(),bw,row,top,bar,sh,half; if(!hw||!hs)return;GetClientRect(hw,&r);w=r.right;h=r.bottom;if(w<220||h<120)return;
 row=h<125?12:h<145?13:17;bar=h<145?17:19;sh=h<145?12:14;top=bar+sh+3;bw=(w-12)/3;half=w/2;
 for(i=0;i<3;i++)MoveWindow(hm[i],4+i*bw,1,bw-3,bar,TRUE);MoveWindow(hinfo,4,bar+2,w-8,sh,TRUE);
 for(i=0;i<5;i++){ShowWindow(hl[i],i<n?SW_SHOW:SW_HIDE);ShowWindow(he[i],i<n?SW_SHOW:SW_HIDE);if(i<n){if(n==5&&i>0){int x=(i==2||i==4)?half:4;int yy=top+(i<3?1:2)*row;MoveWindow(hl[i],x,yy,76,row,TRUE);MoveWindow(he[i],x+78,yy,half-84,row,TRUE);}else{MoveWindow(hl[i],4,top+i*row,76,row,TRUE);MoveWindow(he[i],82,top+i*row,w-88,row,TRUE);}}}
 y=top+(n==5?3:n)*row;MoveWindow(hs,4,y,w-64,sh,TRUE);MoveWindow(hr,w-58,y,28,sh,TRUE);MoveWindow(ht,w-30,y,28,sh,TRUE);
 MoveWindow(hlog,4,y+sh,w-8,h-y-sh-bar-2,TRUE);MoveWindow(hg,4,h-bar-1,(w-12)/2,bar,TRUE);MoveWindow(hx,(w+4)/2,h-bar-1,(w-12)/2,bar,TRUE);}
static void hselect(unsigned m){hmode=m;SetWindowText(hw,m==LLW_PUT?"Lite Link Windows b" LL_BUILD_TEXT " [Utility] HTTP Post":m==LLW_BOOT?"Lite Link Windows b" LL_BUILD_TEXT " [Utility] Bootstrap":"Lite Link Windows b" LL_BUILD_TEXT " [Utility] HTTP Get");SetWindowText(hinfo,m==LLW_PUT?"Send a local file to an HTTP server (PUT).":m==LLW_BOOT?"Download via RS2WiFi without LL.INI; CRC32 required.":"Download an HTTP file using the loaded LL.INI.");SetWindowText(hl[1],m==LLW_PUT?"Source file":"Save as");SetWindowText(hl[2],m==LLW_BOOT?"CRC32 *":"CRC32 (opt)");SetWindowText(hg,m==LLW_PUT?"&Upload (PUT)":"&Download");hstatus(m==LLW_BOOT?"Enter URL, file, CRC32 and serial settings":m==LLW_PUT?"Enter destination URL and local filename":"Enter URL and local filename; CRC32 optional");hlayout();hfocus(0);}
LRESULT CALLBACK __export __loadds httpwnd(HWND h,UINT m,WPARAM w,LPARAM l){switch(m){case WM_SIZE:if(hw&&hs)hlayout();return 0;case WM_COMMAND:if(hbusy)return 0;if(w>=210&&w<=212){hselect(w-209);return 0;}if(w==201){hperform();return 0;}if(w==202){DestroyWindow(h);return 0;}break;case WM_CLOSE:if(!hbusy)DestroyWindow(h);return 0;case WM_DESTROY:hw=0;return 0;}return DefWindowProc(h,m,w,l);}
static HWND hchild(const char*c,const char*s,DWORD style,int id){HWND h=CreateWindow(c,s,WS_CHILD|WS_VISIBLE|style,0,0,1,1,hw,(HMENU)id,instance,NULL);ui_font(h,same(c,"LISTBOX"));return h;}
static int hkey(const MSG*m){HWND f,order[10];unsigned i,n=hn(),count=n+5;int at=-1;if(hbusy||(m->message!=WM_KEYDOWN&&m->message!=WM_SYSKEYDOWN))return 0;f=GetFocus();for(i=0;i<n;i++)order[i]=he[i];order[n]=hg;order[n+1]=hx;for(i=0;i<3;i++)order[n+2+i]=hm[i];for(i=0;i<count;i++)if(f==order[i])at=i;if(at<0&&f!=hw)return 0;if(m->message==WM_SYSKEYDOWN){switch(m->wParam){case 'G':hselect(LLW_GET);return 1;case 'P':hselect(LLW_PUT);return 1;case 'B':hselect(LLW_BOOT);return 1;case 'U':case 'D':hperform();return 1;case 'S':case 'X':DestroyWindow(hw);return 1;}return 0;}if(m->wParam==VK_TAB){i=llw_next(at,count,(GetKeyState(VK_SHIFT)&0x8000)!=0);if(i<n)hfocus(i);else SetFocus(order[i]);return 1;}if(m->wParam==VK_RETURN){if(f==hx)DestroyWindow(hw);else if(f==hm[0])hselect(LLW_GET);else if(f==hm[1])hselect(LLW_PUT);else if(f==hm[2])hselect(LLW_BOOT);else hperform();return 1;}return 0;}
static int http_run(unsigned inst,unsigned mode,int argc,char**av,int parent){WNDCLASS wc;MSG msg;unsigned i;int ok=0;static const char*labels[]={"HTTP URL","Save as","CRC32","COM","Baud"};static const char*defaults[]={"","","","2","9600"};static const unsigned caps[]={511,12,31,4,5};instance=(HINSTANCE)inst;hmode=mode;http_active=1;hquit=0;hw=hs=0;hbusy=0;
 if(argc){plat_delete(hrsl());if((mode==LLW_GET&&(slen(av[0])>511||slen(av[1])>12||(argc==3&&slen(av[2])>31)))||(mode==LLW_PUT&&(slen(av[0])>12||slen(av[1])>511)))goto fail;}
 if(!hregistered){zero(&wc,sizeof(wc));wc.lpfnWndProc=httpwnd;wc.hInstance=instance;
#ifndef LLWIN_UI_TEST
 wc.hIcon=shell_icon();
#endif
 wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.hbrBackground=(HBRUSH)GetStockObject(WHITE_BRUSH);wc.lpszClassName=hclass;if(!RegisterClass(&wc))goto fail;hregistered=1;}
 hw=CreateWindow(hclass,"Lite Link | LLW " LL_VERSION,WS_OVERLAPPEDWINDOW,4,2,624,180,NULL,NULL,instance,NULL);if(!hw)goto fail;
 for(i=0;i<5;i++){hl[i]=hchild("STATIC",labels[i],SS_LEFT,110+i);he[i]=hchild("EDIT",defaults[i],WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,120+i);if(!hl[i]||!he[i])goto fail;SendMessage(he[i],EM_LIMITTEXT,caps[i],0);}hm[0]=hchild("BUTTON","HTTP &Get",WS_TABSTOP|BS_PUSHBUTTON,210);hm[1]=hchild("BUTTON","HTTP &Post",WS_TABSTOP|BS_PUSHBUTTON,211);hm[2]=hchild("BUTTON","&Bootstrap",WS_TABSTOP|BS_PUSHBUTTON,212);hg=hchild("BUTTON","Download",WS_TABSTOP|BS_DEFPUSHBUTTON,201);hx=hchild("BUTTON",parent?"&Shell":"E&xit",WS_TABSTOP|BS_PUSHBUTTON,202);hs=hchild("STATIC","",SS_LEFT,203);hr=hchild("STATIC","RX",SS_LEFT,204);ht=hchild("STATIC","TX",SS_LEFT,205);hinfo=hchild("STATIC","",SS_LEFT,206);hlog=hchild("LISTBOX","",WS_BORDER|WS_VSCROLL,207);if(!hinfo||!hlog||!hm[0]||!hm[1]||!hm[2]||!hg||!hx||!hs||!hr||!ht)goto fail;
 ShowWindow(hw,SW_SHOWNORMAL);hselect(mode);UpdateWindow(hw);if(argc){SetWindowText(he[0],av[mode==LLW_PUT?1:0]);SetWindowText(he[1],av[mode==LLW_PUT?0:1]);if(argc==3)SetWindowText(he[2],av[2][0]=='/'?av[2]+1:av[2]);ok=hperform();if(!batch_result(hrsl(),ok))ok=0;DestroyWindow(hw);http_active=0;return ok?0:1;}
 while(hw){if(GetMessage(&msg,NULL,0,0)<=0){hquit=1;break;}if(!hkey(&msg)){TranslateMessage(&msg);DispatchMessage(&msg);}}if(hw)DestroyWindow(hw);http_active=0;return 0;
 fail:if(hw)DestroyWindow(hw);http_active=0;if(argc)batch_result(hrsl(),0);return 1;}
static void shell_http(void){char keep[256];int r;if(!llw_http_allowed(online,opened,recovering,busy))return;textcopy(keep,localdir);ShowWindow(mainw,SW_HIDE);r=http_run((unsigned)instance,LLW_GET,0,0,1);textcopy(localdir,keep);ShowWindow(mainw,SW_SHOWNORMAL);if(localdir[0])local_list();status(r?"HTTP window failed":"Offline | Connect to host");SetFocus(lp);if(hquit)PostQuitMessage(0);}
int __cdecl llwin_main(unsigned inst){char *av[4];int n,m;HWND other;n=cmd_split(ll_command,av,4);if(n<0)return 1;m=n?llw_mode(av[0]):LLW_SHELL;other=llw_find_other();if(other){if(n<=1){ShowWindow(other,SW_SHOWNORMAL);SetActiveWindow(other);}return 2;}if(!llw_args(m,n?n-1:0)){if(m==LLW_GET)batch_result("LLWGET.RSL",0);else if(m==LLW_PUT)batch_result("LLWPUT.RSL",0);return 1;}if(m==LLW_SHELL||m==LLW_AUTO){autoconnect=1;return shell_main(inst);}return http_run(inst,(unsigned)m,n-1,av+1,0);}
