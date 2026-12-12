/* Real-mode Windows adapter: same DOS handle/ISA semantics as DOS Lite Link.
 * All file paths are absolute. Private DTA is restored before returning. */
#include <i86.h>
int raw_open(const char*);
#pragma aux raw_open="mov ax,3d00h" "int 21h" "jnc short L" "mov ax,-1" "L:" parm [dx] value [ax] modify [ax];
int raw_create(const char*);
#pragma aux raw_create="mov ax,5b00h" "xor cx,cx" "int 21h" "jnc short L" "mov ax,-1" "L:" parm [dx] value [ax] modify [ax cx];
/* DOS 2.x does not implement create-new (5Bh). Only fall back after
 * a definite file-not-found result (2), never on access/path errors.
 * This is not atomic on DOS 2.x; keep the staging/rename checks. */
static unsigned plat_dos_version(void);
#pragma aux plat_dos_version="mov ax,3000h" "int 21h" value [ax] modify [ax bx cx];
static int raw_attr_status(const char*);
#pragma aux raw_attr_status="mov ax,4300h" "int 21h" "jc short L" "xor ax,ax" "L:" parm [dx] value [ax] modify [ax cx];
static int raw_create_legacy(const char*);
#pragma aux raw_create_legacy="mov ah,3ch" "xor cx,cx" "int 21h" "jnc short L" "mov ax,-1" "L:" parm [dx] value [ax] modify [ax cx];
int raw_read(int,void*,unsigned);
#pragma aux raw_read="mov ah,3fh" "int 21h" "jnc short L" "mov ax,-1" "L:" parm [bx] [dx] [cx] value [ax] modify [ax];
int raw_write(int,const void*,unsigned);
#pragma aux raw_write="mov ah,40h" "int 21h" "jnc short L" "mov ax,-1" "L:" parm [bx] [dx] [cx] value [ax] modify [ax];
int raw_close(int);
#pragma aux raw_close="mov ah,3eh" "int 21h" "sbb ax,ax" parm [bx] value [ax] modify [ax];
int raw_delete(const char*);
#pragma aux raw_delete="mov ah,41h" "int 21h" "sbb ax,ax" parm [dx] value [ax] modify [ax];
int raw_rename(const char*,const char*);
#pragma aux raw_rename="push es" "push ds" "pop es" "mov ah,56h" "int 21h" "sbb ax,ax" "pop es" parm [dx] [di] value [ax] modify [ax];
int raw_attr(const char*);
#pragma aux raw_attr="mov ax,4300h" "int 21h" "mov ax,cx" "jnc short L" "mov ax,-1" "L:" parm [dx] value [ax] modify [ax cx];
static unsigned drive(void);
#pragma aux drive="mov ah,19h" "int 21h" "xor ah,ah" value [ax] modify [ax];
static int cwd(char*);
#pragma aux cwd="mov ah,47h" "xor dl,dl" "int 21h" "sbb ax,ax" parm [si] value [ax] modify [ax dx];
int plat_cwd(char *p){unsigned n;p[0]=(char)('A'+drive());p[1]=':';p[2]='\\';if(cwd(p+3))return 0;n=slen(p);if(n>3&&p[n-1]!='\\'){p[n++]='\\';p[n]=0;}return 1;}
static void __far *getdta(void);
#pragma aux getdta="push es" "mov ah,2fh" "int 21h" "mov ax,bx" "mov dx,es" "pop es" value [dx ax] modify [ax bx dx];
/* Watcom far pointer in AX:DX register list: AX=offset, DX=segment.
 * DOS AH=1Ah expects DS:DX, so move the segment first. */
static void setdta(void __far *);
#pragma aux setdta="push ds" "mov ds,dx" "mov dx,ax" "mov ah,1ah" "int 21h" "pop ds" parm [ax dx] modify [ax dx];
static int findfirst(const char*);
#pragma aux findfirst="mov ah,4eh" "mov cx,10h" "int 21h" "sbb ax,ax" parm [dx] value [ax] modify [ax cx];
static int findnext(void);
#pragma aux findnext="mov ah,4fh" "int 21h" "sbb ax,ax" value [ax] modify [ax];
int plat_find(unsigned char *dta,const char *pattern,int first){void __far *old=getdta();int r;setdta((void __far *)dta);r=first?findfirst(pattern):findnext();setdta(old);return r;}
int plat_open(const char*p){return raw_open(p);}
int plat_create(const char*p){if((plat_dos_version()&255)>=3)return raw_create(p);if(raw_attr_status(p)!=2)return -1;return raw_create_legacy(p);}
int plat_read(int f,void*p,unsigned n){return raw_read(f,p,n);}
int plat_write(int f,const void*p,unsigned n){return raw_write(f,p,n);}
int plat_close(int f){return raw_close(f);}
int plat_delete(const char*p){return raw_delete(p);}
int plat_rename(const char*p,const char*q){return raw_rename(p,q);}
int plat_attr(const char*p){return raw_attr(p);}

/* Local directory management, using the same DOS adapter as file operations. */
int raw_mkdir(const char*);
#pragma aux raw_mkdir="mov ah,39h" "int 21h" "sbb ax,ax" parm [dx] value [ax] modify [ax];
int raw_rmdir(const char*);
#pragma aux raw_rmdir="mov ah,3ah" "int 21h" "sbb ax,ax" parm [dx] value [ax] modify [ax];
int plat_mkdir(const char*p){return raw_mkdir(p);}
int plat_rmdir(const char*p){return raw_rmdir(p);}
