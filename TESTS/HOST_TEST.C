#include <assert.h>
#include <stdio.h>
typedef unsigned short u16;
static void rs_space(char**p){while(**p==' '||**p=='\t')++*p;}
static int rs_field(char**p,u16*out){u16 n=0,d;rs_space(p);if(**p<'0'||**p>'9')return 0;while(**p>='0'&&**p<='9'){d=**p-'0';if(n>6553U||(n==6553U&&d>5U))return 0;n=n*10+d;++*p;}*out=n;return 1;}
#include "../DOCS/RS_EOF_INSERT.TXT"
#include "../SOURCE/DOS/LLNETCLI.H"
#define CHECK(fn,expected,...) do {char *v[]={__VA_ARGS__};assert(fn(sizeof(v)/sizeof(v[0]),v,0)==expected);++cases;}while(0)
int main(void){int cases=0;
 assert(rs_close_notice("NO CARRIER 12",12));assert(rs_close_notice("NO CARRIER 65535",65535));
 assert(!rs_close_notice("NO CARRIER 13",12));assert(!rs_close_notice("NO CARRIER",12));assert(!rs_close_notice("NO CARRIER 12 extra",12));assert(!rs_close_notice("NO CARRIER 65536",65535));assert(!rs_close_notice("[ 0 0 0 ]",12));assert(!rs_close_notice("NO CARRIER 0",0));
 assert(lld_select(0,0,0)==LLD_SHELL);assert(llnet_select(0,0,0)==LLNET_HELP);assert(llnet_select(0,0,1)==LLNET_BAD);cases+=3;
 CHECK(lld_select,LLD_SHELL,"/shell");CHECK(lld_select,LLD_GET,"GET","http://h/f","f");CHECK(lld_select,LLD_GET,"/GET","http://h/f","f","/CRC32=12345678");CHECK(lld_select,LLD_PUT,"/PUT","f","http://h/f");CHECK(lld_select,LLD_BAD,"/WHOIS","example.com");CHECK(lld_select,LLD_BAD,"/PING","host");CHECK(lld_select,LLD_BAD,"TIME");CHECK(lld_select,LLD_BAD,"TERM");CHECK(lld_select,LLD_HELP,"/?");
 CHECK(llnet_select,LLNET_FINGER,"/finger","test@host","7979");CHECK(llnet_select,LLNET_BAD,"/finger");CHECK(llnet_select,LLNET_WHOIS,"/WHOIS","example.com","host","7979");CHECK(llnet_select,LLNET_DIRECT,"/PING","host");CHECK(llnet_select,LLNET_DIAG,"/DIAG","PING","host");CHECK(llnet_select,LLNET_DIAG,"/DIAG","/PING","host");CHECK(llnet_select,LLNET_BAD,"/PING");CHECK(llnet_select,LLNET_TIME,"/NTP","/SET");CHECK(llnet_select,LLNET_BAD,"/TIME","/BAD");CHECK(llnet_select,LLNET_NIC,"/NIC");CHECK(llnet_select,LLNET_DIRECT,"/PROBE","/SAVE");CHECK(llnet_select,LLNET_BAD,"/PROBE","/BAD");CHECK(llnet_select,LLNET_DIRECT,"/TCP","host","43");CHECK(llnet_select,LLNET_BAD,"/TCP","host");CHECK(llnet_select,LLNET_DIRECT,"/GET","http://h/f","f");CHECK(llnet_select,LLNET_BAD,"/PUT","f","http://h/f");CHECK(llnet_select,LLNET_BAD,"/TERM");CHECK(llnet_select,LLNET_HELP,"/?");
 printf("PASS: 8 close-notice cases, %d command selector cases\n",cases);return 0;
}
