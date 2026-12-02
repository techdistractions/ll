/* DOS 2+ paragraph allocations. No CRT heap or fixed roster/tab/history quota.
 * Each object is below 64K; far links allow the conventional memory pool to
 * exceed DGROUP. DOS returns all blocks on process exit; we also free on close. */
#ifdef LLCHAT_HOST_TEST
#define CFAR
static long chat_alloc_budget=-1; /* host-only fault injection */
static void *chat_rawalloc(unsigned n){if(chat_alloc_budget==0)return 0;if(chat_alloc_budget>0)--chat_alloc_budget;return malloc(n);}
static void chat_free(void*p){free(p);}
#else
#define CFAR __far
static u16 chat_allocseg(unsigned),chat_freeseg(u16);
#pragma aux chat_allocseg="mov ah,48h" "int 21h" "jnc short CA" "xor ax,ax" "CA:" parm [bx] value [ax] modify [ax bx];
#pragma aux chat_freeseg="push es" "mov es,ax" "mov ah,49h" "int 21h" "sbb ax,ax" "pop es" parm [ax] value [ax] modify [ax];
static void CFAR *chat_rawalloc(unsigned n){u16 seg=chat_allocseg((n+15U)/16U);return seg?(void CFAR *)((u32)seg<<16):0;}
static void chat_free(void CFAR *p){if(p)(void)chat_freeseg((u16)((u32)p>>16));}
#endif
#define CHAT_NAME IRC_MAX
#define CHAT_INPUT IRC_MAX
/* Explicit qualifiers on each pointer: small-model compiler defaults near. */
typedef struct ChatRowNode {struct ChatRowNode CFAR *prev;struct ChatRowNode CFAR *next;unsigned len;u16 cells[1];} ChatRow;
typedef struct ChatNick {struct ChatNick CFAR *next;char name[1];} ChatNick;
typedef struct ChatTab {struct ChatTab CFAR *next;ChatRow CFAR *first;ChatRow CFAR *last;ChatNick CFAR *names;unsigned count,visual,scroll,unread,nicks,nicktop,names_pending;char name[1];} ChatTab;
/* Status is allocated as an ordinary tab, except its tiny static storage.
 * Use a union to guarantee alignment and enough bytes for the inline name. */
static union {ChatTab align;char bytes[sizeof(ChatTab)+6];} status_mem;
static ChatTab CFAR *tab_root;
static unsigned tab_count,active,tab_first,dirty=1,memory_pressure;
static char targetname[CHAT_NAME+1];
static void fcopystr(char CFAR*d,const char CFAR*s,unsigned n){while(n&&*s){*d++=*s++;--n;}*d=0;}
static int feq(const char CFAR*a,const char CFAR*b){while(*a&&irc_fold((u8)*a)==irc_fold((u8)*b)){++a;++b;}return !*a&&!*b;}
static void tab_init(ChatTab CFAR*t,const char*s){t->next=0;t->first=t->last=0;t->names=0;t->count=t->visual=t->scroll=t->unread=t->nicks=t->nicktop=t->names_pending=0;fcopystr(t->name,s,CHAT_NAME);}
static void tabs_init(void){tab_root=(ChatTab CFAR *)&status_mem;tab_init(tab_root,"Status");tab_count=1;active=tab_first=0;memory_pressure=0;}
static ChatTab CFAR *tab_at(unsigned i){ChatTab CFAR*t=tab_root;while(t&&i){t=t->next;--i;}return t;}
static const char *tab_name(unsigned i){fcopystr(targetname,tab_at(i)->name,CHAT_NAME);return targetname;}
static unsigned rowlines(const ChatRow CFAR*r){return r->len?1+(r->len-1)/CHAT_COLS:1;}
static void drop_row(ChatTab CFAR*t){ChatRow CFAR*r=t->first;unsigned max;if(!r)return;t->first=r->next;if(t->first)t->first->prev=0;else t->last=0;--t->count;t->visual-=rowlines(r);max=t->visual>CHAT_VIEW?t->visual-CHAT_VIEW:0;if(t->scroll>max)t->scroll=max;chat_free(r);}
static int reclaim_row(void){ChatTab CFAR*t;ChatTab CFAR*best=0;unsigned most=0;for(t=tab_root;t;t=t->next)if(t->count>most){most=t->count;best=t;}if(!best)return 0;drop_row(best);memory_pressure=1;dirty=1;return 1;}
static void CFAR *chat_alloc(unsigned n){void CFAR*p=chat_rawalloc(n);if(!p&&list_reclaim())p=chat_rawalloc(n);while(!p&&reclaim_row())p=chat_rawalloc(n);if(!p){memory_pressure=1;dirty=1;}return p;}
static void clear_names(ChatTab CFAR*t){ChatNick CFAR*n=t->names;ChatNick CFAR*next;while(n){next=n->next;chat_free(n);n=next;}t->names=0;t->nicks=t->nicktop=t->names_pending=0;}
static void tab_clear(ChatTab CFAR*t){while(t->first)drop_row(t);clear_names(t);t->unread=0;}
static void choose(unsigned i){ChatTab CFAR*t=tab_at(i);if(t){active=i;t->unread=0;if(i<tab_first)tab_first=i;if(i-tab_first>=CHAT_TABS)tab_first=i-(CHAT_TABS-1);dirty=1;}}
static void tab_remove(unsigned i){ChatTab CFAR*p;ChatTab CFAR*t;if(!i||i>=tab_count)return;p=tab_at(i-1);t=p->next;p->next=t->next;tab_clear(t);chat_free(t);--tab_count;if(active==i)active=0;else if(active>i)--active;if(tab_first>=tab_count)tab_first=tab_count-1;choose(active);}
static void tabs_clear(void){while(tab_count>1)tab_remove(tab_count-1);tab_clear(tab_root);}
static int tabfind(const char*s){ChatTab CFAR*t=tab_root->next;unsigned i=1;while(t){if(feq(t->name,s))return (int)i;t=t->next;++i;}return -1;}
static int tabget(const char*s){int k=tabfind(s);ChatTab CFAR*t;ChatTab CFAR*last;if(k>=0)return k;if(!irc_atom(s,CHAT_NAME))return -1;t=(ChatTab CFAR*)chat_alloc(sizeof(ChatTab)+len(s));if(!t)return -1;tab_init(t,s);last=tab_at(tab_count-1);last->next=t;dirty=1;return (int)tab_count++;}
static const char CFAR *bare(const char CFAR*s){while(*s=='@'||*s=='+'||*s=='%'||*s=='&'||*s=='~')++s;return s;}
static ChatNick CFAR *nick_at(ChatTab CFAR*t,unsigned i){ChatNick CFAR*n=t->names;while(n&&i){n=n->next;--i;}return n;}
static int nickfind(ChatTab CFAR*t,const char*s){ChatNick CFAR*n=t->names;unsigned i=0;for(;n;n=n->next,++i)if(feq(bare(n->name),bare(s)))return (int)i;return -1;}
static void nickdel(ChatTab CFAR*t,const char*s){ChatNick CFAR*n=t->names;ChatNick CFAR*prev=0;while(n&&!feq(bare(n->name),bare(s))){prev=n;n=n->next;}if(!n)return;if(prev)prev->next=n->next;else t->names=n->next;chat_free(n);--t->nicks;if(t->nicktop>(t->nicks>CHAT_VIEW?t->nicks-CHAT_VIEW:0))t->nicktop=t->nicks>CHAT_VIEW?t->nicks-CHAT_VIEW:0;dirty=1;}
static void nickadd(ChatTab CFAR*t,const char*s){ChatNick CFAR*n;ChatNick CFAR*prev=0;ChatNick CFAR*old=t->names;unsigned size=len(s);if(!*bare(s)||size>IRC_MAX)return;while(old&&!feq(bare(old->name),bare(s))){prev=old;old=old->next;}if(old&&feq(old->name,s))return;n=(ChatNick CFAR*)chat_alloc(sizeof(ChatNick)+size);if(!n)return;fcopystr(n->name,s,size);if(old){n->next=old->next;if(prev)prev->next=n;else t->names=n;chat_free(old);}else{n->next=0;if(prev)prev->next=n;else t->names=n;++t->nicks;}dirty=1;}
static void names_add(ChatTab CFAR*t,char*s){char*p;while(*s){while(*s==' ')++s;if(!*s)break;p=s;while(*s&&*s!=' ')++s;if(*s)*s++=0;nickadd(t,p);}}
static ChatRow CFAR *newrow(ChatTab CFAR*t,const u16*cells,unsigned len){ChatRow CFAR*r;unsigned i,max,n;r=(ChatRow CFAR*)chat_alloc(sizeof(ChatRow)+(len?len-1:0)*sizeof(u16));if(!r)return 0;r->len=len;for(i=0;i<len;i++)r->cells[i]=cells[i];r->next=0;r->prev=t->last;if(t->last)t->last->next=r;else t->first=r;t->last=r;++t->count;n=rowlines(r);t->visual+=n;max=t->visual>CHAT_VIEW?t->visual-CHAT_VIEW:0;if(t->scroll){if(n>max-t->scroll)t->scroll=max;else t->scroll+=n;}return r;}
/* Width changes reflow original formatted messages, not truncated screen rows. */
static void reflow(void){ChatTab CFAR*t;ChatRow CFAR*r;unsigned max;for(t=tab_root;t;t=t->next){t->visual=0;for(r=t->first;r;r=r->next)t->visual+=rowlines(r);max=t->visual>CHAT_VIEW?t->visual-CHAT_VIEW:0;if(t->scroll>max)t->scroll=max;max=t->nicks>CHAT_VIEW?t->nicks-CHAT_VIEW:0;if(t->nicktop>max)t->nicktop=max;}choose(active);dirty=1;}
