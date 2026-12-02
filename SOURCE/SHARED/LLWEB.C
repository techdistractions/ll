#include "LLWEB.H"
#include <string.h>
#include <ctype.h>
/* ASCII HTML syntax: avoid CRT locale/ctype calls in inner parser loops. */
#define LLLOW(c) ((c)>='A'&&(c)<='Z'?(c)+32:(c))
#define LLSPACE(c) ((c)==32||((c)>=9&&(c)<=13))
#define TAGMAX 768
static int eq(const char*a,const char*b){while(*a&&*b){if(LLLOW((unsigned char)*a)!=LLLOW((unsigned char)*b))return 0;else{a++;b++;}}return *a==*b;}
static int starts(const char*a,const char*b){while(*b){if(!*a||LLLOW((unsigned char)*a)!=LLLOW((unsigned char)*b))return 0;else{a++;b++;}}return 1;}
/* Buffer one word; never split normal words at the viewport boundary.
 * A token longer than LW_COLS is emitted in bounded chunks. */
typedef struct {LWRow r; char word[LW_COLS]; LWSpan ws[LW_COLS]; unsigned n,wn; unsigned char style,spstyle; unsigned long id,spid; int space,gap,seen,blank; LWEmit emit; LWLink link; void *ctx;} Parser;
LWSpan lw_at(const LWRow*r,unsigned col){LWSpan v;unsigned i;v.start=0;v.style=r->style;v.link=r->link;for(i=0;i<r->count&&r->spans[i].start<=col;i++)v=r->spans[i];return v;}
static int blankrow(Parser *p){LWRow r;memset(&r,0,sizeof r);if(!p->emit(p->ctx,&r))return 0;p->blank=1;return 1;}
static int rowout(Parser *p,int force){if(p->n){if(p->gap&&p->seen&&!p->blank&&!blankrow(p))return 0;p->gap=0;p->r.text[p->n]=0;if(!p->emit(p->ctx,&p->r))return 0;p->seen=1;p->blank=0;}else if(force&&p->seen&&!p->blank){if(!blankrow(p))return 0;p->gap=0;}p->n=0;p->space=0;p->r.count=0;p->r.style=0;p->r.link=0;return 1;}
static void cell(Parser*p,char c,unsigned char style,unsigned long id){LWSpan *v;if(!p->n){p->r.style=style;p->r.link=id;}if(!p->r.count||p->r.spans[p->r.count-1].style!=style||p->r.spans[p->r.count-1].link!=id){v=&p->r.spans[p->r.count++];v->start=(unsigned char)p->n;v->style=style;v->link=id;}p->r.text[p->n++]=c;}
static int wordout(Parser *p){unsigned gap,i;if(!p->wn)return 1;gap=p->n&&p->space?1:0;if(p->n+gap+p->wn>LW_COLS){if(!rowout(p,0))return 0;gap=0;}if(gap)cell(p,' ',p->spstyle,p->spid);for(i=0;i<p->wn;i++)cell(p,p->word[i],p->ws[i].style,p->ws[i].link);p->wn=0;p->space=0;return 1;}
static int flush(Parser *p,int force){return wordout(p)&&rowout(p,force);}
static int paragraph(Parser*p){if(!flush(p,0))return 0;p->gap=1;return 1;}
static int put(Parser*p,int c){if(c<=32){if(!wordout(p))return 0;if(p->n&&!p->space){p->space=1;p->spstyle=p->style;p->spid=p->id;}return 1;}if(p->wn==LW_COLS){if(!wordout(p)||!rowout(p,0))return 0;}p->ws[p->wn].style=p->style;p->ws[p->wn].link=p->id;p->word[p->wn++]=(char)(c>=32&&c<127?c:'?');return 1;}
static int attr(const char*t,const char*want,char*out,unsigned cap){const char*s=t,*a,*v;unsigned n,k;int q;while(*s&&!LLSPACE((unsigned char)*s))s++;while(*s){while(LLSPACE((unsigned char)*s))s++;a=s;while(*s&&!LLSPACE((unsigned char)*s)&&*s!='=')s++;n=(unsigned)(s-a);while(LLSPACE((unsigned char)*s))s++;if(*s!='='){if(!n&&*s)s++;continue;}s++;while(LLSPACE((unsigned char)*s))s++;q=0;if(*s=='\''||*s=='"')q=*s++;v=s;while(*s&&(q?*s!=q:!LLSPACE((unsigned char)*s)))s++;k=(unsigned)(s-v);if(q&&*s)s++;if(n==strlen(want)&&starts(a,want)&&k<cap){memcpy(out,v,k);out[k]=0;return 1;}}return 0;}
static int entity(const char*s){if(eq(s,"amp"))return '&';if(eq(s,"lt"))return '<';if(eq(s,"gt"))return '>';if(eq(s,"quot"))return '"';if(eq(s,"apos")||eq(s,"#39"))return '\'';if(eq(s,"nbsp")||eq(s,"#160")||eq(s,"#xa0")||eq(s,"#32")||eq(s,"#x20"))return ' ';return '?';}
static void attrdecode(char *s){char *r=s,*w=s,*end;char e[20];unsigned n;int c;while(*r){if(*r=='&'&&(end=strchr(r+1,';'))!=0&&(n=(unsigned)(end-r-1))<sizeof e){memcpy(e,r+1,n);e[n]=0;c=entity(e);if(c!='?'){*w++=(char)c;r=end+1;continue;}}*w++=*r++;}*w=0;}
static int formrow(Parser *p,const char *label,unsigned long id){unsigned i;if(!flush(p,0))return 0;p->style=LW_LINK|LW_FORM;p->id=id;for(i=0;label[i];i++)if(!put(p,label[i]))return 0;if(!flush(p,0))return 0;p->style=0;p->id=0;return 1;}
/* Local fast path avoids a second function call per HTML byte. */
#define SOURCEBYTE() (push>=0?(byteval=push,push=-1,byteval):((byteval=read(src))<EOF?(err=1,EOF):byteval))
int lw_parse_from(LWReadByte read,void*src,LWEmit emit,LWLink link,void*ctx){Parser p;char tag[TAGMAX],name[24],url[LW_URL],ent[20],action[LW_URL],field[64],type[24];unsigned n,k;int c,q,closing,skip=0,over,form=0;unsigned long formid=0;int push=-1,err=0,byteval;memset(&p,0,sizeof p);p.emit=emit;p.link=link;p.ctx=ctx;while((c=SOURCEBYTE())!=EOF){if(c=='<'){n=0;q=0;over=0;while((c=SOURCEBYTE())!=EOF){if(!q&&c=='>')break;if(n<sizeof(tag)-1)tag[n++]=(char)c;else over=1;if(q){if(c==q)q=0;}else if(c=='\''||c=='"')q=c;/* consume complete HTML comment */if(n==3&&!memcmp(tag,"!--",3)){int a=0,b=0;while((c=SOURCEBYTE())!=EOF){if(a=='-'&&b=='-'&&c=='>')break;a=b;b=c;}n=0;break;}}if(c==EOF)break;tag[n]=0;if(over||!n)continue;k=0;closing=tag[0]=='/';n=closing?1:0;while(tag[n]&&!LLSPACE((unsigned char)tag[n])&&tag[n]!='/'&&k<sizeof(name)-1){name[k++]=(char)LLLOW((unsigned char)tag[n]);n++;}name[k]=0;
if(!strcmp(name,"script")||!strcmp(name,"style")||!strcmp(name,"head")){int bit=!strcmp(name,"script")?1:!strcmp(name,"style")?2:4;if(closing)skip&=~bit;else skip|=bit;continue;}if(skip)continue;
if(!strcmp(name,"form")){if(!flush(&p,0))return 0;form=0;formid=0;if(!closing){action[0]=0;if(attr(tag,"action",action,sizeof action))attrdecode(action);form=!attr(tag,"method",type,sizeof type)||eq(type,"get");}continue;}
if(form&&!closing&&!strcmp(name,"input")){if(!attr(tag,"type",type,sizeof type))strcpy(type,"text");if((eq(type,"text")||eq(type,"search"))&&!formid&&attr(tag,"name",field,sizeof field)){attrdecode(field);if(strlen(action)+strlen(field)+2<=sizeof url&&!strchr(action,'\n')&&!strchr(field,'\n')&&*field){strcpy(url,action);strcat(url,"\n");strcat(url,field);formid=link(ctx,url);if(formid&&!formrow(&p,"[ Enter search / text... ]",formid))return 0;}}else if(eq(type,"submit")&&formid){if(!formrow(&p,"[ Submit ]",formid))return 0;}continue;}
if(form&&!closing&&!strcmp(name,"button")&&formid){if(!attr(tag,"type",type,sizeof type)||eq(type,"submit")){if(!formrow(&p,"[ Submit ]",formid))return 0;}continue;}
if(!strcmp(name,"a")){p.id=0;p.style&=~LW_LINK;if(!closing&&attr(tag,"href",url,sizeof url)){attrdecode(url);p.id=link(ctx,url);if(p.id)p.style|=LW_LINK;}continue;}
if(name[0]=='h'&&name[1]>='1'&&name[1]<='6'&&!name[2]){if(!paragraph(&p))return 0;if(closing)p.style&=~(LW_BOLD|LW_HEADING);else p.style|=LW_BOLD|LW_HEADING;continue;}
if(!strcmp(name,"b")||!strcmp(name,"strong")){if(closing){if(!(p.style&LW_HEADING))p.style&=~LW_BOLD;}else p.style|=LW_BOLD;continue;}
if(!strcmp(name,"i")||!strcmp(name,"em")){if(closing)p.style&=~LW_ITALIC;else p.style|=LW_ITALIC;continue;}
if(!strcmp(name,"p")||!strcmp(name,"div")||!strcmp(name,"blockquote")||!strcmp(name,"section")||!strcmp(name,"article")||!strcmp(name,"ul")||!strcmp(name,"ol")||!strcmp(name,"hr")){if(!paragraph(&p))return 0;continue;}
if(!strcmp(name,"br")||!strcmp(name,"tr")||!strcmp(name,"li")){if(!flush(&p,!strcmp(name,"br")&&!p.n&&!p.wn))return 0;if(!closing&&!strcmp(name,"li")){if(!put(&p,'*')||!put(&p,' '))return 0;}continue;}if(!strcmp(name,"td")||!strcmp(name,"th")){if(!put(&p,' '))return 0;}continue;}
if(skip)continue;if(c=='&'){n=0;while((c=SOURCEBYTE())!=EOF&&c!=';'&&n<sizeof(ent)-1){if(c=='<'||c=='&'||LLSPACE((unsigned char)c)){push=c;break;}ent[n++]=(char)c;}ent[n]=0;if(c==';')c=entity(ent);else{if(c!=EOF&&n==sizeof(ent)-1)push=c;if(!put(&p,'&'))return 0;for(k=0;k<n;k++)if(!put(&p,ent[k]))return 0;continue;}}if(!put(&p,c))return 0;}return !err&&flush(&p,0);}
static int filebyte(void *ctx){FILE*f=(FILE*)ctx;int c=fgetc(f);return c==EOF&&ferror(f)?-2:c;}
int lw_parse(FILE*f,LWEmit emit,LWLink link,void*ctx){return lw_parse_from(filebyte,f,emit,link,ctx);}
/* HTTP/local relative references. Normalize only URL path, not query. */
int lw_resolve(const char*base,const char*ref,char*out,unsigned cap){char tmp[LW_URL],*p,*slash,*path,*r,*w;const char *authority,*end;unsigned n,i,root;int network;
if(!*ref||*ref=='#'||cap<2)return 0;for(i=0;ref[i];i++)if((unsigned char)ref[i]<=32||(unsigned char)ref[i]>=127||ref[i]=='\\')return 0;
/* A colon is a scheme delimiter only before the first slash, ? or #. */
i=(unsigned)strcspn(ref,"/:?#");if(ref[i]==':'&&!starts(ref,"http://")&&!starts(ref,"https://"))return 0;
network=starts(base,"http://")||starts(base,"https://");
if(starts(ref,"http://")||starts(ref,"https://")){if(strlen(ref)>=sizeof tmp)return 0;strcpy(tmp,ref);}
else if(network){authority=strstr(base,"://")+3;root=(unsigned)(authority-base)+strcspn(authority,"/?#");end=base+strcspn(base,"?#");
if(ref[0]=='/'&&ref[1]=='/')n=(unsigned)(authority-base)-2;else if(ref[0]=='?')n=(unsigned)(end-base);else if(ref[0]=='/')n=root;else{i=(unsigned)(end-base);while(i>root&&base[i-1]!='/')i--;n=i;}
if(n+strlen(ref)+2>sizeof tmp)return 0;memcpy(tmp,base,n);tmp[n]=0;if(ref[0]!='/'&&ref[0]!='?'&&n&&tmp[n-1]!='/')strcat(tmp,"/");strcat(tmp,ref);}
else{if(ref[0]=='/')return 0;n=(unsigned)strlen(base);while(n&&base[n-1]!='\\'&&base[n-1]!='/')n--;if(n+strlen(ref)>=sizeof tmp)return 0;memcpy(tmp,base,n);strcpy(tmp+n,ref);}
p=strchr(tmp,'#');if(p)*p=0;
if(starts(tmp,"http://")||starts(tmp,"https://")){path=strstr(tmp,"://")+3;path+=strcspn(path,"/?");if(*path=='/'){p=strchr(path,'?');if(p)*p=0;r=path+1;w=path+1;while(*r){slash=strchr(r,'/');n=slash?(unsigned)(slash-r):(unsigned)strlen(r);if(n==1&&r[0]=='.'){}else if(n==2&&r[0]=='.'&&r[1]=='.'){if(w>path+1){w--;while(w>path+1&&w[-1]!='/')w--;}}else{memmove(w,r,n);w+=n;if(slash)*w++='/';}if(!slash)break;r=slash+1;}if(p){*p='?';memmove(w,p,strlen(p)+1);}else *w=0;}}
if(strlen(tmp)>=cap)return 0;strcpy(out,tmp);return 1;}
/* application/x-www-form-urlencoded, one text field; GET replaces query. */
static int encode(const char *s,char *out,unsigned cap,unsigned *n){static const char hex[]="0123456789ABCDEF";unsigned c;while(*s){c=(unsigned char)*s++;if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c=='*'||c==' '){if(*n+1>=cap)return 0;out[(*n)++]=(char)(c==' '?'+':c);}else{if(*n+3>=cap)return 0;out[(*n)++]='%';out[(*n)++]=hex[c>>4];out[(*n)++]=hex[c&15];}}out[*n]=0;return 1;}
int lw_form_url(const char *base,const char *action,const char *field,const char *value,char *out,unsigned cap){char target[LW_URL];unsigned n;if(!*field||cap<3)return 0;if(!*action||*action=='#'){if(strlen(base)>=sizeof target)return 0;strcpy(target,base);}else if(!lw_resolve(base,action,target,sizeof target))return 0;if(!starts(target,"http://"))return 0;n=(unsigned)strcspn(target,"?#");if(n+2>=cap)return 0;memcpy(out,target,n);out[n++]='?';out[n]=0;if(!encode(field,out,cap,&n)||n+1>=cap)return 0;out[n++]='=';out[n]=0;return encode(value,out,cap,&n);}
