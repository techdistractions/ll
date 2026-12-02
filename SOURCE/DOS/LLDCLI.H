/* DOS shell selector. Accept old bare verbs as well as /COMMAND. */
#ifndef LLD_CLI_H
#define LLD_CLI_H
#define LLD_SHELL 0
#define LLD_GET 1
#define LLD_PUT 2
#define LLD_HELP 7
#define LLD_BAD 8
static int lld_equal(const char*a,const char*b){char x,y;do{x=*a++;y=*b++;if(x>='a'&&x<='z')x-=32;if(y>='a'&&y<='z')y-=32;if(x!=y)return 0;}while(x);return 1;}
static const char *lld_verb(const char*s){return *s=='/'?s+1:s;}
static int lld_select(unsigned n,char**v,int extra){const char *verb;if(extra)return LLD_BAD;if(!n)return LLD_SHELL;verb=lld_verb(v[0]);if(lld_equal(verb,"SHELL"))return n==1?LLD_SHELL:LLD_BAD;if(lld_equal(verb,"?")||lld_equal(verb,"HELP"))return n==1?LLD_HELP:LLD_BAD;if(lld_equal(verb,"GET"))return n==3||n==4?LLD_GET:LLD_BAD;if(lld_equal(verb,"PUT"))return n==3?LLD_PUT:LLD_BAD;return LLD_BAD;}
#endif
