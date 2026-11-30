/* Pure command selector: no network, UI or DOS calls. */
#define LLD_SHELL 0
#define LLD_GET 1
#define LLD_PUT 2
#define LLD_TIME 3
#define LLD_NIC 4
#define LLD_DIAG 5
#define LLD_TERM 6
#define LLD_HELP 7
#define LLD_BAD 8
static int lld_equal(const char*a,const char*b){char x,y;do{x=*a++;y=*b++;if(x>='a'&&x<='z')x-=32;if(y>='a'&&y<='z')y-=32;if(x!=y)return 0;}while(x);return 1;}
static int lld_select(unsigned n,char**v,int extra){if(extra)return LLD_BAD;if(!n)return LLD_SHELL;if(lld_equal(v[0],"SHELL"))return n==1?LLD_SHELL:LLD_BAD;if(lld_equal(v[0],"/?")||lld_equal(v[0],"HELP"))return n==1?LLD_HELP:LLD_BAD;if(lld_equal(v[0],"GET"))return n==3||n==4?LLD_GET:LLD_BAD;if(lld_equal(v[0],"PUT"))return n==3?LLD_PUT:LLD_BAD;if(lld_equal(v[0],"TIME"))return n<=2?LLD_TIME:LLD_BAD;if(lld_equal(v[0],"NIC"))return n==1?LLD_NIC:LLD_BAD;if(lld_equal(v[0],"DIAG")){if(n==1)return LLD_DIAG;if(lld_equal(v[1],"PROBE"))return n==2||(n==3&&lld_equal(v[2],"/SAVE"))?LLD_DIAG:LLD_BAD;if(lld_equal(v[1],"INFO")||lld_equal(v[1],"WIFI")||lld_equal(v[1],"MAC")||lld_equal(v[1],"LOOP"))return n==2?LLD_DIAG:LLD_BAD;if(lld_equal(v[1],"ARP")||lld_equal(v[1],"PING")||lld_equal(v[1],"SPEED"))return n==3?LLD_DIAG:LLD_BAD;if(lld_equal(v[1],"TCP"))return n==2||n==4?LLD_DIAG:LLD_BAD;if(lld_equal(v[1],"GET"))return n==3||n==4?LLD_DIAG:LLD_BAD;return LLD_BAD;}if(lld_equal(v[0],"TERM"))return n<=3?LLD_TERM:LLD_BAD;return LLD_BAD;}
