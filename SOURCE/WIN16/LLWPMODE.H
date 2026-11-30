#ifndef LLWPMODE_H
#define LLWPMODE_H
#define LLW_SHELL 0
#define LLW_GET 1
#define LLW_PUT 2
#define LLW_BOOT 3
#define LLW_AUTO 4
/* Use ASCII case folding only; the user's file/path arguments stay unchanged. */
static int llw_eq(const char*a,const char*b){char x,y;do{x=*a++;y=*b++;if(x>='a'&&x<='z')x-=32;if(y>='a'&&y<='z')y-=32;if(x!=y)return 0;}while(x);return 1;}
static int llw_mode(const char*s){if(llw_eq(s,"/SHELL"))return LLW_SHELL;if(llw_eq(s,"/GET"))return LLW_GET;if(llw_eq(s,"/PUT"))return LLW_PUT;if(llw_eq(s,"/BOOT"))return LLW_BOOT;if(llw_eq(s,"/AUTO"))return LLW_AUTO;return -1;}
static int llw_args(int m,int n){if(n<0)return 0;if(m==LLW_SHELL||m==LLW_AUTO||m==LLW_BOOT)return n==0;if(m==LLW_GET)return n==0||n==2||n==3;if(m==LLW_PUT)return n==0||n==2;return 0;}
static unsigned llw_next(int at,unsigned count,int back){if(at<0||(unsigned)at>=count)return back?count-1:0;return back?(at?at-1:count-1):((unsigned)(at+1)==count?0:at+1);}
static int llw_http_allowed(int online,int opened,int recovering,int busy){return !online&&!opened&&!recovering&&!busy;}
#endif
