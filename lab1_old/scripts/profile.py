import json
import os
import subprocess
import time
from pathlib import Path
root=Path(__file__).resolve().parents[1]
os.chdir(root)
status=[]
for version in ['before','after']:
    p=subprocess.Popen([str(root/'build'/f'bench_{version}'),'100000','16','20261120',str(root/'build'/f'profile_{version}.bin'),'profile'],stdout=subprocess.DEVNULL)
    time.sleep(0.4)
    cmd=['/usr/bin/sample',str(p.pid),'5','1','-file',str(root/'results'/f'sample_{version}.txt')]
    r=subprocess.run(cmd,capture_output=True,text=True)
    (root/'results'/f'sample_{version}_command.txt').write_text(r.stdout+r.stderr)
    code=p.wait()
    status.append({'version':version,'sample_returncode':r.returncode,'benchmark_returncode':code,'command':cmd})
(root/'results'/'profile_status.json').write_text(json.dumps(status,indent=2))
print(json.dumps(status,indent=2))
