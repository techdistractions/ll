/* W009 local navigation */
/* LiteLink source guide:
 * 80x25 foreground file manager, included by AGENT.C.
 * Keyboard callbacks queue intent only. ui_poll performs wire I/O on a granted turn.
 * Local browsing and the folder exported to the host are independent.
 * See DOCS/SOURCE-GUIDE.md for queue journals, screen buffers and ownership rules.
 */
/* LiteLink 80x25 foreground manager. Keyboard work never initiates wire I/O. */
#ifdef LLD_SHARED_RS
#define UI_PRODUCT "LLD"
#else
#define UI_PRODUCT "LLShell"
#endif
#define UI_ITEMS 128
#define UI_ROWS 17
typedef struct {char name[13];u8 attr,tag;u16 date,time;u32 size;} UiItem;
static UiItem u_local[UI_ITEMS],u_remote[UI_ITEMS];
static unsigned u_nl,u_nr,u_sel[2],u_top[2],u_side,u_total_remote;
static int u_live,u_dirty,u_connected,ui_quitting,u_refresh=1,u_want_list=1,u_prompt,u_target,u_op,u_opside,u_cancel,u_queue_side,u_qpaused,u_view_dirty,u_journal_ok;
static u16 u_vseg=0xb800,u_oldmode,u_oldcursor,u_tick;
static char u_locrel[64],u_remrel[64],u_status[80],u_input[121],u_arg1[13],u_arg2[13],u_promptlabel[80];
static u8 u_queueattr[UI_ITEMS];static TreeState u_tree;static u16 u_treefail,u_qdirs;static unsigned u_treeop;
static char u_queue[UI_ITEMS][13];static unsigned u_qcount,u_qnext,u_qok,u_qfail;
#ifdef LLD_SHARED_RS
#define u_cache lld_scratch.shell.cache
#define u_attrs lld_scratch.shell.attrs
#define u_view lld_scratch.shell.view
#else
static u8 u_cache[2000],u_attrs[2000],u_view[2048];
#endif
static char u_output[80];static unsigned u_outlen;
static void ui_local_operation(void);static void ui_localrefresh(void);
static int u_preserved_mode;
static u16 ui_keyread(void);static u16 ui_mode(void);static u16 ui_cursor(void);static void ui_cursor_set(u16);static void ui_modeset(u16);static void ui_vwrite(u16,u16,const char*,u16,u16);
#ifdef LLD_SHARED_RS
#pragma aux ui_keyread="pushf" "push bx" "push cx" "push dx" "push si" "push di" "push bp" "push ds" "push es" "mov ah,1" "int 16h" "jz short K0" "xor ah,ah" "int 16h" "jmp short K1" "K0:" "xor ax,ax" "K1:" "pop es" "pop ds" "pop bp" "pop di" "pop si" "pop dx" "pop cx" "pop bx" "popf" value [ax] modify [ax];
#else
#pragma aux ui_keyread="mov ah,1" "int 16h" "jz short K0" "xor ah,ah" "int 16h" "jmp short K1" "K0:" "xor ax,ax" "K1:" value [ax] modify [ax];
#endif
#pragma aux ui_mode="mov ah,0fh" "int 10h" "cld" value [ax] modify [ax bx];
#pragma aux ui_cursor="mov ah,3" "xor bh,bh" "int 10h" "cld" value [cx] modify [ax bx cx dx];
#pragma aux ui_cursor_set="mov ah,1" "int 10h" "cld" parm [cx] modify [ax];
#pragma aux ui_modeset="xor ah,ah" "int 10h" "cld" parm [ax] modify [ax];
#pragma aux ui_vwrite="push es" "cld" "mov es,ax" "mov ah,dl" "jcxz short V1" "V0:" "lodsb" "stosw" "loop V0" "V1:" "pop es" parm [ax] [di] [si] [cx] [dx] modify [ax di si cx];
static void ui_note(const char*s){unsigned n=slen(s);if(n>79)n=79;copy(u_status,s,n);u_status[n]=0;u_dirty=1;}
#ifdef LLD_SHARED_RS
#define ui_number lld_decimal
#else
static void ui_number(char*s,u32 n){static const u32 p[]={1000000000UL,100000000UL,10000000UL,1000000UL,100000UL,10000UL,1000UL,100UL,10UL,1UL};unsigned i,j=slen(s);int started=0;char c;for(i=0;i<10;i++){c='0';while(n>=p[i]){n-=p[i];c++;}if(c!='0'||started||i==9){s[j++]=c;started=1;}}s[j]=0;}
#endif
static int ui_output(const char*s){if(!u_live)return 0;while(*s){char c=*s++;if(c=='\n'){u_output[u_outlen]=0;if(u_outlen)ui_note(u_output);u_outlen=0;}else if(c!='\r'&&u_outlen<79)u_output[u_outlen++]=c;}return 1;}
static void ui_piece(unsigned row,unsigned col,unsigned width,const char*s,u8 attr){char text[81];unsigned i,n,at;int changed=0;if(row>=25||col>=80||width>80-col)return;n=slen(s);at=row*80+col;for(i=0;i<width;i++){text[i]=i<n?s[i]:' ';if(u_cache[at+i]!=(u8)text[i]||u_attrs[at+i]!=attr)changed=1;u_cache[at+i]=text[i];u_attrs[at+i]=attr;}if(changed)ui_vwrite(u_vseg,at*2,text,width,attr);}
static UiItem*ui_items(unsigned side){return side?u_remote:u_local;}
static unsigned ui_count(unsigned side){return side?u_nr:u_nl;}
#include "LLDCURSOR.H"
static void ui_clamp(unsigned side){lld_clamp(ui_count(side),UI_ROWS,&u_sel[side],&u_top[side]);}
static UiItem*ui_selected(void){return u_sel[u_side]<ui_count(u_side)?ui_items(u_side)+u_sel[u_side]:0;}
static void ui_sort(UiItem*items,unsigned n){unsigned i,j;UiItem value;for(i=1;i<n;i++){value=items[i];j=i;while(j&&itemorder(value.name,value.attr,items[j-1].name,items[j-1].attr)<0){items[j]=items[j-1];j--;}items[j]=value;}}
static void ui_nav(UiItem*items,unsigned*n){zero(items,2*sizeof(UiItem));textcopy(items[0].name,".");textcopy(items[1].name,"..");items[0].attr=items[1].attr=16;*n=2;}
static u8 ui_colour(UiItem*it,int selected){unsigned k=itemkind(it->name,it->attr);if(u_oldmode==7)return selected?0x70:(it->tag||k==1?0x0f:7);if(selected)return it->tag?0x3e:0x30;if(it->tag)return 0x1e;return k==1?0x1b:(k==2?0x1a:(k==3?0x1e:(k==4?0x1f:(k==5?0x18:0x17))));}
static void ui_render(void){unsigned side,row,n,i,tags;char b[100];u32 bytes;UiItem*items;u8 base=u_oldmode==7?7:0x17,head=u_oldmode==7?0x70:0x30;if(!u_live||!u_dirty)return;u_dirty=0;ui_piece(0,0,80,u_connected?" LiteLink " UI_PRODUCT " " LL_VERSION "  |  Connected":" LiteLink " UI_PRODUCT " " LL_VERSION "  |  Waiting for connection",head);textcopy(b," Local: ");textcopy(b+slen(b),u_locrel[0]?u_locrel:"\\");ui_piece(1,0,40,b,u_side?base:head);textcopy(b," Peer: ");textcopy(b+slen(b),u_remrel[0]?u_remrel:"\\");ui_piece(1,40,40,b,u_side?head:base);ui_piece(2,0,40,"  Name                 Size / Type",base);ui_piece(2,40,40,"  Name                 Size / Type",base);
 for(side=0;side<2;side++){items=ui_items(side);n=ui_count(side);ui_clamp(side);for(row=0;row<UI_ROWS;row++){i=u_top[side]+row;b[0]=0;if(i<n){b[0]=items[i].tag?'*':' ';b[1]=' ';b[2]=0;textcopy(b+2,items[i].name);while(slen(b)<21)textcopy(b+slen(b)," ");if(same(items[i].name,"."))textcopy(b+slen(b),"<CURRENT>");else if(same(items[i].name,".."))textcopy(b+slen(b),"<PARENT>");else if(items[i].attr&16)textcopy(b+slen(b),"<FOLDER>");else ui_number(b,items[i].size);}ui_piece(3+row,side*40,40,b,i<n?ui_colour(items+i,side==u_side&&i==u_sel[side]):base);ui_piece(3+row,39,1,"|",base);}}
 tags=0;bytes=0;items=ui_items(u_side);for(i=0;i<ui_count(u_side);i++)if(items[i].tag){tags++;if(!(items[i].attr&16))bytes+=items[i].size;}textcopy(b," Selected ");ui_number(b,tags);textcopy(b+slen(b),"  File bytes ");ui_number(b,bytes);textcopy(b+slen(b),"   Queue ");ui_number(b,u_qnext);textcopy(b+slen(b),"/");ui_number(b,u_qcount);if(u_total_remote>UI_ITEMS-2)textcopy(b+slen(b),"  More entries than fit in view");ui_piece(20,0,80,b,base);ui_piece(21,0,80,u_status,head);b[0]=0;if(u_prompt){textcopy(b,u_promptlabel);if(slen(b)+slen(u_input)<sizeof(b))textcopy(b+slen(b),u_input);}ui_piece(22,0,80,b,base);ui_piece(23,0,80,"Tab pane  Enter open  Backspace up  Space/Ins select  + pattern  * all  - clear",base);ui_piece(24,0,80,"F2 refresh  F5 copy  F6 rename  F7 folder  F8 command  Del delete  F10 quit",head);}
static int ui_path(char*out,const char*rel){return ll_absjoin(out,rootabs,rel,64);}
static int ui_enter(void){return ll_absvalid(u_locrel,64)&&u_locrel[0]==rootabs[0]&&dchdir(u_locrel)==0;}
static void ui_restore_server(void){char p[128];if(ui_path(p,remotecwd)&&dchdir(p)==0)return;logline("Export cwd restore failed; closing session");dchdir(rootabs);ui_quitting=1;u_connected=0;}
static int ui_descend(char*p,const char*name){unsigned n=slen(p);if(same(name,"."))return 1;if(same(name,"..")){while(n&&p[n-1]!='\\')n--;if(n)n--;p[n]=0;return 1;}if(!valid(name)||n+slen(name)+2>=64)return 0;if(n)p[n++]='\\';textcopy(p+n,name);return 1;}
static int ui_wild(const char*s,const char*p){const char*star=0,*retry=0;if(same(p,"*.*"))return 1;while(*s){char a=upper(*s),b=upper(*p);if(*p=='?'||a==b){s++;p++;}else if(*p=='*'){star=p++;retry=s;}else if(star){p=star+1;s=++retry;}else return 0;}while(*p=='*')p++;return !*p;}
static void ui_localrefresh(void){int rc,scanbad=0;unsigned i,j,scanned=0;
#ifdef LLD_SHARED_RS
 /* The journal buffer is idle during synchronous enumeration; avoid 1664B stack use. */
 char (*tags)[13]=(char (*)[13])u_view;
#else
 char tags[UI_ITEMS][13];
#endif
 unsigned nt=0;for(i=0;i<u_nl;i++)if(u_local[i].tag)textcopy(tags[nt++],u_local[i].name);u_nl=0;if(!ui_enter()){textcopy(u_locrel,rootabs);nt=0;u_qcount=u_qnext=0;if(!ui_enter()){ui_restore_server();ui_clamp(0);u_dirty=1;ui_note("Local folder unavailable.");return;}ui_note("Local folder unavailable; queue stopped at export root.");}ui_nav(u_local,&u_nl);dsetdta(dta);rc=dfind("*.*");while(rc==0){char*name=(char*)dta+30;if(++scanned>4096||!dta_name_ok(dta)){scanbad=1;break;}if(valid(name)&&u_nl<UI_ITEMS){UiItem*it=u_local+u_nl++;zero(it,sizeof(*it));textcopy(it->name,name);it->attr=dta[21];it->size=get32(dta+26);it->date=get16(dta+24);it->time=get16(dta+22);for(j=0;j<nt;j++)if(same(tags[j],name))it->tag=1;}rc=dnext();}ui_sort(u_local,u_nl);ui_clamp(0);ui_restore_server();if(scanbad){logline("Local directory scan invalid or exceeded 4096 entries");ui_note("Local directory scan incomplete; check AGENT.LOG.");}u_dirty=1;}
static void ui_prompt_start(int what,const char*label){u_prompt=what;u_target=u_side;u_input[0]=0;textcopy(u_promptlabel,label);u_dirty=1;}
static void ui_queue_start(void){unsigned i;UiItem*it=ui_items(u_side);if(u_qcount&&u_qpaused){u_qpaused=0;u_view_dirty=1;ui_note("Resuming saved copy queue.");return;}if(u_qcount||u_op){ui_note("Finish or cancel the current queue first.");return;}u_qcount=u_qnext=u_qok=u_qfail=u_qdirs=0;zero(&u_tree,sizeof(u_tree));zero(u_queueattr,sizeof(u_queueattr));u_queue_side=u_side;for(i=0;i<ui_count(u_side);i++)if(it[i].tag&&valid(it[i].name)){u_queueattr[u_qcount]=it[i].attr&16;textcopy(u_queue[u_qcount++],it[i].name);}if(!u_qcount){it=ui_selected();if(it&&valid(it->name)){u_queueattr[u_qcount]=it->attr&16;textcopy(u_queue[u_qcount++],it->name);}}if(u_qcount){u_view_dirty=1;ui_note("Copy queued; folders include contents. Existing files are preserved.");}else ui_note("Select files or folders to copy.");}
static void ui_key(u16 key){unsigned scan=key>>8,ch=key&255,n,i;UiItem*it;if(u_prompt){if(ch==27){u_prompt=0;u_dirty=1;return;}if(u_prompt==5){if(ch=='y'||ch=='Y'){u_op=AU_DELETE;u_opside=u_target;u_prompt=0;}else if(ch=='n'||ch=='N'){u_prompt=0;}u_dirty=1;return;}n=slen(u_input);if(ch==8){if(n)u_input[n-1]=0;}else if(ch==13){if(u_prompt==1){u_op=JOB_SUBMIT;u_opside=u_target;}else if(u_prompt==2){it=ui_items(u_target);for(i=0;i<ui_count(u_target);i++)if(valid(it[i].name)&&ui_wild(it[i].name,u_input))it[i].tag=1;}else if(!valid(u_input)){ui_note("Enter a DOS 8.3 name without a path.");return;}else{u_op=u_prompt==3?RENAME:MKDIR;textcopy(u_arg2,u_input);u_opside=u_target;}u_prompt=0;}else if(ch>=32&&ch<127&&n<(u_prompt==1?120:12)){u_input[n]=ch;u_input[n+1]=0;}u_dirty=1;return;}
 if(ch==27){u_cancel=1;ui_note("Cancel requested; current file completes before the queue stops.");return;}if(ch==9){u_side^=1;u_dirty=1;return;}n=ui_count(u_side);if(scan==0x48&&u_sel[u_side])u_sel[u_side]--;else if(scan==0x50&&u_sel[u_side]+1<n)u_sel[u_side]++;else if(scan==0x49)u_sel[u_side]=u_sel[u_side]>UI_ROWS?u_sel[u_side]-UI_ROWS:0;else if(scan==0x51&&n)u_sel[u_side]=u_sel[u_side]+UI_ROWS<n?u_sel[u_side]+UI_ROWS:n-1;else if(scan==0x47)u_sel[u_side]=0;else if(scan==0x4f&&n)u_sel[u_side]=n-1;else if(ch==' '||scan==0x52){it=ui_selected();if(it&&valid(it->name)){it->tag^=1;if(u_sel[u_side]+1<n)u_sel[u_side]++;}}else if(ch=='*'||ch==1||ch=='-'){it=ui_items(u_side);for(i=0;i<n;i++)if(valid(it[i].name))it[i].tag=ch!='-';}else if(ch=='+')ui_prompt_start(2,"Tag pattern: ");else if(scan==0x3c){u_refresh=u_want_list=1;}else if(scan==0x3f)ui_queue_start();else if(scan==0x44){ui_quitting=1;if(!u_connected)set16(netstate+4018,1);ui_note("Closing connection...");}else if(u_qcount||u_op){ui_note("Queue active: Esc stops after this file.");}else if(scan==0x42||scan==0x43){if(dos_legacy)ui_note("DOS command execution requires DOS 3.3+.");else ui_prompt_start(1,"Run DOS command: ");}else if(scan==0x40){it=ui_selected();if(it&&valid(it->name)){textcopy(u_arg1,it->name);ui_prompt_start(3,"Rename to: ");}}else if(scan==0x41)ui_prompt_start(4,"Create directory: ");else if(scan==0x53){it=ui_selected();if(it&&!(it->attr&16)){textcopy(u_arg1,it->name);ui_prompt_start(5,"Delete selected file? Y/N ");}}else if(ch==8){textcopy(u_arg1,"..");u_op=CHDIR;u_opside=u_side;}else if(ch==13){it=ui_selected();if(it&&(it->attr&16)){textcopy(u_arg1,it->name);u_op=CHDIR;u_opside=u_side;}}else if(ch>=33&&ch<127&&n){unsigned at;it=ui_items(u_side);for(i=1;i<=n;i++){at=(u_sel[u_side]+i)%n;if(upper(it[at].name[0])==upper((char)ch)){u_sel[u_side]=at;break;}}}u_dirty=1;}
#ifdef LLD_SHARED_RS
#include "LLDKEY.H"
static void ui_xfer_line(const char*s){if(!u_live){dwrite(1,s,slen(s));dwrite(1,"\r\n",2);return;}ui_note(s);ui_piece(21,0,80,u_status,u_oldmode==7?0x70:0x30);}
#endif
void __cdecl ll_ui_idle(void){u16 now;
#ifdef LLD_SHARED_RS
 if(!u_live)return;ui_capture_wait();if(ui_net_active)return;now=net_ticks();if(now==u_tick)return;u_tick=now;ui_dispatch();
#else
 u16 key;unsigned count=0;if(!u_live)return;now=net_ticks();if(now==u_tick)return;u_tick=now;while(count++<8&&(key=ui_keyread())!=0)ui_key(key);
#endif
if(!u_connected){ui_local_operation();if(u_view_dirty){ui_save();u_view_dirty=0;if(!u_journal_ok){u_qpaused=1;ui_note("Cannot save copy queue; fix disk space/permissions, then F5.");}}if(u_refresh){ui_localrefresh();u_refresh=0;}}ui_render();}
#ifdef LLD_SHARED_RS
/* C foreground only: while awaiting a new host command, input intent and
 * display may advance without a host poll. No DOS operations here. */
static u16 ui_fg_tick;
static void ui_idle(void){u16 now;ll_ui_idle();if(!u_live||!ui_waiting_command||!ui_net_active||xfer_active)return;now=net_ticks();if(now==ui_fg_tick)return;ui_fg_tick=now;ui_dispatch();ui_render();}
#else
static void ui_idle(void){ll_ui_idle();}
#endif
static void ui_viewpath(char*p,const char*leaf){homepath(p,leaf);}
static void ui_save(void){char p[80],tmp[80];unsigned i;int f,ok;u32 c;u_journal_ok=0;if(!u_live){u_journal_ok=1;return;}zero(u_view,sizeof(u_view));copy(u_view,"LLV3",4);textcopy((char*)u_view+4,u_locrel);textcopy((char*)u_view+68,u_remrel);set16(u_view+132,u_side);set16(u_view+134,u_qcount);set16(u_view+136,u_qnext);set16(u_view+138,u_queue_side);for(i=0;i<u_qcount;i++)copy(u_view+144+i*13,u_queue[i],13);copy(u_view+1808,u_queueattr,128);tree_pack(u_view+1936,&u_tree);set16(u_view+2036,u_qok);set16(u_view+2038,u_qfail);set16(u_view+2040,u_treefail);set16(u_view+2042,u_qdirs);c=crcstep(0xffffffffUL,u_view,2044)^0xffffffffUL;set32(u_view+2044,c);ui_viewpath(tmp,"LLVIEW.NEW");ui_viewpath(p,"LLVIEW.DAT");f=dcreate(tmp);if(f<0)return;ok=dwrite(f,u_view,sizeof(u_view))==sizeof(u_view);if(dclose(f)<0)ok=0;if(ok){ddelete(p);if(drename(tmp,p)<0)logline("UI view journal rename failed");else u_journal_ok=1;}else ddelete(tmp);}
static int ui_read_view(const char*leaf){char p[80];int f,n;ui_viewpath(p,leaf);f=dopen(p);if(f<0)return 0;n=dread(f,u_view,sizeof(u_view));dclose(f);return n==sizeof(u_view)&&u_view[0]=='L'&&u_view[1]=='L'&&u_view[2]=='V'&&(u_view[3]=='1'||u_view[3]=='2'||u_view[3]=='3')&&get32(u_view+2044)==(crcstep(0xffffffffUL,u_view,2044)^0xffffffffUL);}
static void ui_load(void){unsigned i;if(!ui_read_view("LLVIEW.NEW")&&!ui_read_view("LLVIEW.DAT"))return;if(u_view[67]||u_view[131]||get16(u_view+134)>UI_ITEMS||get16(u_view+136)>get16(u_view+134)||get16(u_view+138)>1)return;/* V1/V2 local path is export-relative; V3 is drive-absolute. */if(!relvalid((char*)u_view+68))return;if(u_view[3]=='3'){if(!ll_absvalid((char*)u_view+4,64)||u_view[4]!=rootabs[0])return;textcopy(u_locrel,(char*)u_view+4);}else if(!ui_path(u_locrel,(char*)u_view+4))return;textcopy(u_remrel,(char*)u_view+68);u_side=get16(u_view+132)&1;u_qcount=get16(u_view+134);u_qpaused=resume_pending?0:1;u_qnext=get16(u_view+136);u_queue_side=get16(u_view+138);for(i=0;i<u_qcount;i++){if(u_view[144+i*13+12]||!valid((char*)u_view+144+i*13)){u_qcount=0;break;}textcopy(u_queue[i],(char*)u_view+144+i*13);}if(u_view[3]=='2'||u_view[3]=='3'){copy(u_queueattr,u_view+1808,128);if(!tree_unpack(&u_tree,u_view+1936)){u_qcount=0;zero(&u_tree,sizeof(u_tree));}u_qok=get16(u_view+2036);u_qfail=get16(u_view+2038);u_treefail=get16(u_view+2040);u_qdirs=get16(u_view+2042);}ui_note("Restored view; F5 resumes saved copy queue.");}
/* Close/reopen the existing log to commit a checkpoint even if DOS 2.x
 * subsequently hangs. Absolute control-home path, not the exported root. */
static void ui_start_trace(const char*s){char p[80];if(logfd==0xffff)return;logline(s);clk_trace("checkpoint");dclose(logfd);logfd=0xffff;homepath(p,"AGENT.LOG");logfd=dopenrw(p);if(logfd!=0xffff&&dseekend(logfd)<0){dclose(logfd);logfd=0xffff;}}
static void ui_start(void){u16 info;
 ui_start_trace("START: BIOS video setup");info=ui_mode();u_oldmode=info&255;clk_trace("after INT10 mode query");
 u_oldcursor=ui_cursor();clk_trace("after INT10 cursor query");
 /* Avoid unnecessary video BIOS mode reset on the already-80-column XT. */
 u_preserved_mode=dos_legacy&&(info>>8)==80&&(u_oldmode==2||u_oldmode==3||u_oldmode==7);
 if(u_preserved_mode)logline("START: preserving existing 80-column video mode");
 else ui_modeset(u_oldmode==7?7:3);
 clk_trace("after mode selection");u_vseg=u_oldmode==7?0xb000:0xb800;
 ui_cursor_set(0x2000);clk_trace("after INT10 cursor hide");
 zero(u_cache,sizeof(u_cache));zero(u_attrs,sizeof(u_attrs));u_live=1;u_tick=net_ticks()-1;textcopy(u_locrel,rootabs);
 ui_note("Starting file manager...");ui_start_trace("START: first screen render");ui_render();ui_start_trace("START: first screen complete");
 ui_note("Loading saved view...");ui_render();ui_start_trace("START: loading saved view");ui_load();
 ui_note("Scanning local directory...");ui_render();ui_start_trace("START: local directory scan");ui_localrefresh();u_refresh=0;ui_start_trace("START: local directory scan returned");
 if(!same(u_status,"Local directory scan incomplete; check AGENT.LOG."))ui_note("Connecting to configured peer...");ui_render();ui_start_trace("START: populated screen complete");
}
static void ui_shutdown(void){if(!u_live)return;ui_save();u_live=0;if(u_preserved_mode){char blank[80];unsigned i;for(i=0;i<80;i++)blank[i]=32;for(i=0;i<25;i++)ui_vwrite(u_vseg,i*160,blank,80,7);}else ui_modeset(u_oldmode);ui_cursor_set(u_oldcursor);clk_trace("after UI shutdown");}
static int ui_list_remote(void){int k;unsigned i,j,nt=0;char tags[UI_ITEMS][13];for(i=0;i<u_nr;i++)if(u_remote[i].tag)textcopy(tags[nt++],u_remote[i].name);u_nr=0;u_total_remote=0;ui_nav(u_remote,&u_nr);while((k=framein())==ENTRY){if(plen!=22||payload[12]||!valid((char*)payload))return 0;u_total_remote++;if(u_nr<UI_ITEMS){UiItem*it=u_remote+u_nr++;zero(it,sizeof(*it));textcopy(it->name,(char*)payload);it->size=get32(payload+13);it->attr=payload[17];it->date=get16(payload+18);it->time=get16(payload+20);for(j=0;j<nt;j++)if(same(tags[j],it->name))it->tag=1;}}ui_sort(u_remote,u_nr);ui_clamp(1);u_want_list=0;u_dirty=1;if(k!=RESULT||plen!=2)return 0;if(get16(payload)!=OK)ui_note("Peer directory unavailable or truncated; connection preserved.");return 1;}
static void ui_local_operation(void){int status=OK;char rel[64];if(!u_op||u_opside||u_op==JOB_SUBMIT)return;if(!ui_enter()){ui_note("Local folder unavailable.");u_op=0;return;}if(u_op==CHDIR){textcopy(rel,u_locrel);if(!ll_absdescend(rel,u_arg1,64)||dchdir(rel)<0)status=IOERR;else{u_nl=0;textcopy(u_locrel,rel);u_sel[0]=u_top[0]=0;}}else if(u_op==RENAME){if(exists(u_arg2))status=EXISTS;else if(drename(u_arg1,u_arg2)<0)status=IOERR;}else if(u_op==MKDIR){if(dmkdir(u_arg2)<0)status=IOERR;}else if(u_op==AU_DELETE){logline("UI local delete begin");logline(u_arg1);if(ddelete(u_arg1)<0)status=IOERR;lognum("UI local delete result",status);}ui_restore_server();
#ifdef LLD_SHARED_RS
 if(u_op==AU_DELETE){u_refresh=0;ui_localrefresh();lognum("UI local delete refreshed entries",u_nl);}
 else u_refresh=1;
#else
 u_refresh=1;
#endif
 u_op=0;ui_save();ui_note(status==OK?"Local operation complete.":"Local operation failed; existing files preserved.");}
static void ui_queue_finish(void){char b[80];textcopy(b,"Queue complete: ");ui_number(b,u_qok);textcopy(b+slen(b)," files copied, ");ui_number(b,u_qfail);textcopy(b+slen(b)," failed/skipped, ");ui_number(b,u_qdirs);textcopy(b+slen(b)," folders.");ui_note(b);u_qcount=u_qnext=0;u_refresh=u_want_list=1;ui_save();}
static void ui_tree_done(void){unsigned i;UiItem*it=ui_items(u_queue_side);if(u_qfail==u_treefail)for(i=0;i<ui_count(u_queue_side);i++)if(same(it[i].name,u_queue[u_qnext]))it[i].tag=0;zero(&u_tree,sizeof(u_tree));u_qnext++;ui_save();if(u_qnext==u_qcount)ui_queue_finish();}
static void ui_tree_failed(unsigned st){u_qfail++;logline("Folder copy item");logline(u_tree.rel);lognum("Folder copy status",st);}
static unsigned ui_tree_prepare(void){unsigned work=0;int st;char full[67];u8 e[22];if(!peer_tree){ui_tree_failed(INVALID);ui_note("Folder copying requires LiteLink 0.0.12 at both ends.");u_treefail=u_qfail-1;ui_tree_done();return 0;}if(!u_tree.phase){u_treefail=u_qfail;if(!tree_begin(&u_tree,u_queue[u_qnext])){ui_tree_failed(INVALID);ui_tree_done();return 0;}}
 while(work++<8){if(u_tree.phase==TP_MKDIR){if(!u_queue_side){u_treeop=TC_MKDIR;break;}st=dos_tree_mkdir(u_locrel,u_tree.rel);ui_restore_server();if(st==OK){u_qdirs++;u_tree.phase=TP_SCAN;}else{ui_tree_failed(st);tree_leave(&u_tree);}}
 else if(u_tree.phase==TP_SCAN){if(u_queue_side){u_treeop=TC_SCAN;break;}if(!dos_tree_path(full,u_locrel,u_tree.rel))st=-1;else st=dos_tree_scan(full,u_tree.index[u_tree.depth-1],e);ui_restore_server();if(st>0){if(!tree_child(&u_tree,(char*)e,e[17]))ui_tree_failed(INVALID);}else if(st==-2){ui_tree_failed(INVALID);u_tree.index[u_tree.depth-1]++;}else{if(st<0)ui_tree_failed(IOERR);tree_leave(&u_tree);}}
 else if(u_tree.phase==TP_FILE){u_treeop=u_queue_side?TC_GET:TC_PUT;break;}
 if(!u_tree.phase){ui_tree_done();return 0;}}
 ui_save();if(!u_journal_ok){u_qpaused=1;ui_note("Cannot save folder progress; copy paused.");return 0;}return work<=8?LL_TREE:0;}
static int ui_tree_reply(void){int k,ok=1,st=OK;char full[67],leaf[13];if(u_treeop==TC_SCAN){k=framein();if(k==ENTRY&&plen==22&&!payload[12]&&valid((char*)payload)){if(!tree_child(&u_tree,(char*)payload,payload[17]))ui_tree_failed(INVALID);}else if(k==RESULT&&plen==2){st=get16(payload);if(st==TREE_SKIP){ui_tree_failed(INVALID);u_tree.index[u_tree.depth-1]++;}else{if(st!=OK)ui_tree_failed(st);tree_leave(&u_tree);}}else return 0;}
 else if(u_treeop==TC_MKDIR){st=statusin(RESULT);if(st<0)return 0;if(st==OK){u_qdirs++;u_tree.phase=TP_SCAN;}else{ui_tree_failed(st);tree_leave(&u_tree);}}
 else{if(u_treeop==TC_PUT){st=statusin(RESULT);if(st<0)return 0;if(st==OK){if(!dos_tree_parent(full,leaf,u_locrel,u_tree.rel))return 0;last_file_status=PROTOCOL;ok=sendfile(leaf);st=last_file_status;ui_restore_server();}}
 else{if(!dos_tree_parent(full,leaf,u_locrel,u_tree.rel))return 0;last_file_status=PROTOCOL;k=framein();if(k==RESULT&&plen==2)st=get16(payload);else if(k==PUT){ok=recvfile();st=last_file_status;}else ok=0;ui_restore_server();}if(!ok)return 0;if(st==OK)u_qok++;else ui_tree_failed(st);tree_file_done(&u_tree);}
 if(!u_tree.phase)ui_tree_done();else ui_save();u_dirty=1;return 1;}
/* Only this foreground turn dispatcher starts DOS-initiated wire operations.
 * Pending queue state must be saved before copying; every return keeps frame alignment. */
static int ui_poll(void){u8 req[124];unsigned n,i,op=0;int k,ok=1,status=OK;char name[13];UiItem*source;if(!plen||plen>64||payload[plen-1])return 0;u_connected=1;if(!same(u_remrel,(char*)payload)){textcopy(u_remrel,(char*)payload);u_nr=u_sel[1]=u_top[1]=0;u_want_list=1;if(u_qcount){u_qcount=u_qnext=0;ui_note("Peer path changed; queue stopped safely. Re-tag to continue.");}}
#ifdef LLD_SHARED_RS
 ui_capture(8);ui_dispatch();
#endif
 ui_local_operation();if(u_view_dirty){ui_save();u_view_dirty=0;if(!u_journal_ok){u_qpaused=1;ui_note("Cannot save copy queue; fix disk space/permissions, then F5.");}}if(u_refresh){ui_localrefresh();u_refresh=0;}
#ifdef LLD_SHARED_RS
 ui_render();
#endif
 if(ui_quitting)op=QUIT;else if(u_cancel)op=LL_CANCEL;else if(u_op==JOB_SUBMIT)op=JOB_SUBMIT;else if(u_op&&u_opside)op=u_op;else if(u_want_list)op=LIST;else if(u_qnext<u_qcount&&!u_qpaused){if(u_queueattr[u_qnext]&16)op=ui_tree_prepare();else op=u_queue_side?GET:PUT;}req[0]=(u8)op;n=1;
 if(!op){ui_render();return frameout(LL_IDLE,0,0);}if(op==LL_TREE){char rel[64];if(!reljoin(rel,u_remrel,u_tree.rel)){ui_tree_failed(INVALID);ui_tree_done();return frameout(LL_IDLE,0,0);}req[1]=(u8)u_treeop;set16(req+2,u_treeop==TC_SCAN?u_tree.index[u_tree.depth-1]:0);textcopy((char*)req+4,rel);n=slen(rel)+5;}else if(op==GET||op==PUT){textcopy(name,u_queue[u_qnext]);textcopy((char*)req+1,name);n+=slen(name)+1;}else if(op==JOB_SUBMIT){textcopy((char*)req+1,u_input);n+=slen(u_input)+1;}else if(op==CHDIR||op==AU_DELETE){textcopy((char*)req+1,u_arg1);n+=slen(u_arg1)+1;}else if(op==MKDIR){textcopy((char*)req+1,u_arg2);n+=slen(u_arg2)+1;}else if(op==RENAME){textcopy((char*)req+1,u_arg1);n+=slen(u_arg1)+1;textcopy((char*)req+n,u_arg2);n+=slen(u_arg2)+1;}if(!frameout(LL_CLIENT,req,n))return 0;
 if(op==QUIT){k=framein();return k==QUIT&&plen==0;}if(op==LL_CANCEL){u_cancel=0;u_qcount=u_qnext=0;zero(&u_tree,sizeof(u_tree));ui_save();ui_note("Queue cancelled after current file.");return framein()==RESULT&&plen==2;}
 if(op==LIST)return ui_list_remote();
 if(op==LL_TREE)return ui_tree_reply();
 if(op==JOB_SUBMIT){char actual[67];u_op=0;if(!ui_enter())return 0;actual[0]=0;dgetdir(actual);logline("UI command folder requested");logline(u_locrel);logline("UI command actual DOS directory");logline(actual);k=framein();if(k!=JOB_SUBMIT){ui_restore_server();return 0;}ok=jobrequest(k);ui_restore_server();if(!job_handoff)ui_note("Command rejected by ALLOWRUN/supervisor policy.");return ok;}
 if(op==GET||op==PUT){if(!ui_enter())return 0;last_file_status=PROTOCOL;if(op==PUT)ok=sendfile(name);else{k=framein();if(k==RESULT&&plen==2){last_file_status=get16(payload);ok=1;}else if(k==PUT)ok=recvfile();else ok=0;}status=last_file_status;ui_restore_server();if(!ok)return 0;if(status==OK){u_qok++;source=ui_items(u_queue_side);for(i=0;i<ui_count(u_queue_side);i++)if(same(source[i].name,name))source[i].tag=0;}else u_qfail++;logline("UI queued file");lognum(name,status);u_qnext++;ui_save();if(!u_journal_ok){u_qpaused=1;ui_note("Queue checkpoint failed; copy paused safely.");}if(u_qnext==u_qcount)ui_queue_finish();else{char b[80];textcopy(b,status==OK?"Copied ":"Skipped/failed ");textcopy(b+slen(b),name);ui_note(b);}return 1;}
 k=framein();if(k!=RESULT||plen!=2)return 0;status=get16(payload);if(op==CHDIR&&status==OK){ui_descend(u_remrel,u_arg1);u_nr=u_sel[1]=u_top[1]=0;}u_op=0;u_want_list=1;ui_save();ui_note(status==OK?"Peer operation complete.":"Peer operation failed; existing files preserved.");return 1;}
#ifdef LL_TEST
static int ui_stuff(u16);
#pragma aux ui_stuff="mov ah,5" "int 16h" "xor ah,ah" parm [cx] value [ax] modify [ax];
static void ui_vread(u16,char*,u16);
#pragma aux ui_vread="push es" "mov es,ax" "xor si,si" "jcxz short R1" "R0:" "mov al,es:[si]" "mov [di],al" "add si,2" "inc di" "loop R0" "R1:" "pop es" parm [ax] [di] [cx] modify [ax si di cx];
static unsigned u_dump_number;
static int ui_test_input(void){unsigned i;char p[80];int f;if(plen&1||plen>24)return statusout(RESULT,INVALID);for(i=0;i<plen;i+=2)if(ui_stuff(get16(payload+i)))return statusout(RESULT,IOERR);u_tick=net_ticks()-1;ui_idle();if(!plen){ui_vread(u_vseg,u_view,2000);{char leaf[13];unsigned v,j;do{v=++u_dump_number;textcopy(leaf,"LLSC0000.TXT");for(j=0;j<4;j++){leaf[7-j]=(char)('0'+v%10);v/=10;}homepath(p,leaf);}while(exists(p));}f=dcreate(p);if(f>=0){for(i=0;i<25;i++){dwrite(f,u_view+i*80,80);dwrite(f,"\r\n",2);}dclose(f);}}return statusout(RESULT,OK);}
#endif
