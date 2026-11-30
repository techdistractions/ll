/* Small Win16 input helpers, shared with the targeted host fixture.
 * HTTPGET.H supplies strict URL parsing and numeric parsing. No Win16 APIs here. */
static void field_trim(char*s){char*p=http_trim(s);if(p!=s)textcopy(s,p);}
static int field_url(char*s,unsigned cap){unsigned n,i;field_trim(s);if(!*s)return 0;if(!http_prefix(s,"http://")){/* Only prepend scheme to a bare host[:port]/path. */
 for(i=0;s[i];i++)if(s[i]==':'&&s[i+1]=='/'&&s[i+2]=='/')return 0;
 n=slen(s);if(n+7>=cap)return 0;for(i=n+1;i;i--)s[i+6]=s[i-1];for(i=0;i<7;i++)s[i]="http://"[i];}return http_url(s);}
static int field_crc(char*s,int required){u32 v;char*p;field_trim(s);if(http_prefix(s,"CRC32:" )||http_prefix(s,"CRC32=")){p=http_trim(s+6);textcopy(s,p);}if(http_prefix(s,"0x"))textcopy(s,s+2);return !*s?!required:(slen(s)==8&&http_num(s,&v,1));}
static int field_com(char*s,u32*v){field_trim(s);if(http_prefix(s,"COM"))s+=3;return http_num(s,v,0)&&(*v==1||*v==2);}
static int field_baud(char*s,u32*v){field_trim(s);return http_num(s,v,0)&&(*v==1200||*v==2400||*v==4800||*v==9600||*v==19200||*v==38400);}
/* Tab order is edit fields, Get, Exit. A negative index is no owned focus. */
static unsigned next_focus(int at,unsigned count,int reverse){if(at<0||(unsigned)at>=count)return reverse?count-1:0;return reverse?(at?at-1:count-1):((unsigned)(at+1)==count?0:at+1);}
