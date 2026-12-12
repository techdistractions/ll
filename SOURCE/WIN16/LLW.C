/* LLWIN b13: native early-Win16 frontend. Transport and file engine are
 * imported from DOS source by IMPORTDOS, not reimplemented here. */
#ifdef LLWIN_UI_TEST
#include "UIMOCK.H"
#else
#include <windows.h>
#endif
#include "AUUI.H"
#include "LLWPMODE.H"
#include "LLWINST.H"
#include "../SHARED/LLVER.H"
static int http_active,http_requested;
static int http_run(unsigned,unsigned,int,char**,int);
static void http_boundary(void);
static void shell_http(void);
static void shell_terminal(void);
extern const char *core_transport_name(void);
static void shell_caption(void);
static void layout(void);
/* Use the shared engine's 8086 string helpers, not the C runtime. */
static void append(char *d,const char *s){textcopy(d+slen(d),s);}
/* The UI only needs equality, not lexical sorting. */
static int differs(const char *a,const char *b){return !same(a,b);}
extern const char *core_ini_path(void);
extern int core_config(void),core_connect(void),core_poll(void),core_framein(void),core_frameout(unsigned,const void*,unsigned),core_send(const char*),core_receive(void),core_valid(const char*);
extern int plat_mkdir(const char*),plat_rmdir(const char*),plat_rename(const char*,const char*);
extern void core_flow_set(int);
extern void core_disconnect(void),core_capture_failure(void),core_dump_failure(int);
extern int core_poll_due(void),core_reconnect_safe(void),core_close_retry_safe(void);
extern u16 core_retry_count(void),core_retry_delay(void),core_idle_limit(void);
extern void core_activity(u16*,u16*);
extern u16 __cdecl net_ticks(void);
extern int plat_find(unsigned char*,const char*,int),plat_attr(const char*),plat_cwd(char*),plat_create(const char*),plat_open(const char*),plat_write(int,const void*,unsigned),plat_close(int),plat_delete(const char*);
char exepath[128],localdir[256],rootcfg[64],hostname[16];
u16 hostport,timeout_ticks,gui_plen,gui_statuscode,gui_neterror;
u8 gui_payload[512];
static HWND mainw,toolbar[7],logcheck,lp,rp,st,rxlabel,txlabel,rxlight,txlight;
static HWND lframe,rframe,logpane,activepane,localops[3];
static HWND promptw,promptedit,promptok,promptcancel,promptlabel;static int promptop;static char promptpath[272];
static int confirm_op;static char confirm_path[272];
static int showlog;
static int serial_profile,countdown,terminal_requested,payload_dir;
static u16 countdown_start;
static unsigned batch_n,batch_at;static int batch_op;
static char batch_names[128][13];
static HINSTANCE instance;
static int online,opened,busy,wantlist,pending,base_len;
/* Foreground network service, not WM_TIMER. Counters stay in RAM until
 * a fault, so disk I/O cannot interrupt modem receive. Values are 16-bit. */
static u16 poll_calls,turns,idles,last_kind,last_op,last_service,max_gap,last_duration,turn_start,failed_duration;
static u8 serviced,turn_active;
static int feedback_guard,feedback_started;static u16 feedback_tick;
/* One bounded recovery budget per explicit Connect. Never replay a file
 * request or a path change whose result was lost. */
static u16 retry_left,retry_started,retry_delay,retry_attempts,last_host;
static int recovering,interrupted,turn_mutation,header_dirty,deferred_status;
static char deferred_text[144];
static unsigned listed;
static char listnames[128][13];
static u8 listattrs[128];
static u32 listsizes[128];
static int list_ready,list_report,local_dirty;
static u16 seen_tx,seen_rx,tx_tick,rx_tick;
static int rx_on,tx_on,rx_seen,tx_seen;
static unsigned sent_ok,got_ok,host_ops,queued_ops,last_result;
static char queuedir[256];
static char pendingname[13],remotedir[64],localbase[256],serverdir[256],savedir[256],pathbuf[272],statusbuf[96];
static u8 remoteattrs[128],dta[43];
static const char cls[]=LLW_SHELL_CLASS,title[]="Lite Link Windows b" LL_BUILD_TEXT " [Shell]";
static const char hello[14]={'L','L','W','I','N',' ',' ',' ','0','.','0','2','2',4};
/* Last completed/entered startup checkpoint, in the launch directory.
 * Close the file at each step so a lockup leaves readable evidence. */
static void startup_trace(const char*s){int f;plat_delete("LLSTART.LOG");f=plat_create("LLSTART.LOG");if(f>=0){plat_write(f,s,slen(s));plat_write(f,"\r\n",2);plat_close(f);}}
#define WM_LL_START (WM_USER+1)
static void log_add(HWND pane,const char*s){LRESULT n;int paint;if(!pane||!*s)return;paint=pane!=logpane||showlog;if(paint)SendMessage(pane,WM_SETREDRAW,0,0);n=SendMessage(pane,LB_GETCOUNT,0,0);if(n>=48)SendMessage(pane,LB_DELETESTRING,0,0);n=SendMessage(pane,LB_ADDSTRING,0,(LPARAM)(LPCSTR)s);if(n>=0)SendMessage(pane,LB_SETTOPINDEX,(WPARAM)n,0);if(paint){SendMessage(pane,WM_SETREDRAW,1,0);InvalidateRect(pane,NULL,TRUE);}}
static int log_dirty;
static void log_flush(void){if(log_dirty&&logpane&&showlog&&!turn_active){log_dirty=0;UpdateWindow(logpane);}}
static void status(const char*s){if(st)SetWindowText(st,s);if(!turn_active){log_add(logpane,s);log_dirty=1;}}
static void pane_title(HWND pane,const char*prefix,const char*path){char b[264];textcopy(b,prefix);append(b,path);SetWindowText(pane,b);}
static void shell_caption(void){char b[72];textcopy(b,title);if(hostname[0]){append(b," ");append(b,hostname);}if(mainw)SetWindowText(mainw,b);}
#ifndef LLWIN_UI_TEST
/* No later USER import: only ask for a stock font under Win3+. */
static void ui_font(HWND h,int fixed){typedef DWORD (FAR PASCAL *VERFN)(void);HMODULE k=GetModuleHandle("KERNEL");VERFN v;if(!k||!h)return;v=(VERFN)GetProcAddress(k,"GETVERSION");if(v&&((unsigned)v()&255)>=3)SendMessage(h,WM_SETFONT,(WPARAM)GetStockObject(fixed?11:12),1);}
#endif
#ifndef LLWIN_UI_TEST
static HICON shell_icon(void){typedef HICON (FAR PASCAL *MAKEICON)(HINSTANCE,int,int,BYTE,BYTE,const BYTE FAR*,const BYTE FAR*);typedef HICON (FAR PASCAL *GETICON)(HINSTANCE,LPCSTR);static HICON ico;HMODULE u;MAKEICON make;GETICON get;static const unsigned char a[128]={255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,128,3,255,255,128,3,255,255,128,3,255,255,128,3,255,255,128,3,255,255,128,3,255,255,128,3,255,255,128,3,255,255,128,0,31,255,128,0,31,255,128,3,159,255,128,3,159,255,248,63,128,1,248,63,128,1,248,63,192,1,255,255,192,1,255,255,192,1,255,255,192,1,255,255,192,1,255,255,192,1,255,255,192,1,255,255,192,1,255,255,192,1,255,255,192,1,255,255,252,31,255,255,252,31,255,255,252,31,255,255,255,255},b[128]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,63,248,0,0,63,248,0,0,63,248,0,0,63,248,0,0,63,248,0,0,63,248,0,0,63,248,0,0,63,248,0,0,63,248,0,0,63,248,0,0,0,0,0,0,0,0,0,0,0,0,31,252,0,0,31,252,0,0,31,252,0,0,31,252,0,0,31,252,0,0,31,252,0,0,31,252,0,0,31,252,0,0,31,252,0,0,31,252,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};if(ico)return ico;u=GetModuleHandle("USER");if(!u)return 0;make=(MAKEICON)GetProcAddress(u,"CREATEICON");if(make)ico=make(instance,32,32,1,1,a,b);if(!ico){get=(GETICON)GetProcAddress(u,"LOADICON");if(get)ico=get(0,(LPCSTR)32512L);}return ico;}
#endif
static void status_now(const char*s){
 if(turn_active){textcopy(deferred_text,s);deferred_status=1;return;}
 status(s);if(st)UpdateWindow(st);
}
/* Only invoked at complete modem/host boundaries, never during UART RX.
 * Latch real stream-byte activity; no timers or nested message pumps. */
static void light(HWND h,int*old,int on){if(h&&*old!=on){*old=on;
#ifdef LLWIN_UI_TEST
 ShowWindow(h,on?SW_SHOW:SW_HIDE);
#else
 InvalidateRect(h,NULL,TRUE);
#endif
 }}
static void activity(void){u16 t,r,now;core_activity(&t,&r);now=net_ticks();
 if(t!=seen_tx){seen_tx=t;tx_tick=now;tx_seen=1;}
 if(r!=seen_rx){seen_rx=r;rx_tick=now;rx_seen=1;}
 light(txlight,&tx_on,online&&(payload_dir?payload_dir==PUT:tx_seen&&(u16)(now-tx_tick)<4));
 light(rxlight,&rx_on,online&&(payload_dir?payload_dir==GET:rx_seen&&(u16)(now-rx_tick)<4));
}
static void clear_activity(void){core_activity(&seen_tx,&seen_rx);tx_seen=rx_seen=0;light(txlight,&tx_on,0);light(rxlight,&rx_on,0);}
static void dec32(char*p,u32 n){static const u32 places[]={1000000000UL,100000000UL,10000000UL,1000000UL,100000UL,10000UL,1000UL,100UL,10UL,1UL};unsigned i,started=0;char c;for(i=0;i<10;i++){c='0';while(n>=places[i]){n-=places[i];++c;}if(c!='0'||started||i==9){*p++=c;started=1;}}*p=0;}
#ifndef LLWIN_UI_TEST
#include "WINSPEED.H"
#include "CMDLINE.H"
#else
static int speed_active,speed_good;static u32 speed_bytes;
#define speed_begin(a,b) ((void)0)
#define speed_end_op(a) ((void)0)
#define speed_rate_text(a) ((void)0)
#define speed_live_text(a) ((void)0)
#define speed_stage(a,b) ((void)0)
#define speed_log() 1
#endif
static int autoconnect;
/* Buffered COMM receives while USER paints. Only show progress at a complete
 * modem response (or Ethernet call), never dispatch arbitrary messages or
 * re-enter the engine. Limit expensive Win16 painting to four BIOS ticks. */
void gui_wire_boundary(void){u16 now;if(http_active){http_boundary();return;}if(!online||!turn_active||!turn_mutation)return;
 now=net_ticks();if(feedback_started&&(u16)(now-feedback_tick)<4)return;
 feedback_started=1;feedback_tick=now;feedback_guard=1;
 if(deferred_status){if(st){SetWindowText(st,deferred_text);UpdateWindow(st);}deferred_status=0;}
 activity();if(rx_on&&rxlight)UpdateWindow(rxlight);if(tx_on&&txlight)UpdateWindow(txlight);
 feedback_guard=0;
}
void gui_progress(const char*v,const char*name,u32 done,u32 total){char b[144];speed_stage(v,done);if(speed_active)speed_bytes=done;textcopy(b,v);append(b," ");append(b,name);
 if(!same(v,"Preparing CRC")&&!same(v,"Verifying CRC")){append(b," | ");dec32(b+slen(b),done);append(b," / ");dec32(b+slen(b),total);append(b," B");
#ifndef LLWIN_UI_TEST
 append(b," ");dec32(b+slen(b),ll_percent(done,total));append(b,"%");speed_live_text(b);if(speed_bps&&done<total){append(b," ETA ");dec32(b+slen(b),ll_eta(done,total,speed_bps));append(b,"s");}
#endif
 }status_now(b);if(same(v,"Preparing CRC")||same(v,"Verifying CRC"))feedback_started=0;if(turn_active)gui_wire_boundary();else activity();}
static void dec(char*p,unsigned n){char b[6];unsigned i=0;do{b[i++]=(char)('0'+n%10);n/=10;}while(n);while(i)*p++=b[--i];*p=0;}
static void traceval(int f,const char*s,u16 v){char b[6];dec(b,v);plat_write(f,s,slen(s));plat_write(f,b,slen(b));plat_write(f,"\r\n",2);}
static void session_trace(int f){
 traceval(f,"Network service calls: ",poll_calls);traceval(f,"Completed host turns: ",turns);
 traceval(f,"Completed idle replies: ",idles);traceval(f,"Last inbound frame kind: ",last_kind);
 traceval(f,"Last poll operation (0=idle): ",last_op);traceval(f,"Maximum service gap (BIOS ticks): ",max_gap);
 traceval(f,"Last completed service duration (ticks): ",last_duration);
 if(turn_active)traceval(f,"Failed service duration before close (ticks): ",failed_duration);
 traceval(f,"Remote entries in most recent list: ",listed);
 traceval(f,"Reconnect attempts: ",retry_attempts);traceval(f,"Retries remaining: ",retry_left);traceval(f,"Interrupted operation: ",interrupted);
 traceval(f,"Completed sends: ",sent_ok);traceval(f,"Completed receives: ",got_ok);traceval(f,"Host commands: ",host_ops);traceval(f,"Queued local commands: ",queued_ops);traceval(f,"Last file result code: ",last_result);
}
static void failstatus(const char*s){int f;unsigned n;textcopy(statusbuf,s);append(statusbuf," | code ");dec(statusbuf+slen(statusbuf),gui_neterror);status(statusbuf);n=slen(exepath);if(n+10<sizeof(pathbuf)){textcopy(pathbuf,exepath);append(pathbuf,"LLWIN.LOG");plat_delete(pathbuf);f=plat_create(pathbuf);if(f>=0){plat_write(f,statusbuf,slen(statusbuf));plat_write(f,"\r\n",2);session_trace(f);core_dump_failure(f);plat_close(f);}}}
static void session_saved(void){int f;unsigned n=slen(exepath);if(n+10>=sizeof(pathbuf))return;textcopy(pathbuf,exepath);append(pathbuf,"LLSESS.LOG");plat_delete(pathbuf);f=plat_create(pathbuf);if(f>=0){static const char s[]="Clean local disconnect\r\n";plat_write(f,s,sizeof(s)-1);session_trace(f);plat_close(f);}}
static void disconnect(void){if(opened){core_disconnect();opened=0;}online=0;pending=wantlist=list_ready=local_dirty=list_report=header_dirty=deferred_status=0;batch_n=batch_at=0;payload_dir=0;clear_activity();SendMessage(rp,LB_RESETCONTENT,0,0);SetWindowText(toolbar[1],"&Connect");pane_title(rframe,"Remote: ","Offline");shell_caption();}
static void clean_disconnect(void){int log=opened;recovering=0;retry_left=0;disconnect();if(log)session_saved();}
static void lost(const char*s){u16 err=gui_neterror;int safe=opened&&core_reconnect_safe();
 if(turn_active)failed_duration=(u16)(net_ticks()-turn_start);
 if(turn_mutation||pending)interrupted=1;
 core_capture_failure();disconnect();safe=safe&&core_close_retry_safe();gui_neterror=err;failstatus(s);
 recovering=0;
 if(safe&&retry_left){recovering=1;retry_started=net_ticks();SetWindowText(toolbar[1],"Cancel");
  status(interrupted?"Link lost | Operation stopped; reconnecting":"Link lost | Reconnecting");}
 else if(err==801||err==811)status("Serial error | Reset modem before Connect");
 else if(interrupted)status("Operation interrupted | Verify destination before retry");
 /* An unsafe modem state requires user intervention; retain the numeric log. */
}
static int rootpath(void){unsigned n;const char *cfg;
#ifdef LLWIN_UI_TEST
 cfg=exepath;
#else
 cfg=core_ini_path();
#endif
 localdir[0]=0;if(rootcfg[1]==':')textcopy(localdir,rootcfg);else if(rootcfg[0]=='\\'&&cfg[1]==':'){localdir[0]=cfg[0];localdir[1]=':';textcopy(localdir+2,rootcfg);}else{if(slen(cfg)>=sizeof(localdir))return 0;textcopy(localdir,cfg);n=slen(localdir);while(n&&localdir[n-1]!='\\')n--;localdir[n]=0;if(n+slen(rootcfg)>=sizeof(localdir))return 0;append(localdir,rootcfg);}n=slen(localdir);if(!n||n>=sizeof(localdir)-14)return 0;if(localdir[n-1]!='\\'){localdir[n++]='\\';localdir[n]=0;}base_len=n;textcopy(localbase,localdir);textcopy(serverdir,localdir);return 1;}
static int loadcfg(void){unsigned n=GetModuleFileName(instance,exepath,sizeof(exepath));if(n&&n<sizeof(exepath)){while(n&&exepath[n-1]!='\\')n--;exepath[n]=0;}else{char c[256];if(!plat_cwd(c)||slen(c)>=sizeof(exepath))return 0;textcopy(exepath,c);}if(!core_config()||!rootpath()){serial_profile=0;hostname[0]=0;if(toolbar[6])ShowWindow(toolbar[6],SW_HIDE);shell_caption();return 0;}serial_profile=same(core_transport_name(),"RS2WIFI");if(toolbar[6])ShowWindow(toolbar[6],serial_profile?SW_SHOW:SW_HIDE);shell_caption();if(st)layout();return 1;}
static void pattern(void){textcopy(pathbuf,localdir);append(pathbuf,"*.*");}
static int selection(HWND pane,char*name);
static void list_begin(HWND pane){SendMessage(pane,WM_SETREDRAW,0,0);SendMessage(pane,LB_RESETCONTENT,0,0);}
static void list_end(HWND pane,int index){if(index>=0&&pane==activepane){SendMessage(pane,LB_SETSEL,TRUE,index);}SendMessage(pane,WM_SETREDRAW,1,0);InvalidateRect(pane,NULL,TRUE);}
static void pane_focus(HWND pane){if(pane!=lp&&pane!=rp)return;if(activepane==pane)return;activepane=pane;SendMessage(pane==lp?rp:lp,LB_SETSEL,FALSE,-1L);}
/* Display strings are never passed to the wire or DOS as filenames. */
static void file_row(char *row,const char *name,int attr,u32 size){unsigned n;textcopy(row,name);n=slen(row);while(n<13)row[n++]=' ';row[n]=0;if(attr&16){append(row,"     <DIR>");}else{char b[11];unsigned k;dec32(b,size);k=slen(b);while(k++<10)row[n++]=' ';textcopy(row+n,b);}}
static int item_name(HWND pane,int i,char*name){char row[32];unsigned n=0;if(i<0||i>=128||SendMessage(pane,LB_GETTEXT,(WPARAM)i,(LPARAM)(LPSTR)row)<0)return 0;while(row[n]&&row[n]!=' '&&n<12){name[n]=row[n];n++;}name[n]=0;return n!=0;}
static void local_list(void){int r,sel=-1;unsigned n=0;char old[16],row[32];old[0]=0;selection(lp,old);list_begin(lp);pane_title(lframe,"Local: ",localdir);pattern();r=plat_find(dta,pathbuf,1);
 if(slen(localdir)>base_len){file_row(row,"..",16,0);SendMessage(lp,LB_ADDSTRING,0,(LPARAM)(LPCSTR)row);if(same(old,".."))sel=0;n++;}
 while(!r&&n<128){if(core_valid((char*)dta+30)){LRESULT i;file_row(row,(char*)dta+30,dta[21],get32(dta+26));i=SendMessage(lp,LB_ADDSTRING,0,(LPARAM)(LPCSTR)row);if(i>=0&&same(old,(char*)dta+30))sel=(int)i;n++;}r=plat_find(dta,pathbuf,0);}list_end(lp,sel>=0?sel:(n?0:-1));}
static int descend(char*dir,const char*name){unsigned n=slen(dir);int a;if(!differs(name,"..")){if(n>base_len){n--;while(n>base_len&&dir[n-1]!='\\')n--;dir[n]=0;}return 1;}if(!core_valid(name)||n+slen(name)+2>sizeof(localdir)-13)return 0;textcopy(pathbuf,dir);append(pathbuf,name);a=plat_attr(pathbuf);if(a<0||!(a&16))return 0;append(dir,name);append(dir,"\\");return 1;}
static int selection(HWND pane,char*name){int i,n=(int)SendMessage(pane,LB_GETCOUNT,0,0);for(i=0;i<n&&i<128;i++)if(SendMessage(pane,LB_GETSEL,i,0)>0&&item_name(pane,i,name))return i;return -1;}
static int cursor_item(HWND pane,char*name){int i=(int)SendMessage(pane,LB_GETCURSEL,0,0);return item_name(pane,i,name)?i:selection(pane,name);}
static int is_file(HWND pane,int i,const char*s){int a;if(!core_valid(s))return 0;if(pane==rp)return !(remoteattrs[i]&16);textcopy(pathbuf,localdir);append(pathbuf,s);a=plat_attr(pathbuf);return a>=0&&!(a&16);}
static void batch_next(void){if(pending||!online||batch_at>=batch_n)return;textcopy(pendingname,batch_names[batch_at++]);pending=batch_op;++queued_ops;}
static void queue_path(const char*s){if(!online||pending||batch_at<batch_n){status("Offline or operation queued");return;}if(!same(s,"..")&&!core_valid(s)){status("Enter a child folder or ..");return;}textcopy(pendingname,s);textcopy(queuedir,localdir);pending=CHDIR;++queued_ops;status("Directory change queued");}
static void queue(int op){char b[16];int i,n,dirs=0;HWND pane=op==PUT?lp:rp;if(!online){status("Offline");return;}if(pending||batch_at<batch_n){status("Operation already queued");return;}batch_n=batch_at=0;n=(int)SendMessage(pane,LB_GETCOUNT,0,0);for(i=0;i<n&&i<128;i++){if(SendMessage(pane,LB_GETSEL,i,0)<=0||!item_name(pane,i,b))continue;if(is_file(pane,i,b))textcopy(batch_names[batch_n++],b);else dirs++;}
 if(!batch_n){if(op==GET&&dirs==1&&selection(pane,b)>=0){queue_path(b);return;}status("Select file(s) first");return;}
 if(dirs){batch_n=0;status("Select files only; open folders separately");return;}batch_op=op;textcopy(queuedir,localdir);batch_next();status("Queued | Waiting for host turn");}
/* Name prompt is owned, nonmodal: network service stays in the outer loop.
 * Capture an exact path and reject a directory change before committing. */
static int local_ready(void){return localdir[0]&&!pending&&batch_at>=batch_n&&!turn_active;}
static int local_selected(char*name){int i,n,selected=0;if(activepane!=lp)return 0;n=(int)SendMessage(lp,LB_GETCOUNT,0,0);for(i=0;i<n&&i<128;i++)if(SendMessage(lp,LB_GETSEL,i,0)>0){if(++selected==1&&!item_name(lp,i,name))selected=2;}return selected==1&&core_valid(name);}
static int local_done(int rc){confirm_op=0;if(rc){status("Local operation failed | Check name, access or empty folder");return 0;}local_list();status("Local operation complete");return 1;}
static int name_commit(int op,const char*source,const char*other){char dst[272];unsigned n=slen(localdir);if(!local_ready()||!core_valid(other)||!n||n+13>=sizeof(dst))return 0;
 if(op==120){if(differs(source,localdir))return 0;}else{unsigned i;for(i=0;i<n;i++)if(!source[i]||source[i]!=localdir[i])return 0;if(!core_valid(source+n)||plat_attr(source)<0)return 0;}
 textcopy(dst,localdir);append(dst,other);if(plat_attr(dst)>=0){status("Destination exists | Not overwritten");return 0;}
 return local_done(op==120?plat_mkdir(dst):plat_rename(source,dst));}
static void name_close(void){HWND h=promptw;promptw=promptedit=promptok=promptcancel=promptlabel=0;promptop=0;if(h)DestroyWindow(h);SetFocus(lp);}
static void name_open(int op,const char*source,const char*old){if(promptw)return;promptop=op;textcopy(promptpath,source);promptw=CreateWindow(cls,op==120?"Create directory":"Rename local item",WS_POPUP|WS_CAPTION|WS_SYSMENU,120,30,300,96,mainw,NULL,instance,NULL);if(!promptw){promptop=0;status("Cannot open name prompt");return;}
 promptlabel=CreateWindow("STATIC","New DOS 8.3 name:",WS_CHILD|WS_VISIBLE|SS_LEFT,8,4,280,16,promptw,NULL,instance,NULL);
 promptedit=CreateWindow("EDIT",old,WS_CHILD|WS_VISIBLE|WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,8,22,280,20,promptw,(HMENU)126,instance,NULL);
 promptok=CreateWindow("BUTTON","&OK",WS_CHILD|WS_VISIBLE|BS_DEFPUSHBUTTON|WS_TABSTOP,80,46,64,20,promptw,(HMENU)127,instance,NULL);
 promptcancel=CreateWindow("BUTTON","&Cancel",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON|WS_TABSTOP,150,46,64,20,promptw,(HMENU)128,instance,NULL);
 if(!promptedit||!promptok||!promptcancel||!promptlabel){name_close();status("Cannot create name controls");return;}SendMessage(promptedit,EM_LIMITTEXT,12,0);ShowWindow(promptw,SW_SHOWNORMAL);SetFocus(promptedit);SendMessage(promptedit,EM_SETSEL,0,MAKELONG(0,0xffff));}
static void name_accept(void){char other[14];if(!promptw)return;if(!GetWindowText(promptedit,other,sizeof(other))||!core_valid(other)){SetWindowText(promptlabel,"Enter a valid DOS 8.3 name:");return;}if(name_commit(promptop,promptpath,other))name_close();else SetWindowText(promptlabel,"Not applied: check name, path or queue");}
static void local_action(int op){char name[13];int a;
 if(!local_ready()||promptw){confirm_op=0;status("Wait for queued files or load LL.INI");return;}
 if(op==120){confirm_op=0;name_open(op,localdir,"");return;}
 if(!local_selected(name)){confirm_op=0;status("Select one local file or folder (not ..)");return;}
 textcopy(pathbuf,localdir);append(pathbuf,name);a=plat_attr(pathbuf);if(a<0){confirm_op=0;status("Local item no longer exists");return;}
 if(op==121){confirm_op=0;name_open(op,pathbuf,name);return;}
 if(confirm_op!=op||differs(confirm_path,pathbuf)){confirm_op=op;textcopy(confirm_path,pathbuf);textcopy(statusbuf,a&16?"Kill again to remove empty folder ":"Kill again to delete ");append(statusbuf,name);status(statusbuf);return;}
 local_done(a&16?plat_rmdir(pathbuf):plat_delete(pathbuf));}
static int sendstatus(int kind,unsigned code){u8 b[2];set16(b,code);return core_frameout(kind,b,2);}
static int validname(void){return gui_plen>=2&&gui_plen<=13&&gui_payload[gui_plen-1]==0&&core_valid((char*)gui_payload);}
static int timed_send(const char*n){int r;payload_dir=PUT;speed_begin("SH-TX",n);r=core_send(n);speed_end_op(r&&!gui_statuscode);payload_dir=0;clear_activity();return r;}
static int timed_receive(void){int r;char n[14];if(gui_plen==21&&!gui_payload[12])textcopy(n,(char*)gui_payload);else textcopy(n,"UNKNOWN");payload_dir=GET;speed_begin("SH-RX",n);r=core_receive();speed_end_op(r&&!gui_statuscode);payload_dir=0;clear_activity();return r;}
static void result(void){last_result=gui_statuscode;if(gui_statuscode)batch_n=batch_at=0;if(gui_statuscode==0){textcopy(statusbuf,"Transfer complete | CRC verified");speed_rate_text(statusbuf);status_now(statusbuf);}else if(gui_statuscode==EXISTS)status_now("Destination exists | Not overwritten");else{textcopy(statusbuf,"Transfer failed | result ");dec(statusbuf+slen(statusbuf),gui_statuscode);status_now(statusbuf);}}
/* Collect the list entirely before invoking USER. No per-entry painting
 * or synchronous window messages inside the wire receive loop. */
static int remote_list(void){int k;listed=0;list_ready=0;
 if(remotedir[0]){textcopy(listnames[listed],"..");listattrs[listed]=16;listsizes[listed++]=0;}
 while((k=core_framein())==ENTRY){if(gui_plen!=22||gui_payload[12])return 0;
  if(!core_valid((char*)gui_payload)||listed>=128)continue;
  textcopy(listnames[listed],(char*)gui_payload);listattrs[listed]=gui_payload[17];listsizes[listed++]=get32(gui_payload+13);}
 if(k!=RESULT||gui_plen!=2)return 0;gui_statuscode=get16(gui_payload);list_ready=1;return 1;}
static void render_remote(void){unsigned n;LRESULT i;int sel=-1,changed;char old[16],name[32],row[32];if(!list_ready||!online)return;list_ready=0;
 if(gui_statuscode){status_now("Remote directory unavailable");list_report=0;return;}
 changed=SendMessage(rp,LB_GETCOUNT,0,0)!=(LRESULT)listed;
 for(n=0;!changed&&n<listed;n++){file_row(row,listnames[n],listattrs[n],listsizes[n]);if(SendMessage(rp,LB_GETTEXT,n,(LPARAM)(LPSTR)name)<0||differs(name,row)||remoteattrs[n]!=listattrs[n])changed=1;}
 if(changed){old[0]=0;selection(rp,old);list_begin(rp);zero(remoteattrs,sizeof(remoteattrs));
  for(n=0;n<listed;n++){file_row(row,listnames[n],listattrs[n],listsizes[n]);i=SendMessage(rp,LB_ADDSTRING,0,(LPARAM)(LPCSTR)row);if(i>=0&&i<128){remoteattrs[i]=listattrs[n];if(same(old,listnames[n]))sel=(int)i;}}
  list_end(rp,sel>=0?sel:(listed?0:-1));}
 if(list_report&&!pending)status_now(interrupted?"Reconnected | Verify interrupted operation":"Connected | Select file, Send or Get");list_report=0;}
static int server_list(void){u8 ent[22];int r;pattern();r=plat_find(dta,pathbuf,1);while(!r){if(core_valid((char*)dta+30)){zero(ent,22);textcopy((char*)ent,(char*)dta+30);copy(ent+13,dta+26,4);ent[17]=dta[21];copy(ent+18,dta+24,2);copy(ent+20,dta+22,2);if(!core_frameout(ENTRY,ent,22))return 0;}r=plat_find(dta,pathbuf,0);}return sendstatus(RESULT,OK);}
static int poll_turn(void){u8 req[14];int op,k,n;if(gui_plen<1||gui_plen>64||gui_payload[gui_plen-1])return 0;
 if(differs(remotedir,(char*)gui_payload)){textcopy(remotedir,(char*)gui_payload);wantlist=list_report=1;if(pending||batch_at<batch_n){pending=0;batch_n=batch_at=0;status_now("Remote path changed | queue cancelled");}header_dirty=1;}
 if(wantlist&&!pending){last_op=LIST;req[0]=LIST;if(!core_frameout(LL_CLIENT,req,1)||!remote_list())return 0;wantlist=0;return 1;}
 if(!pending){last_op=0;if(!core_frameout(LL_IDLE,0,0))return 0;++idles;return 1;}
 op=pending;last_op=(u16)op;pending=0;
 if(differs(queuedir,localdir)){batch_n=batch_at=0;status_now("Local path changed | queue cancelled");return core_frameout(LL_IDLE,0,0);}
 turn_mutation=1;req[0]=(u8)op;textcopy((char*)req+1,pendingname);n=slen(pendingname)+2;
 if(!core_frameout(LL_CLIENT,req,n))return 0;
 if(op==PUT){status_now("Sending file...");if(!timed_send(pendingname))return 0;if(!gui_statuscode){++sent_ok;wantlist=1;}list_report=0;result();return 1;}
 k=core_framein();if(k==RESULT&&gui_plen==2){gui_statuscode=get16(gui_payload);if(op==CHDIR&&!gui_statuscode){wantlist=list_report=1;status_now("Remote directory changed");return 1;}result();return 1;}
 if(op==GET&&k==PUT&&gui_plen==21&&gui_payload[12]==0&&!differs((char*)gui_payload,pendingname)){status_now("Receiving file...");if(!timed_receive())return 0;if(!gui_statuscode){++got_ok;local_dirty=1;}result();return 1;}return 0;}
static int host_turn(int k){int ok,changed=0;char name[13];++host_ops;textcopy(savedir,localdir);textcopy(localdir,serverdir);
 if(k==GET||k==PUT||k==CHDIR)turn_mutation=1;
 switch(k){case LIST:ok=server_list();break;
 case GET:if(!validname())ok=sendstatus(RESULT,INVALID);else{textcopy(name,(char*)gui_payload);status_now("Host requested file | Sending...");ok=timed_send(name);if(ok){if(!gui_statuscode)++sent_ok;result();}}break;
 case PUT:status_now("Host sending file | Receiving...");ok=timed_receive();if(ok){if(!gui_statuscode){++got_ok;changed=1;}result();}break;
 case CHDIR:if(gui_plen>=2&&gui_plen<=13&&gui_payload[gui_plen-1]==0&&descend(localdir,(char*)gui_payload)){textcopy(serverdir,localdir);ok=sendstatus(RESULT,OK);status_now("Host directory changed");}else ok=sendstatus(RESULT,INVALID);break;
 default:ok=sendstatus(RESULT,INVALID);break;}
 textcopy(localdir,savedir);if(changed&&!differs(localdir,serverdir))local_dirty=1;return ok;}
static void tick(void){int k;u16 now,gap;if(!online)return;
 now=net_ticks();if(serviced){gap=(u16)(now-last_service);if(gap>max_gap)max_gap=gap;}
 serviced=1;last_service=turn_start=now;turn_active=1;turn_mutation=0;feedback_started=0;++poll_calls;
 k=core_poll();if(k<0){lost("Transport receive failed");goto done;}
 if(!k){if((u16)(net_ticks()-last_host)>=core_idle_limit()){gui_neterror=809;lost("Host inactivity timeout");}goto done;}k=core_framein();if(k<0){lost("AUAT frame receive failed");goto done;}
 last_kind=(u16)k;if(k==QUIT){recovering=0;retry_left=0;disconnect();status("Host disconnected");goto done;}
 if(k==LL_POLL){if(!poll_turn()){lost("Host poll / directory / transfer failed");goto done;}}
 else{last_op=(u16)k;if(!host_turn(k)){lost("Host request failed");goto done;}}
 ++turns;last_host=net_ticks();turn_mutation=0;
 done:last_duration=(u16)(net_ticks()-turn_start);turn_active=0;
 /* List is complete and no modem response is outstanding. */
 if(online&&header_dirty){header_dirty=0;pane_title(rframe,"Remote: ",remotedir[0]?remotedir:"Host root");}
 if(online&&deferred_status){deferred_status=0;status(deferred_text);}
 if(speed_active){if(!speed_log())status("Transfer ended | LLSPEED.LOG write failed");}render_remote();if(local_dirty&&online){local_dirty=0;local_list();}if(online)batch_next();activity();log_flush();}
static void connect_attempt(int automatic){int k;
 if(!automatic){
  status("Reading LL.INI...");gui_neterror=0;poll_calls=turns=idles=last_kind=last_op=last_service=max_gap=last_duration=turn_start=failed_duration=0;
  serviced=turn_active=0;listed=0;list_ready=local_dirty=0;sent_ok=got_ok=host_ops=queued_ops=last_result=0;
  retry_attempts=retry_left=0;interrupted=turn_mutation=0;clear_activity();
  if(!loadcfg()){failstatus("Invalid LL.INI or ROOT");return;}
  retry_left=core_retry_count();retry_delay=core_retry_delay();local_list();
 }else{++retry_attempts;serviced=0;turn_mutation=0;}
 recovering=0;gui_neterror=0;status("Opening network connection...");opened=1;
 if(core_connect()){lost("Network open failed");return;}
 /* Don't paint between HELLO and the first host turn. */
 if(!core_frameout(HELLO,hello,14)){lost("HELLO send failed");return;}
 k=core_framein();if(k!=WELCOME||(gui_plen!=0&&gui_plen!=2)){lost("WELCOME receive failed");return;}
 core_flow_set(gui_plen==2&&get16(gui_payload)==0x4000U);online=wantlist=list_report=1;remotedir[0]=0;pending=0;last_host=net_ticks();
 SetWindowText(toolbar[1],"&Disconnect");pane_title(rframe,"Remote: ","Host root");shell_caption();status(gui_plen==2&&get16(gui_payload)==0x4000U?"Connected | ACK 2 KiB":"Connected | Legacy host (no ACK)");
}
static void connect_click(void){if(countdown){countdown=0;SetWindowText(toolbar[1],"&Connect");status("Automatic connection cancelled");return;}if(online||recovering){clean_disconnect();status("Offline");return;}connect_attempt(0);}
static void countdown_tick(void){unsigned left;char b[]="Connect (5)";if(!countdown||busy||promptw)return;left=(u16)(net_ticks()-countdown_start);if(left>=91){countdown=0;busy=1;connect_attempt(0);busy=0;SetWindowText(toolbar[1],online?"&Disconnect":recovering?"Cancel":"&Connect");return;}left=5-(left/19);if(!left)left=1;b[9]=(char)('0'+left);if(countdown!=(int)left){countdown=left;SetWindowText(toolbar[1],b);}}
static void recovery_tick(void){if(recovering&&!busy&&(u16)(net_ticks()-retry_started)>=retry_delay){busy=1;--retry_left;connect_attempt(1);busy=0;}}
#ifndef LLWIN_UI_TEST
/* Same registered class, but these child windows only paint their indicator.
 * A hollow circle remains readable on monochrome adapters. */
static void lamp_paint(HWND h){PAINTSTRUCT ps;HDC dc;RECT r;HBRUSH b,oldb;HPEN oldp;int on=h==rxlight?rx_on:tx_on;dc=BeginPaint(h,&ps);if(dc){GetClientRect(h,&r);b=on?CreateSolidBrush(h==rxlight?RGB(255,0,0):RGB(0,160,0)):NULL;oldb=(HBRUSH)SelectObject(dc,b?b:GetStockObject(on?BLACK_BRUSH:WHITE_BRUSH));oldp=(HPEN)SelectObject(dc,GetStockObject(BLACK_PEN));Ellipse(dc,0,0,r.right,r.bottom);SelectObject(dc,oldp);SelectObject(dc,oldb);if(b)DeleteObject(b);}EndPaint(h,&ps);}
#include "SHELLKEY.H"
static void sync_focus(void){pane_focus(GetFocus());}
static int key_input(const MSG*m){HWND f,order[13];int i,at=-1,k,cmd=0;unsigned n;static const unsigned ids[]={108,109,103,104,120,122,121,101,102,105,115,116,124};
 if(busy||(m->message!=WM_KEYDOWN&&m->message!=WM_SYSKEYDOWN))return 0;k=m->wParam;f=GetFocus();
 if(promptw){if(k==VK_ESCAPE){name_close();return 1;}if(k==VK_RETURN){if(f==promptcancel)name_close();else name_accept();return 1;}if(k==VK_TAB){int back=(GetKeyState(VK_SHIFT)&0x8000)!=0;SetFocus(f==promptedit?(back?promptcancel:promptok):f==promptok?(back?promptedit:promptcancel):(back?promptok:promptedit));return 1;}if(m->message==WM_SYSKEYDOWN&&k=='C'){name_close();return 1;}if(m->message==WM_SYSKEYDOWN&&k=='O'){name_accept();return 1;}return 0;}
 order[0]=lp;order[1]=rp;order[2]=toolbar[2];order[3]=toolbar[3];order[4]=localops[0];order[5]=localops[2];order[6]=localops[1];order[7]=toolbar[0];order[8]=toolbar[1];order[9]=toolbar[4];order[10]=toolbar[5];order[11]=serial_profile?toolbar[6]:logcheck;order[12]=logcheck;n=serial_profile?13:12;
 for(i=0;i<(int)n;i++)if(f==order[i])at=i;if(at<0&&f!=mainw)return 0;
 if(k==VK_TAB){SetFocus(order[llw_next(at,n,(GetKeyState(VK_SHIFT)&0x8000)!=0)]);sync_focus();return 1;}
 if(m->message==WM_SYSKEYDOWN){switch(k){case 'R':cmd=101;break;case 'C':cmd=102;break;case 'S':cmd=103;break;case 'G':cmd=104;break;case 'X':cmd=105;break;case 'H':cmd=115;break;case 'T':if(serial_profile)cmd=116;break;case 'M':cmd=120;break;case 'N':cmd=121;break;case 'K':cmd=122;break;case 'L':cmd=124;break;}}
 else if(k==VK_RETURN&&at>=0)cmd=f==logcheck?124:ids[at];else if(k==VK_F7)cmd=115;else if(k==VK_F8&&serial_profile)cmd=116;else if(k==VK_F2)cmd=101;else if(k==VK_F3)cmd=102;else if(k==VK_F5)cmd=103;else if(k==VK_F6)cmd=104;
 if(cmd==108||cmd==109)SendMessage(mainw,WM_COMMAND,cmd,MAKELONG(0,LBN_DBLCLK));else if(cmd)SendMessage(mainw,WM_COMMAND,cmd,0);else return 0;return 1;}
#endif
/* CGA 640x200 startup: fit the actual client rectangle (caption/frame
 * consume screen space). Larger windows gain list/log space, not controls. */
static void layout(void){RECT r;int w,h,bw,x,i,pw,ph,n,logh,bar,sh,cx,cy,sy;static const unsigned bottom[]={0,1,4,5,6};GetClientRect(mainw,&r);w=r.right;h=r.bottom;if(w<340||h<120)return;
 bar=h<145?16:20;sh=h<145?14:16;ph=h-bar-sh-4;logh=0;
 if(showlog){logh=h<145?20:h/5;if(logh>70)logh=70;if(logh>ph-72)logh=ph-72;ph-=logh+1;}
 pw=(w-96)/2;cx=pw+8;cy=(ph-70)/2;
 MoveWindow(lframe,4,0,pw,ph,TRUE);MoveWindow(rframe,cx+84,0,pw,ph,TRUE);MoveWindow(lp,10,16,pw-12,ph-20,TRUE);MoveWindow(rp,cx+90,16,pw-12,ph-20,TRUE);
 /* Identical 80 x 14 buttons at every client size; only the group moves. */
 MoveWindow(toolbar[2],cx,cy,80,14,TRUE);MoveWindow(toolbar[3],cx,cy+14,80,14,TRUE);MoveWindow(localops[0],cx,cy+28,80,14,TRUE);MoveWindow(localops[2],cx,cy+42,80,14,TRUE);MoveWindow(localops[1],cx,cy+56,80,14,TRUE);
 if(showlog)MoveWindow(logpane,4,ph+1,w-8,logh,TRUE);sy=h-sh-1;MoveWindow(st,4,sy,w-80,sh,TRUE);MoveWindow(rxlight,w-74,sy+2,9,9,TRUE);MoveWindow(rxlabel,w-62,sy,23,sh,TRUE);MoveWindow(txlight,w-38,sy+2,9,9,TRUE);MoveWindow(txlabel,w-26,sy,23,sh,TRUE);
 n=serial_profile?5:4;bw=(w-88)/n;x=2;for(i=0;i<n;i++){MoveWindow(toolbar[bottom[i]],x,sy-bar-1,bw-2,bar,TRUE);x+=bw;}MoveWindow(logcheck,x+2,sy-bar-1,w-x-4,bar,TRUE);}
static void toggle_log(void){showlog=!showlog;SendMessage(logcheck,BM_SETCHECK,showlog,0);if(!showlog)ShowWindow(logpane,SW_HIDE);layout();if(showlog){ShowWindow(logpane,SW_SHOW);InvalidateRect(logpane,NULL,TRUE);log_dirty=1;log_flush();}}
LRESULT CALLBACK __export __loadds wndproc(HWND h,UINT m,WPARAM w,LPARAM l){char s[16];
#ifndef LLWIN_UI_TEST
 if(promptw&&h==promptw){if(m==WM_CLOSE||(m==WM_COMMAND&&w==128)){name_close();return 0;}if(m==WM_COMMAND&&w==127){name_accept();return 0;}return DefWindowProc(h,m,w,l);}
 if(h!=mainw){if((h==rxlight||h==txlight)&&m==WM_PAINT){lamp_paint(h);return 0;}return DefWindowProc(h,m,w,l);}
#endif
 if(http_active&&(m==WM_COMMAND||m==WM_CLOSE||m==WM_LL_START))return 0;
 switch(m){case WM_LL_START:if(!busy){busy=1;startup_trace("08 message loop entered; reading LL.INI");if(loadcfg()){startup_trace("09 configuration loaded; enumerating local files");local_list();status("Offline | Connect to host");startup_trace("10 READY; local directory loaded");if(autoconnect){autoconnect=0;countdown=5;countdown_start=net_ticks();SetWindowText(toolbar[1],"Connect (5)");status("Automatic connection in 5 seconds | Click to cancel");}layout();}else{status("Invalid LL.INI | Connect to retry");startup_trace("10 READY; configuration missing or invalid");}busy=0;}return 0;case WM_SIZE:if(h==mainw&&st)layout();return 0;case WM_COMMAND:if(busy||promptw)return 0;busy=1;if(w!=122)confirm_op=0;switch(w){case 124:toggle_log();break;case 120:case 121:case 122:local_action(w);break;case 101:if(localdir[0])local_list();wantlist=list_report=1;break;case 102:connect_click();break;case 103:queue(PUT);break;case 104:queue(GET);break;case 105:busy=0;DestroyWindow(h);return 0;case 115:if(!llw_http_allowed(online,opened,recovering,0))status("Disconnect before HTTP tools");else{countdown=0;SetWindowText(toolbar[1],"&Connect");http_requested=1;}break;case 116:if(serial_profile){if(!llw_http_allowed(online,opened,recovering,0))status("Disconnect before Terminal");else{countdown=0;SetWindowText(toolbar[1],"&Connect");terminal_requested=1;}}break;case 108:case 109:{HWND pane=w==108?lp:rp;int i;pane_focus(pane);if(HIWORD(l)==LBN_DBLCLK&&!pending&&batch_at>=batch_n&&(i=cursor_item(pane,s))>=0){if(pane==lp){if(descend(localdir,s))local_list();else queue(PUT);}else if(remoteattrs[i]&16)queue_path(s);else queue(GET);}break;}}busy=0;return 0;case WM_CLOSE:if(busy)return 0;if(promptw)name_close();DestroyWindow(h);return 0;case WM_DESTROY:clean_disconnect();PostQuitMessage(0);return 0;}return DefWindowProc(h,m,w,l);}
static HWND child(const char*c,const char*s,DWORD style,int id){HWND h=CreateWindow(c,s,WS_CHILD|WS_VISIBLE|style,0,0,1,1,mainw,(HMENU)id,instance,NULL);
#ifndef LLWIN_UI_TEST
 ui_font(h,same(c,"LISTBOX"));
#endif
 return h;}
static int shell_main(unsigned inst){WNDCLASS wc;MSG msg;int i;static const char *names[]={"&Refresh","&Connect","&Send >","< &Get","E&xit","&HTTP","&Terminal"};static const char*ops[]={"< &MkDir","< Re&name","< &Kill"};startup_trace("01 C entry after InitTask and InitApp");instance=(HINSTANCE)inst;
#ifndef LLWIN_UI_TEST
 /* Command tail parsed once by the unified entry. */
#endif
 zero(&wc,sizeof(wc));wc.lpfnWndProc=wndproc;wc.hInstance=instance;
#ifndef LLWIN_UI_TEST
 wc.hIcon=shell_icon();
#endif
 wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.hbrBackground=(HBRUSH)GetStockObject(WHITE_BRUSH);wc.lpszClassName=cls;startup_trace("02 RegisterClass");if(!RegisterClass(&wc)){startup_trace("FAIL RegisterClass");return 1;}startup_trace("03 CreateWindow main");mainw=CreateWindow(cls,title,WS_OVERLAPPEDWINDOW,4,2,624,180,NULL,NULL,instance,NULL);if(!mainw){startup_trace("FAIL CreateWindow main");return 1;}startup_trace("04 CreateWindow children");lframe=child("BUTTON","Local:",BS_GROUPBOX,117);rframe=child("BUTTON","Remote: Offline",BS_GROUPBOX,118);for(i=0;i<3;i++)localops[i]=child("BUTTON",ops[i],BS_PUSHBUTTON|WS_TABSTOP,120+i);for(i=0;i<7;i++)toolbar[i]=child("BUTTON",names[i],BS_PUSHBUTTON|WS_TABSTOP,i>=5?110+i:101+i);ShowWindow(toolbar[6],SW_HIDE);logcheck=child("BUTTON","Show &Log",BS_CHECKBOX|WS_TABSTOP,124);lp=child("LISTBOX","",WS_BORDER|WS_VSCROLL|LBS_NOTIFY|LBS_MULTIPLESEL|WS_TABSTOP,108);rp=child("LISTBOX","",WS_BORDER|WS_VSCROLL|LBS_NOTIFY|LBS_MULTIPLESEL|WS_TABSTOP,109);logpane=child("LISTBOX","",WS_BORDER|WS_VSCROLL,119);ShowWindow(logpane,SW_HIDE);activepane=lp;st=child("STATIC","Offline",SS_LEFT,110);rxlabel=child("STATIC","RX",SS_LEFT,111);txlabel=child("STATIC","TX",SS_LEFT,112);
#ifdef LLWIN_UI_TEST
 rxlight=child("STATIC","",SS_BLACKRECT,113);txlight=child("STATIC","",SS_BLACKRECT,114);if(rxlight)ShowWindow(rxlight,SW_HIDE);if(txlight)ShowWindow(txlight,SW_HIDE);
#else
 rxlight=child(cls,"",0,113);txlight=child(cls,"",0,114);
#endif
 if(!localops[0]||!localops[1]||!localops[2]||!lp||!rp||!st||!logcheck||!rxlabel||!txlabel||!rxlight||!txlight||!lframe||!rframe||!logpane){startup_trace("FAIL pane creation");return 1;}for(i=0;i<7;i++)if(!toolbar[i]){startup_trace("FAIL toolbar creation");return 1;}startup_trace("05 ShowWindow");ShowWindow(mainw,SW_SHOWNORMAL);startup_trace("06 Layout and paint");layout();UpdateWindow(mainw);
#ifndef LLWIN_UI_TEST
 SetFocus(lp);
#endif
 startup_trace("07 entering GetMessage");if(!PostMessage(mainw,WM_LL_START,0,0)){status("Press Connect to load configuration");startup_trace("07 PostMessage failed; GUI available");}/* Offline: normal blocking message loop. Online: one UI message then one
 * eligible network service turn, even if messages are queued continuously.
 * PeekMessage cooperatively gives Windows a chance to run other tasks.
 * No USER calls during a modem byte receive; no nested network turns. */
 for(;;){
  if(!online&&!recovering&&!countdown){if(GetMessage(&msg,NULL,0,0)<=0)break;
#ifndef LLWIN_UI_TEST
 if(!key_input(&msg))
#endif
 {TranslateMessage(&msg);DispatchMessage(&msg);}}
  else{if(PeekMessage(&msg,NULL,0,0,PM_REMOVE)){if(msg.message==WM_QUIT)break;
#ifndef LLWIN_UI_TEST
 if(!key_input(&msg))
#endif
 {TranslateMessage(&msg);DispatchMessage(&msg);}}}
  #ifndef LLWIN_UI_TEST
 sync_focus();
#endif
 if(http_requested){http_requested=0;shell_http();}if(terminal_requested){terminal_requested=0;shell_terminal();}countdown_tick();
  log_flush();if(online&&!busy&&core_poll_due()){busy=1;tick();busy=0;}else if(recovering)recovery_tick();
 }
 return 0;}

#include "LLWHTTP.H"

#include "LLWTERM.H"
