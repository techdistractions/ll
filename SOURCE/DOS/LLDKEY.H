#ifndef LLD_KEY_H
#define LLD_KEY_H
/* One bounded capture queue; no UI/DOS actions in transport callbacks. */
static u16 ui_keys[16],ui_key_count,ui_capture_tick;
static int ui_net_active,ui_stop_after,ui_quit_after;
static int ui_navkey(u16 k){unsigned scan=k>>8;return (k&255)==9||scan==0x47||scan==0x48||scan==0x49||scan==0x4f||scan==0x50||scan==0x51;}
static void ui_capture(unsigned count){u16 key;while(count--&&(key=ui_keyread())!=0){if((key>>8)==0x44){if(xfer_active||(ui_net_active&&u_connected)){ui_quit_after=1;continue;}ui_quitting=1;set16(netstate+4018,1);return;}if(xfer_active){if((key&255)==27)ui_stop_after=1;continue;}if((ui_net_active&&!u_connected)||u_op||u_refresh){if(!ui_navkey(key))continue;}if(ui_key_count<16)ui_keys[ui_key_count++]=key;}}
static void ui_capture_wait(void){u16 now=net_ticks();if(now!=ui_capture_tick){ui_capture_tick=now;ui_capture(1);}}
static void ui_xfer_lock(void){ui_key_count=0;}
/* No replay of destructive keys after a directory mutation; retain cursor intent. */
static void ui_keep_nav(unsigned first){unsigned i,n=0;for(i=first;i<ui_key_count;i++)if(ui_navkey(ui_keys[i]))ui_keys[n++]=ui_keys[i];ui_key_count=n;}
static void ui_dispatch(void){unsigned i;if(xfer_active)return;if(ui_quit_after){ui_quit_after=0;ui_quitting=1;ui_note("Closing connection...");}if(ui_stop_after){ui_stop_after=0;u_cancel=1;ui_note("Cancel requested after current file.");}if(ui_quitting||(u_cancel&&u_connected)){ui_key_count=0;return;}if(u_op||u_refresh){ui_keep_nav(0);return;}for(i=0;i<ui_key_count;i++){ui_key(ui_keys[i]);if(ui_quitting||u_cancel){ui_key_count=0;return;}if(u_op||u_refresh){ui_keep_nav(i+1);return;}}ui_key_count=0;}
#endif
