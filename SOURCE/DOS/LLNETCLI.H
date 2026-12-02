/* LLDNET command selector. No DOS or transport dependencies. */
#ifndef LLNET_CLI_H
#define LLNET_CLI_H
#include "LLDCLI.H"
#define LLNET_HELP 0
#define LLNET_BAD 1
#define LLNET_TIME 2
#define LLNET_NIC 3
#define LLNET_DIAG 4
#define LLNET_DIRECT 5
#define LLNET_FINGER 6
#define LLNET_WHOIS 7
#define LLNET_TFTP 8
static int llnet_diag_valid(unsigned n,char**v){const char *verb;if(!n)return 1;verb=lld_verb(v[0]);if(lld_equal(verb,"PROBE"))return n==1||(n==2&&lld_equal(v[1],"/SAVE"));if(lld_equal(verb,"INFO")||lld_equal(verb,"WIFI")||lld_equal(verb,"MAC")||lld_equal(verb,"LOOP"))return n==1;if(lld_equal(verb,"ARP")||lld_equal(verb,"PING")||lld_equal(verb,"SPEED"))return n==2;if(lld_equal(verb,"TCP"))return n==3;if(lld_equal(verb,"GET"))return n==2||n==3;return 0;}
static int llnet_select(unsigned n,char**v,int extra){const char *verb;if(extra)return LLNET_BAD;if(!n)return LLNET_HELP;verb=lld_verb(v[0]);if(lld_equal(verb,"?")||lld_equal(verb,"HELP"))return n==1?LLNET_HELP:LLNET_BAD;if(lld_equal(verb,"TIME")||lld_equal(verb,"NTP"))return n==1||(n==2&&(lld_equal(v[1],"/CHECK")||lld_equal(v[1],"/SET")))?LLNET_TIME:LLNET_BAD;if(lld_equal(verb,"NIC"))return n==1?LLNET_NIC:LLNET_BAD;if(lld_equal(verb,"FINGER"))return n==2||n==3?LLNET_FINGER:LLNET_BAD;if(lld_equal(verb,"WHOIS"))return n>=2&&n<=4?LLNET_WHOIS:LLNET_BAD;if(lld_equal(verb,"TFTP"))return n>=4&&n<=6&&(lld_equal(v[1],"GET")||lld_equal(v[1],"PUT"))?LLNET_TFTP:LLNET_BAD;if(lld_equal(verb,"DIAG"))return llnet_diag_valid(n-1,v+1)?LLNET_DIAG:LLNET_BAD;return llnet_diag_valid(n,v)?LLNET_DIRECT:LLNET_BAD;}
#endif
