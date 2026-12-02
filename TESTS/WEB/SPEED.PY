from pathlib import Path
import tempfile, subprocess
root=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as td:
    t=Path(td)
    src=(root/'SOURCE/DOS/LLDWEB.C').read_text()
    for old,new in [('../SHARED/LLWEB.H','SOURCE/SHARED/LLWEB.H'),('WEBNET.H','SOURCE/DOS/WEBNET.H'),('WEBSTORE.H','SOURCE/DOS/WEBSTORE.H')]:
        src=src.replace('"'+old+'"','"'+str(root/new)+'"')
    # Observe drawing operations in a four-plane software model, not hardware.
    src=src.replace('static void colourspan(unsigned off,const unsigned char *bits,unsigned n,unsigned fg,unsigned bg){','static void colourspan(unsigned off,const unsigned char *bits,unsigned n,unsigned fg,unsigned bg){\n#ifdef LW_SPEEDTEST\n trace_span(off,bits,n,fg,bg);\n#endif')
    src=src.replace('static void solidspan(unsigned off,unsigned n,unsigned c){','static void solidspan(unsigned off,unsigned n,unsigned c){\n#ifdef LW_SPEEDTEST\n trace_span(off,0,n,c,c);\n#endif')
    (t/'LLDWEB.C').write_text(src)
    harness=(root/'TESTS/WEB/HOST/FOCUS.C').read_text().replace('#define main dosmain','''#ifdef LW_GUI
static unsigned char model[4][65536];static unsigned calls;
static void trace_span(unsigned off,const unsigned char *bits,unsigned n,unsigned fg,unsigned bg){unsigned p,i;calls++;for(p=0;p<4;p++)for(i=0;i<n;i++){unsigned char b=bits?bits[i]:0;model[p][off+i]=(unsigned char)(((bg&(1<<p))?b:0)|((fg&(1<<p))?(unsigned char)~b:0));}}
#endif
#define main dosmain''').replace('int main(void){unsigned i,m,p;','int old_main(void){unsigned i,m,p;')
    (t/'test.c').write_text(harness+'\n'+(root/'TESTS/WEB/HOST/SPEED.C').read_text())
    for flags in ([],['-DLW_GUI'],['-DLW_GUI','-DLW_VBE']):
        subprocess.run(['gcc','-x','c','-std=c89','-Werror=implicit-function-declaration','-DLW_SPEEDTEST','-I'+str(root/'TESTS/WEB/HOST'),*flags,str(t/'test.c'),str(root/'SOURCE/SHARED/LLWEB.C'),str(root/'SOURCE/SHARED/LLHTTP.C'),'-o',str(t/'run')],check=True)
        subprocess.run([str(t/'run')],cwd=t,check=True)
