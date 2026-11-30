/* Virtual key values from the Win16 USER interface. Pure, testable mapping. */
#ifndef SHELLKEY_H
#define SHELLKEY_H
static unsigned ll_shell_next(int at,int back){if(at<0||at>=7)return back?6:0;return (unsigned)((at+(back?6:1))%7);}
static int ll_shell_command(int key,int at){switch(key){case 0x71:return 101; /* F2 refresh */
case 0x72:return 102; /* F3 connect */
case 0x74:return 103; /* F5 send */
case 0x75:return 104; /* F6 get */
case 13:if(at==0)return 108;if(at==1)return 109;if(at>=2&&at<7)return 101+at-2;break;
}return 0;}
#endif
