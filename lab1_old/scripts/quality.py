import json
import os
import subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[1]
os.chdir(root)
res=root/'results'
status=[]
for version in ['before','after']:
    for binary,environment in [('tests',{}),('asan',{'ASAN_OPTIONS':'detect_leaks=0:halt_on_error=1','UBSAN_OPTIONS':'halt_on_error=1:print_stacktrace=1'})]:
        cmd=[str(root/'build'/f'{binary}_{version}'),str(root/'build'/f'check_{version}.bin')]
        p=subprocess.run(cmd,capture_output=True,text=True,env={**os.environ,**environment})
        (res/f'{binary}_{version}.txt').write_text(p.stdout+p.stderr)
        status.append({'tool':binary,'version':version,'returncode':p.returncode,'environment':environment})
        assert p.returncode==0,p.stderr
    p=subprocess.run([str(root/'build'/f'save_regression_{version}'),str(root/'build'/f'invalid_{version}.bin')],capture_output=True,text=True,check=True)
    (res/f'save_regression_{version}.txt').write_text(p.stdout+p.stderr)
    p=subprocess.run(['/usr/bin/leaks','--atExit','--',str(root/'build'/f'tests_{version}'),str(root/'build'/f'leak_{version}.bin')],capture_output=True,text=True)
    (res/f'leaks_{version}.txt').write_text(p.stdout+p.stderr)
    status.append({'tool':'leaks','version':version,'returncode':p.returncode})
(res/'quality_status.json').write_text(json.dumps(status,indent=2))
print(json.dumps(status,indent=2))
