/* Absolute LOCAL paths only. Never accept an absolute path from a peer.
 * Preserve drive/share roots, and keep relative wire paths separate. */
#ifndef LLLOCAL_H
#define LLLOCAL_H
static int ll_abscomponent(const char *p,unsigned n){
 unsigned i;char c;
 if(!n||p[n-1]=='.'||p[n-1]==' ')return 0;
 for(i=0;i<n;i++){c=p[i];if((unsigned char)c<32||c=='/'||c=='\\'||c==':'||c=='*'||c=='?'||c=='"'||c=='<'||c=='>'||c=='|')return 0;}
 return 1;
}
/* The parent operation cannot climb above a drive or UNC share root. */
static unsigned ll_absfloor(const char *p,unsigned n){
 unsigned i,j;
 if(n<3)return 0;
 if(((p[0]>='A'&&p[0]<='Z')||(p[0]>='a'&&p[0]<='z'))&&p[1]==':'&&p[2]=='\\')return 3;
 if(p[0]!='\\'||p[1]!='\\')return 0;
 i=2;while(i<n&&p[i]!='\\')++i;
 if(i==n||!ll_abscomponent(p+2,i-2))return 0;
 j=++i;while(i<n&&p[i]!='\\')++i;
 return ll_abscomponent(p+j,i-j)?i:0;
}
static int ll_absvalid(const char *p,unsigned cap){
 unsigned n=slen(p),i,j,f;
 if(n>=cap||!(f=ll_absfloor(p,n)))return 0;
 if(n==f)return 1;
 i=f;if(p[f-1]!='\\')++i;
 if(i>=n)return 0;
 while(i<n){j=i;while(i<n&&p[i]!='\\')++i;
 if(!ll_abscomponent(p+j,i-j))return 0;
 if(i<n&&++i==n)return 0;
 }return 1;
}
static int ll_absjoin(char *out,const char *base,const char *rel,unsigned cap){
 unsigned n=slen(base),m=slen(rel),sep;
 if(!ll_absvalid(base,cap)||!relvalid(rel))return 0;
 sep=m&&base[n-1]!='\\';if(n+m+sep>=cap)return 0;
 if(out!=base)textcopy(out,base);
 if(sep)out[n++]='\\';
 if(m)textcopy(out+n,rel);else out[n]=0;
 return 1;
}
static int ll_absdescend(char *p,const char *name,unsigned cap){
 unsigned n=slen(p),f;if(!ll_absvalid(p,cap))return 0;
 if(same(name,"."))return 1;
 if(same(name,"..")){f=ll_absfloor(p,n);if(n==f)return 1;while(n>f&&p[n-1]!='\\')--n;if(n>f)--n;p[n]=0;return 1;}
 if(!valid(name))return 0;
 return ll_absjoin(p,p,name,cap);
}
#endif
