# Run only in a temporary board. Never read a sysop's installed log.
from pathlib import Path
import os, shutil, subprocess, sys, tempfile

src = Path(__file__).resolve().parent.parent
exe = 'LastCall.exe' if os.name == 'nt' else 'lastcall'
with tempfile.TemporaryDirectory() as folder:
    for f in [src / exe, src / 'lastcall-x.ans', src / 'lastcall.cfg',
              src / 'tests/check.py', src / 'tests/markers.py']:
        shutil.copy2(f, folder)
    subprocess.run([sys.executable, 'markers.py'], cwd=folder, check=True)
    if '--preview' in sys.argv:
        shutil.copyfile(Path(folder) / 'example.ans', 'example.ans')
