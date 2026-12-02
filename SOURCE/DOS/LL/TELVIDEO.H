/* XT-compatible BIOS/video helpers shared by LLDTEL views. */
static unsigned gp_mode(void),gp_bda(unsigned);
static void gp_video(unsigned,unsigned,const char*,unsigned,unsigned),gp_cursor(unsigned,unsigned);
#pragma aux gp_mode="mov ah,0fh" "int 10h" value [ax] modify [ax bx];
#pragma aux gp_bda="push es" "mov ax,40h" "mov es,ax" "mov ax,es:[bx]" "pop es" parm [bx] value [ax] modify [ax];
#pragma aux gp_video="push es" "mov es,ax" "mov ah,dl" "cld" "jcxz short V1" "V0:" "lodsb" "stosw" "loop V0" "V1:" "pop es" parm [ax] [di] [si] [cx] [dx] modify [ax di si cx];
#pragma aux gp_cursor="mov ah,2" "int 10h" parm [bx] [dx] modify [ax];
