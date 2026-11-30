/* RS2WiFi command terminal. Exclusive buffered COMM, no socket or DOS UART.
 * Poll a bounded chunk before painting; only printable modem output is shown. */
extern int core_terminal_open(void),core_terminal_read(u8*,unsigned),core_terminal_write(u8);
extern void core_terminal_close(void);
extern u16 core_terminal_com(void),core_terminal_error(void),core_transport_baud(void);
static HWND tw,tl,te,ts,tb,tc;
static int term_open,term_registered,term_quit;
static unsigned term_pos,term_len,term_col;static u16 term_last_rx;
static u8 term_out[128];
static char term_line[80];
static void term_status(const char*s){if(ts)SetWindowText(ts,s);}
static void term_flush(void){if(term_col){term_line[term_col]=0;log_add(tl,term_line);term_col=0;}}
static void term_stop(void){if(term_open){core_terminal_close();term_open=0;}term_pos=term_len=0;term_flush();}
static void term_error(void){char b[48];u16 e=core_terminal_error();term_stop();textcopy(b,"COMM error ");if(e&0x8000){append(b,"-");dec(b+slen(b),(u16)(0-e));}else dec(b+slen(b),e);if(e==65524U)append(b," (unsupported baud)");term_status(b);}
static void term_send(void){int n;if(!term_open){term_status("COM closed; return to Shell");return;}if(term_pos<term_len){term_status("Sending; wait");return;}n=GetWindowText(te,(char*)term_out,sizeof(term_out)-1);if(n<=0)return;term_out[n]='\r';term_len=n+1;term_pos=0;SetWindowText(te,"");term_status("Sending command...");}
static void term_poll(void){u8 b[128];int n,i,j,wr;if(!term_open)return;n=core_terminal_read(b,sizeof(b));if(n<0){term_error();return;}if(n)term_last_rx=net_ticks();for(i=0;i<n;i++){u8 c=b[i];if(c=='\n'||c=='\r'){term_flush();continue;}if(c<32||c==127)c='.';term_line[term_col++]=(char)c;if(term_col==sizeof(term_line)-1)term_flush();}if(!n&&term_col&&(u16)(net_ticks()-term_last_rx)>=3)term_flush();
 for(j=0;j<16&&term_pos<term_len;j++){wr=core_terminal_write(term_out[term_pos]);if(wr<0){term_error();return;}if(!wr)break;term_pos++;}if(term_len&&term_pos==term_len){term_len=term_pos=0;term_status("Command sent | awaiting response");}}
static void term_layout(void){RECT r;int w,h;if(!tw||!ts)return;GetClientRect(tw,&r);w=r.right;h=r.bottom;if(w<180||h<80)return;MoveWindow(tl,4,4,w-8,h-57,TRUE);MoveWindow(ts,4,h-52,w-8,14,TRUE);MoveWindow(te,4,h-36,w-8,16,TRUE);MoveWindow(tb,4,h-19,(w-12)/2,18,TRUE);MoveWindow(tc,(w+4)/2,h-19,(w-12)/2,18,TRUE);}
LRESULT CALLBACK __export __loadds termwnd(HWND h,UINT m,WPARAM w,LPARAM l){switch(m){case WM_SIZE:term_layout();return 0;case WM_COMMAND:if(w==301){term_send();return 0;}if(w==302){DestroyWindow(h);return 0;}break;case WM_CLOSE:DestroyWindow(h);return 0;case WM_DESTROY:term_stop();tw=0;return 0;}return DefWindowProc(h,m,w,l);}
static HWND term_child(const char*c,const char*s,DWORD style,int id){HWND h=CreateWindow(c,s,WS_CHILD|WS_VISIBLE|style,0,0,1,1,tw,(HMENU)id,instance,NULL);ui_font(h,same(c,"LISTBOX"));return h;}
static void shell_terminal(void){WNDCLASS wc;MSG m;char b[80];if(!serial_profile||!llw_http_allowed(online,opened,recovering,busy))return;
 if(!loadcfg()||!serial_profile){status("Terminal requires RS2WIFI in LL.INI");return;}
 if(!term_registered){zero(&wc,sizeof(wc));wc.lpfnWndProc=termwnd;wc.hInstance=instance;
#ifndef LLWIN_UI_TEST
 wc.hIcon=shell_icon();
#endif
 wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.hbrBackground=(HBRUSH)GetStockObject(WHITE_BRUSH);wc.lpszClassName="LLWTERM";if(!RegisterClass(&wc)){status("Cannot create Terminal class");return;}term_registered=1;}
 textcopy(b,"Lite Link Windows b" LL_BUILD_TEXT " [Terminal] COM");dec(b+slen(b),core_terminal_com());append(b," @ ");dec(b+slen(b),core_transport_baud());
 ts=0;term_col=term_len=term_pos=term_quit=0;tw=CreateWindow("LLWTERM",b,WS_OVERLAPPEDWINDOW,4,2,624,180,NULL,NULL,instance,NULL);if(!tw){status("Cannot create Terminal window");return;}
 tl=term_child("LISTBOX","",WS_BORDER|WS_VSCROLL,303);te=term_child("EDIT","AT",WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,304);tb=term_child("BUTTON","&Send (Enter)",BS_PUSHBUTTON|WS_TABSTOP,301);tc=term_child("BUTTON","&Shell (Esc)",BS_PUSHBUTTON|WS_TABSTOP,302);ts=term_child("STATIC","",SS_LEFT,305);if(!tl||!te||!tb||!tc||!ts){DestroyWindow(tw);status("Cannot create Terminal controls");return;}SendMessage(te,EM_LIMITTEXT,126,0);
 http_active=1;ShowWindow(mainw,SW_HIDE);ShowWindow(tw,SW_SHOWNORMAL);term_layout();SetFocus(te);SendMessage(te,EM_SETSEL,0,MAKELONG(0,0xffff));term_open=core_terminal_open();if(!term_open)term_error();else term_status("Enter AT command | Enter sends | Esc returns");
 while(tw){int have=term_open?PeekMessage(&m,NULL,0,0,PM_REMOVE):GetMessage(&m,NULL,0,0);if((term_open&&have&&m.message==WM_QUIT)||(!term_open&&have<=0)){term_quit=1;break;}if(have){if(m.message==WM_KEYDOWN&&m.wParam==VK_ESCAPE){DestroyWindow(tw);continue;}if((m.message==WM_KEYDOWN&&m.wParam==VK_RETURN)||(m.message==WM_SYSKEYDOWN&&m.wParam=='S'&&GetFocus()!=tc)){if(GetFocus()==tc)DestroyWindow(tw);else term_send();}else if(m.message==WM_KEYDOWN&&m.wParam==VK_TAB){HWND f=GetFocus();int back=(GetKeyState(VK_SHIFT)&0x8000)!=0;SetFocus(f==te?(back?tc:tb):f==tb?(back?te:tc):(back?tb:te));}else{TranslateMessage(&m);DispatchMessage(&m);}}if(tw)term_poll();}
 if(tw)DestroyWindow(tw);http_active=0;ShowWindow(mainw,SW_SHOWNORMAL);status("Offline | Terminal closed");SetFocus(lp);if(term_quit)PostQuitMessage(0);}
