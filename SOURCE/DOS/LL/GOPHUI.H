/* LLDTEL Gopher browser, standard 80-column DOS text display, active page.
 * No DOS 3+ calls, no CRT, no ANSI.SYS or mouse dependency. */
#include "GOPHER.H"
static GpDoc gp_doc;
static GpTarget gp_current,gp_next,gp_history[GP_HISTORY];
static unsigned gp_depth,gp_saved[GP_HISTORY],gp_sel,gp_top,gp_seg,gp_page,gp_base;
static char gp_scratch[GP_LINE],gp_query[254],gp_file[13],gp_bar[81];
static int gp_fetch_rc,gp_nodot;
static void gp_drawrow(unsigned y,const char*s,unsigned a){unsigned i=0;unsigned char c;while(i<80&&*s){c=(unsigned char)*s++;gp_bar[i++]=(c<32||c==127)?' ':(char)c;}while(i<80)gp_bar[i++]=' ';gp_video(gp_seg,gp_base+y*160U,gp_bar,80,a);}
static unsigned gp_attr(unsigned a){return gp_seg==0xb000?(a==0x1f?7:a==0x70?0x70:7):a;}
static void gp_info(const char*s){gp_drawrow(23,s,gp_attr(0x70));}
static void gp_entry(unsigned y,unsigned idx){GpItem i;char b[81];unsigned n,j;const char*label,*tag;
 if(idx>=gp_doc.count){gp_drawrow(y,"",gp_attr(0x1f));return;}
 if(gp_doc.text){gp_drawrow(y,gp_row(&gp_doc,idx),gp_attr(0x1f));return;}
 if(!gp_decode(gp_row(&gp_doc,idx),gp_scratch,&i)){gp_drawrow(y,"",gp_attr(0x1f));return;}
 tag=i.type=='1'?"[DIR] ":i.type=='0'?"[TXT] ":i.type=='7'?"[FIND]":i.type=='9'||i.type=='5'?"[FILE]":i.type=='i'?"      ":i.type=='3'?"[ERR] ":"[ -- ]";
 n=0;while(*tag)b[n++]=*tag++;b[n++]=' ';label=i.label;for(j=0;n<80&&label[j];j++)b[n++]=label[j];b[n]=0;gp_drawrow(y,b,gp_attr(idx==gp_sel?0x70:0x1f));}
static void gp_repaint(void){unsigned j;char b[81];gp_drawrow(0," Lite Link Gopher | Enter Open | Backspace Back | F10 Exit",gp_attr(0x70));
 b[0]=0;for(j=0;j<78&&gp_current.host[j];j++)b[j]=gp_current.host[j];b[j]=0;gp_drawrow(1,b,gp_attr(0x1f));
 for(j=0;j<21;j++)gp_entry(j+2,gp_top+j);
 if(gp_fetch_rc)gp_info(" Retrieval incomplete/failed. Backspace returns to parent; R retries.");else if(gp_doc.truncated)gp_info(" Display cache full or malformed rows omitted; remaining items not shown.");else if(gp_nodot)gp_info(" Server closed without dot terminator; complete lines shown.");else if(!gp_doc.count)gp_info(" Empty document.");else gp_info(gp_doc.text?" Text document":" Select a directory, text, search or binary file.");
 gp_drawrow(24," Up/Down  PgUp/PgDn  Home/End  R Refresh  Esc Back  F10 Exit",gp_attr(0x70));gp_cursor(gp_page<<8,24U<<8);}
static int gp_prompt(const char*title,char*s,unsigned max){unsigned n=0,k,c,i;char b[81];s[0]=0;for(;;){i=0;while(title[i]&&i<25){b[i]=title[i];i++;}b[i++]=' ';{unsigned start=n>78-i?n-(78-i):0;unsigned j;for(j=start;j<n&&i<79;j++)b[i++]=s[j];}b[i]=0;gp_drawrow(23,b,gp_attr(0x70));gp_cursor(gp_page<<8,(23U<<8)|i);do{k=tel_key();}while(!k);c=k&255;if(k==0x4400U||c==27)return 0;if(c==13)return n!=0;if(c==8&&n)s[--n]=0;else if(c>=32&&c<=126&&n<max){s[n++]=(char)c;s[n]=0;}}}
static int gp_open(const GpTarget*t){cp(host,t->host);port=(u16)t->port;setup();return util_open();}
static int gp_fetch(void){unsigned n,i,q;int r,rc=5;u32 total=0;u16 tick;gp_reset(&gp_doc,gp_current.type=='0');gp_nodot=0;gp_info(" Loading... F10 aborts transfer");
 if(gp_open(&gp_current)){util_close();return 4;}q=len(gp_current.selector);cp(path,gp_current.selector);path[q++]='\r';path[q++]='\n';if(util_send(path,q))goto done;tick=net_ticks();
 for(;;){if(tel_key()==0x4400U)break;r=util_stream_recv(tel_rx,sizeof(tel_rx));if(r<0){if(r==-1&&!gp_doc.n&&!gp_doc.over){gp_nodot=!gp_doc.done;rc=0;}break;}if(!r){if((u16)(net_ticks()-tick)>=timeout*18U)break;continue;}tick=net_ticks();n=(unsigned)r;if(total+n>limit){rc=8;break;}total+=n;for(i=0;i<n;i++)gp_feed(&gp_doc,tel_rx[i]);if(gp_doc.done){rc=0;break;}if(gp_doc.truncated&&gp_doc.used>=GP_BYTES-GP_LINE){/* A partial directory is explicitly flagged. */rc=0;break;}}
 done:util_close();return rc;}
static void gp_move(unsigned to){unsigned old=gp_sel,top=gp_top;if(!gp_doc.count)return;if(to>=gp_doc.count)to=gp_doc.count-1;if(gp_doc.text){gp_sel=gp_top=to;if(top!=to)gp_repaint();return;}gp_sel=to;if(to<gp_top)gp_top=to;else if(to>=gp_top+21)gp_top=to-20;if(top!=gp_top)gp_repaint();else if(old!=to&&!gp_doc.text){gp_entry(old-top+2,old);gp_entry(to-top+2,to);} }
static void gp_download(void){int fd,rc;gp_file[0]=0;if(!gp_prompt("New DOS filename:",gp_file,12)||!gc_filename(gp_file)){gp_info(" Download cancelled or invalid filename.");return;}fd=create(gp_file);if(fd<0){gp_info(" Cannot create new file (existing files are never overwritten).");return;}gp_info(" Downloading... F10 aborts");if(gp_open(&gp_next))rc=4;else rc=gopher_session(1,gp_next.selector,fd);util_close();if(cl(fd)<0&&!rc)rc=6;if(rc)del(gp_file);gp_info(rc?" Download failed; incomplete file removed.":" Download complete.");}
static int gp_browser(const char*h,const char*s,u16 p){unsigned m=gp_mode(),k,c,scan;GpItem item;
 if((m>>8)!=80||((m&127)!=2&&(m&127)!=3&&(m&127)!=7)){say("Gopher browser needs an 80-column text mode. Use /GOPHERRAW instead.");return 3;}
 gp_seg=(m&127)==7?0xb000:0xb800;gp_base=gp_bda(0x4e);gp_page=gp_bda(0x62)&255;if(gp_base>0xf000U)return 3;
 cp(gp_current.host,h);cp(gp_current.selector,s);gp_current.port=p;gp_current.type='1';gp_depth=gp_sel=gp_top=0;gp_fetch_rc=gp_fetch();gp_repaint();
 for(;;){do{k=tel_key();}while(!k);c=k&255;scan=k>>8;if(k==0x4400U)break;
 if(c==27||c==8||(!c&&scan==0x4b)){if(!gp_depth){if(c==27)break;continue;}--gp_depth;gp_current=gp_history[gp_depth];gp_sel=gp_saved[gp_depth];gp_top=gp_sel>20?gp_sel-20:0;goto fetch;}
 if(c=='r'||c=='R'){goto fetch;}
 if(!c){if(scan==0x48)gp_move(gp_sel?gp_sel-1:0);else if(scan==0x50)gp_move(gp_sel+1);else if(scan==0x49)gp_move(gp_sel>21?gp_sel-21:0);else if(scan==0x51)gp_move(gp_sel+21);else if(scan==0x47)gp_move(0);else if(scan==0x4f)gp_move(gp_doc.count);continue;}
 if(c!=13||gp_doc.text||!gp_doc.count)continue;if(!gp_decode(gp_row(&gp_doc,gp_sel),gp_scratch,&item)||!gp_followable(&item)){gp_info(" Informational or unsupported item type.");continue;}
 gp_query[0]=0;if(item.type=='7'&&!gp_prompt("Search:",gp_query,253)){gp_repaint();continue;}
 if(!gp_target(&gp_next,&item,gp_query)){gp_info(" Invalid or too long selector/search.");continue;}
 if(item.type=='9'||item.type=='5'){gp_download();continue;}
 if(gp_depth==GP_HISTORY){unsigned j;for(j=1;j<GP_HISTORY;j++){gp_history[j-1]=gp_history[j];gp_saved[j-1]=gp_saved[j];}--gp_depth;}gp_history[gp_depth]=gp_current;gp_saved[gp_depth++]=gp_sel;gp_current=gp_next;gp_sel=gp_top=0;
 fetch:gp_fetch_rc=gp_fetch();if(gp_sel>=gp_doc.count)gp_sel=gp_doc.count?gp_doc.count-1:0;if(gp_top>gp_sel)gp_top=gp_sel;gp_repaint();}
 gp_cursor(gp_page<<8,24U<<8);wr(1,"\r\n",2);return gp_fetch_rc;}
