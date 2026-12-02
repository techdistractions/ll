#define __far
#define MK_FP(s,o) ((void*)0)
union REGS {struct {unsigned ax,bx,cx,dx;} x; struct {unsigned char al,ah;} h;};
int int86(int,union REGS*,union REGS*);
void *_dos_getvect(int);
