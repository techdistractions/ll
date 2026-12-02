# Host frontend smoke test; not a native DOS or video hardware test.
from pathlib import Path
import tempfile, shutil, subprocess
root = Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as td:
    t = Path(td)
    source = (root/'SOURCE/DOS/LLDWEB.C').read_text()
    for old, new in [('../SHARED/LLWEB.H','SOURCE/SHARED/LLWEB.H'),('WEBNET.H','SOURCE/DOS/WEBNET.H'),('WEBSTORE.H','SOURCE/DOS/WEBSTORE.H')]:
        source = source.replace('"'+old+'"','"'+str(root/new)+'"')
    (t/'LLDWEB.C').write_text(source)
    shutil.copy(root/'TESTS/WEB/HOST/FOCUS.C',t/'test.c')
    for flags in ([],['-DLW_GUI']):
        subprocess.run(['gcc','-x','c','-std=c89','-Werror=implicit-function-declaration','-I'+str(root/'TESTS/WEB/HOST'),*flags,str(t/'test.c'),str(root/'SOURCE/SHARED/LLWEB.C'),str(root/'SOURCE/SHARED/LLHTTP.C'),'-o',str(t/'run')],check=True)
        subprocess.run([str(t/'run')],cwd=t,check=True)
