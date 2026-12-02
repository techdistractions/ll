/* LLDTEL W14: compact Gopher document/menu cache; no OS dependencies.
 * Fixed byte budget, not a fixed channel/entry count. Offset table bounds
 * are explicit; incomplete documents stay navigable and report truncation. */
#ifndef LL_GOPHER_H
#define LL_GOPHER_H
#define GP_BYTES 16384U
#define GP_ROWS 768U
#define GP_LINE 768U
#define GP_WIDTH 78U
#define GP_SELECTOR 253U
#define GP_HISTORY 8U
typedef struct {char host[254],selector[254];unsigned port;char type;} GpTarget;
typedef struct {char *label,*selector,*host;unsigned port;char type;} GpItem;
typedef struct {
 char data[GP_BYTES],line[GP_LINE];unsigned offsets[GP_ROWS];
 unsigned used,count,n;unsigned char over,done,truncated,text;
} GpDoc;
static unsigned gp_len(const char*s){unsigned n=0;while(*s++)++n;return n;}
static void gp_copy(char*d,const char*s){while((*d++=*s++)!=0);}
static int gp_host(const char*s){unsigned n=0;char c;while((c=*s++)!=0){if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='-')||++n>253)return 0;}return n!=0;}
static int gp_selector(const char*s){unsigned n=0;unsigned char c;while((c=(unsigned char)*s++)!=0){if(c<32||c>126||++n>GP_SELECTOR)return 0;}return 1;}
/* Parse standard type/label TAB selector TAB host TAB port; tolerate
 * optional Gopher+ fields, but never interpret them as commands. */
static int gp_item(char*s,GpItem*i){char*p,*q;unsigned n=0,d;
 i->type=*s;if(!*s)return 0;i->label=++s;
 p=s;while(*p&&*p!='\t')p++;if(!*p)return 0;*p++=0;i->selector=p;
 while(*p&&*p!='\t')p++;if(!*p)return 0;*p++=0;i->host=p;
 while(*p&&*p!='\t')p++;if(!*p)return 0;*p++=0;q=p;
 while(*p&&*p!='\t'){if(*p<'0'||*p>'9')return 0;d=(unsigned)(*p++-'0');if(n>6553U||(n==6553U&&d>5))return 0;n=n*10U+d;}
 if(p==q||(!n&&i->type!='i'&&i->type!='3'))return 0;i->port=n;return 1;
}
/* Read without mutating cached rows, even after repeated repaint. */
static int gp_decode(const char*s,char*scratch,GpItem*i){gp_copy(scratch,s);return gp_item(scratch,i);}
static int gp_followable(const GpItem*i){return (i->type=='0'||i->type=='1'||i->type=='7'||i->type=='9'||i->type=='5')&&gp_host(i->host)&&gp_selector(i->selector);}
static int gp_target(GpTarget*t,const GpItem*i,const char*query){unsigned n,j;if(!gp_followable(i))return 0;n=gp_len(i->selector);if(i->type=='7'){if(!query||!*query||!gp_selector(query))return 0;j=gp_len(query);if(n+1U+j>GP_SELECTOR)return 0;}gp_copy(t->host,i->host);gp_copy(t->selector,i->selector);if(i->type=='7'){t->selector[n++]='\t';gp_copy(t->selector+n,query);}t->port=i->port;t->type=i->type=='7'?'1':i->type;return 1;}
static void gp_reset(GpDoc*d,int text){d->used=d->count=d->n=0;d->over=d->done=d->truncated=0;d->text=(unsigned char)text;}
static int gp_store(GpDoc*d,const char*s,unsigned n){unsigned j;if(d->count>=GP_ROWS||n+1U>GP_BYTES-d->used){d->truncated=1;return 0;}d->offsets[d->count++]=d->used;for(j=0;j<n;j++)d->data[d->used++]=s[j];d->data[d->used++]=0;return 1;}
static const char*gp_row(const GpDoc*d,unsigned i){return i<d->count?d->data+d->offsets[i]:"";}
static void gp_finishline(GpDoc*d){unsigned n=d->n,k=0,j;char *s=d->line;GpItem item;char tmp[GP_LINE];
 if(d->over){d->truncated=1;goto next;}
 if(n&&s[n-1]=='\r')--n;s[n]=0;
 if(n==1&&s[0]=='.'){d->done=1;goto next;}
 if(n>=2&&s[0]=='.'&&s[1]=='.'){s++;n--;}
 if(d->text){for(j=0;j<n;j++){unsigned char c=(unsigned char)s[j];if(c<32||c==127)s[j]=' ';}if(!n)gp_store(d,"",0);while(k<n){j=n-k;if(j>GP_WIDTH)j=GP_WIDTH;if(!gp_store(d,s+k,j))break;k+=j;}}
 else if(n){/* Reject embedded controls (tabs are separators). */
  for(j=0;j<n;j++){unsigned char c=(unsigned char)s[j];if((c<32&&c!='\t')||c==127)goto next;}
  if(gp_decode(s,tmp,&item))gp_store(d,s,n);else d->truncated=1;
 }
 next:d->n=0;d->over=0;
}
static void gp_feed(GpDoc*d,unsigned char c){if(d->done)return;if(c=='\n'){gp_finishline(d);return;}if(d->n>=GP_LINE-1){d->over=1;return;}d->line[d->n++]=(char)c;}
#endif
