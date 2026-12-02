/* Segmented conventional-memory store. Append only, then random reads.
 * Disk holds ONLY the suffix that could not fit in RAM. No EMS. */
#define WS_BYTES 4096U
#define WS_AUTO 0
#define WS_RAM 1
#define WS_DISK 2
typedef struct WSBlock {struct WSBlock FAR *next; unsigned used; unsigned char data[WS_BYTES];} WSBlock;
typedef WSBlock FAR *WSPtr;
#ifdef __WATCOMC__
typedef char WSFarCheck[(sizeof(WSPtr)==4&&sizeof(((WSPtr)0)->next)==4)?1:-1];
#endif
#ifndef WS_ALLOC
#define WS_ALLOC _fmalloc
#endif
typedef struct {WSPtr first,last,hint;unsigned long base,hbase,ramend,size;FILE *spill;int mode;} WS;
static unsigned long ws_ram,ws_peak,ws_disk,ws_read;
static void ws_free(WSPtr p){_ffree(p);ws_ram-=sizeof(WSBlock);}
static void ws_init(WS*s,int mode){memset(s,0,sizeof *s);s->mode=mode;}
static void ws_close(WS*s){WSPtr p;while(s->first){p=s->first->next;ws_free(s->first);s->first=p;}if(s->spill)fclose(s->spill);ws_init(s,s->mode);}
static int ws_append(WS*s,const char *data,unsigned n){unsigned k;WSPtr p;while(n){if(s->spill||s->mode==WS_DISK)goto spill;if(!s->last||s->last->used==WS_BYTES){p=(WSPtr)WS_ALLOC(sizeof(WSBlock));if(!p){if(s->mode==WS_RAM)return 0;goto spill;}p->next=0;p->used=0;if(s->last)s->last->next=p;else s->first=p;s->last=p;ws_ram+=sizeof(WSBlock);if(ws_ram>ws_peak)ws_peak=ws_ram;}
 k=WS_BYTES-s->last->used;if(k>n)k=n;_fmemcpy(s->last->data+s->last->used,FA(data),k);s->last->used+=k;s->ramend+=k;s->size+=k;data+=k;n-=k;continue;
 spill:if(!s->spill){s->spill=tmpfile();if(!s->spill)return 0;}if(fwrite(data,1,n,s->spill)!=n)return 0;s->size+=n;ws_disk+=n;return 1;}return 1;}
static int ws_finish(WS*s){return !s->spill||!fflush(s->spill);}
static int ws_get(WS*s,unsigned long pos,void *out,unsigned n){WSPtr p;unsigned long base;unsigned k;char*d=(char*)out;if(pos<s->base||pos>s->size||n>s->size-pos)return 0;while(n&&pos<s->ramend){p=s->hint&&pos>=s->hbase?s->hint:s->first;base=p==s->hint?s->hbase:s->base;while(p&&pos-base>=p->used){base+=p->used;p=p->next;}if(!p)return 0;s->hint=p;s->hbase=base;k=p->used-(unsigned)(pos-base);if(k>n)k=n;_fmemcpy(FA(d),p->data+(unsigned)(pos-base),k);d+=k;pos+=k;n-=k;}if(n){if(!s->spill||fseek(s->spill,(long)(pos-s->ramend),SEEK_SET)||fread(d,1,n,s->spill)!=n)return 0;ws_read+=n;}return 1;}
/* The raw HTML is consumed sequentially. Return each finished memory block
 * to the heap before allocating display rows/URLs for the next block. */
static void ws_discard(WS*s,unsigned long pos){WSPtr p;while(s->first&&pos-s->base>=s->first->used){p=s->first;s->base+=p->used;s->first=p->next;if(s->hint==p)s->hint=0;if(s->last==p)s->last=0;ws_free(p);}}
