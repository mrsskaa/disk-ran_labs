import csv
import datetime
import hashlib
import json
import os
import platform
import re
import statistics
import subprocess
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
os.chdir(root)
results = root / 'results'
results.mkdir(exist_ok=True)
repetitions = int(os.environ.get('REPETITIONS', '7'))
sizes = [(10000,16),(100000,16),(1000000,16),(100000,256)]
if os.environ.get('QUICK') == '1':
    sizes = [(10000,16)]
meta = {'date_local':datetime.datetime.now().astimezone().isoformat(), 'platform':platform.platform(), 'machine':platform.machine(), 'compiler':subprocess.check_output([os.environ.get('CXX','clang++'),'--version'],text=True), 'repetitions':repetitions, 'sizes':sizes, 'clock':'std::chrono::steady_clock', 'flags':'-std=c++17 -O2 -g -Wall -Wextra -Wpedantic; assertions enabled', 'seed_base':20261120, 'sha256':{p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted((root/'src').glob('*.cpp'))}}
for field in ['hw.model','hw.memsize','machdep.cpu.brand_string','hw.ncpu']:
    p = subprocess.run(['/usr/sbin/sysctl','-n',field],capture_output=True,text=True)
    meta[field] = p.stdout.strip() or p.stderr.strip()
(results/'environment.json').write_text(json.dumps(meta,ensure_ascii=False,indent=2))
rows=[]
with (results/'timings_raw.csv').open('w',newline='') as f:
    writer=csv.writer(f)
    writer.writerow(['version','repeat','operation','n','key_length','seed','ms','checksum'])
    for n,length in sizes:
        path=root/'build'/f'data_{n}_{length}.bin'
        for version in ['before','after']:
            subprocess.run([str(root/'build'/f'bench_{version}'),str(n),str(length),'20261119',str(path),'normal'],check=True,stdout=subprocess.DEVNULL)
        for repeat in range(repetitions):
            versions=['before','after']
            if repeat % 2 == 1:
                versions.reverse()
            for version in versions:
                p=subprocess.run([str(root/'build'/f'bench_{version}'),str(n),str(length),str(20261120+repeat),str(path),'normal'],check=True,capture_output=True,text=True)
                for row in csv.reader(p.stdout.splitlines()):
                    full=[version,repeat]+row
                    rows.append(full)
                    writer.writerow(full)
                f.flush()
            print(f'completed n={n} length={length} repeat={repeat+1}/{repetitions}',flush=True)
summary=[]
for n,length in sizes:
    for op in ['insert','find_hit','find_miss','erase','save','load','load_replace']:
        item={'n':n,'key_length':length,'operation':op}
        for v in ['before','after']:
            values=[float(r[6]) for r in rows if r[0]==v and r[2]==op and int(r[3])==n and int(r[4])==length]
            item[v+'_median_ms']=statistics.median(values)
            item[v+'_min_ms']=min(values)
            item[v+'_max_ms']=max(values)
        item['speedup']=item['before_median_ms']/item['after_median_ms']
        summary.append(item)
with (results/'timings_summary.csv').open('w',newline='') as f:
    w=csv.DictWriter(f,fieldnames=summary[0].keys())
    w.writeheader()
    w.writerows(summary)
mem=[]
for n,length in sizes:
    path=root/'build'/f'data_{n}_{length}.bin'
    for mode in ['single','replace']:
        for repeat in range(3):
            for version in ['before','after']:
                commands=f'! Load {path}\n'
                if mode=='replace':
                    commands+=f'! Load {path}\n'
                time_flag='-l'
                if platform.system() != 'Darwin':
                    time_flag='-v'
                p=subprocess.run(['/usr/bin/time',time_flag,str(root/'build'/f'avl_{version}')],input=commands,capture_output=True,text=True,check=True)
                assert p.stdout == 'OK\n' * commands.count('\n')
                (results/f'time_{version}_{n}_{length}_{mode}_{repeat}.txt').write_text(p.stderr)
                if platform.system() == 'Darwin':
                    rss=int(re.search(r'(\d+)\s+maximum resident set size',p.stderr).group(1))
                else:
                    rss=1024*int(re.search(r'Maximum resident set size \(kbytes\):\s*(\d+)',p.stderr).group(1))
                mem.append({'version':version,'n':n,'key_length':length,'mode':mode,'repeat':repeat,'peak_rss_bytes':rss})
with (results/'memory_raw.csv').open('w',newline='') as f:
    w=csv.DictWriter(f,fieldnames=mem[0].keys())
    w.writeheader()
    w.writerows(mem)
print('measurements saved',flush=True)
