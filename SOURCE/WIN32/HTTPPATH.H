/* Strict bootstrap HTTP request parser. No decoding, paths, queries or writes. */
static int http83(const char *s) {
 unsigned a=0,b=0; int dot=0; char base[9],c;
 while(*s){c=*s++;if(c>='a'&&c<='z')c-=32;
  if(c=='.'){if(dot||!a)return 0;dot=1;continue;}
  if(!((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return 0;
  if(dot){if(++b>3)return 0;}else{if(a==8)return 0;base[a++]=c;}}
 if(!a||(dot&&!b))return 0;base[a]=0;
 if(a==3&&((base[0]=='C'&&base[1]=='O'&&base[2]=='N')||(base[0]=='P'&&base[1]=='R'&&base[2]=='N')||(base[0]=='A'&&base[1]=='U'&&base[2]=='X')||(base[0]=='N'&&base[1]=='U'&&base[2]=='L')))return 0;
 if(a==4&&base[3]>='0'&&base[3]<='9'&&((base[0]=='C'&&base[1]=='O'&&base[2]=='M')||(base[0]=='L'&&base[1]=='P'&&base[2]=='T')))return 0;
 /* Prevent accidental publication of the shared configuration / logs. */
 if(a==2&&base[0]=='L'&&base[1]=='L')return 0;
 return 1;
}
static int http_get83(const char*s,int allow_ini){
 const char *ini="LL.INI";unsigned i;char c;
 if(http83(s))return 1;if(!allow_ini)return 0;
 for(i=0;ini[i];i++){c=s[i];if(c>='a'&&c<='z')c-=32;if(c!=ini[i])return 0;}
 return s[i]==0;
}
static int http_request_mode(const char *p,unsigned n,char *leaf,int allow_ini){
 unsigned i=5,j=0;const char *v=" HTTP/1.";unsigned k;
 if(n<16||p[0]!='G'||p[1]!='E'||p[2]!='T'||p[3]!=' '||p[4]!='/')return 0;
 while(i<n&&p[i]!=' '){if(j==12||p[i]<33||p[i]>126)return 0;leaf[j++]=p[i++];}leaf[j]=0;
 if(!http_get83(leaf,allow_ini)||i+11>n)return 0;
 for(k=0;v[k];k++)if(p[i++]!=v[k])return 0;
 if((p[i]!='0'&&p[i]!='1')||p[i+1]!='\r'||p[i+2]!='\n')return 0;
 return 1;
}

static int http_request(const char*p,unsigned n,char*leaf){return http_request_mode(p,n,leaf,0);}
