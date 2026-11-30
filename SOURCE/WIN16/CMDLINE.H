/* In-place tokenisation of the bounded Win16 command tail. Quotes supported. */
static int cmd_split(char *s,char **av,unsigned cap){unsigned n=0;char *d=s;int q;while(*s){while(*s==' '||*s=='\t')s++;if(!*s)break;if(n==cap)return -1;av[n++]=d;q=0;while(*s){if(*s=='"'){q=!q;s++;continue;}if(!q&&(*s==' '||*s=='\t'))break;*d++=*s++;}if(q)return -1;while(*s==' '||*s=='\t')s++;*d++=0;}return (int)n;}
