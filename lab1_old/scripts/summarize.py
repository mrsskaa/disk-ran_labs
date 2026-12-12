import csv
import datetime
import difflib
import json
import re
import statistics
from pathlib import Path
root=Path(__file__).resolve().parents[1]
r=root/'results'
rows=list(csv.DictReader((r/'memory_raw.csv').open()))
summary=[]
for n,length in [(10000,16),(100000,16),(1000000,16),(100000,256)]:
    for mode in ['single','replace']:
        item={'n':n,'key_length':length,'mode':mode}
        for version in ['before','after']:
            values=[int(x['peak_rss_bytes'])/1048576 for x in rows if x['version']==version and int(x['n'])==n and int(x['key_length'])==length and x['mode']==mode]
            if not values:
                continue
            item[version+'_median_mib']=statistics.median(values)
            item[version+'_min_mib']=min(values)
            item[version+'_max_mib']=max(values)
        if len(item)>3:
            summary.append(item)
with (r/'memory_summary.csv').open('w',newline='') as f:
    w=csv.DictWriter(f,fieldnames=summary[0].keys())
    w.writeheader()
    w.writerows(summary)
profile=[]
for version in ['before','after']:
    text=(r/f'sample_{version}.txt').read_text()
    total=int(re.search(r'^\s+(\d+) Thread_',text,re.M).group(1))
    section=text.split('Sort by top of stack, same collapsed (when >= 5):')[1].split('Binary Images:')[0]
    for line in section.splitlines():
        m=re.match(r'\s+(.+?)\s+\(in [^)]+\)\s+(\d+)\s*$',line)
        if m:
            name,count=m.group(1),int(m.group(2))
            profile.append({'version':version,'function':name,'samples':count,'total_samples':total,'percent':100*count/total})
with (r/'profile_summary.csv').open('w',newline='') as f:
    w=csv.DictWriter(f,fieldnames=profile[0].keys())
    w.writeheader()
    w.writerows(profile)
(r/'changes.diff').write_text(''.join(difflib.unified_diff((root/'src/avl_before.cpp').read_text().splitlines(True),(root/'src/avl_after.cpp').read_text().splitlines(True),fromfile='avl_before.cpp',tofile='avl_after.cpp')))
meta=json.loads((r/'environment.json').read_text())
meta['completed_at']=datetime.datetime.fromtimestamp((r/'memory_raw.csv').stat().st_mtime).astimezone().isoformat()
meta['timing_rows']=len(list(csv.DictReader((r/'timings_raw.csv').open())))
meta['memory_rows']=len(rows)
(r/'environment.json').write_text(json.dumps(meta,ensure_ascii=False,indent=2))
