import csv
import hashlib
import json
import statistics
from pathlib import Path
root=Path(__file__).resolve().parents[1]
r=root/'results'
meta=json.loads((r/'environment.json').read_text())
for name,digest in meta['sha256'].items():
    assert hashlib.sha256((root/'src'/name).read_bytes()).hexdigest()==digest,name
raw=list(csv.DictReader((r/'timings_raw.csv').open()))
summary=list(csv.DictReader((r/'timings_summary.csv').open()))
assert len(raw)==392
assert len(summary)==28
for row in raw:
    n=int(row['n'])
    expected=n
    if row['operation']=='find_hit':
        expected=n*(n-1)//2+17*n
    if row['operation']=='find_miss':
        expected=0
    assert int(row['checksum'])==expected
    assert float(row['ms'])>0
for row in summary:
    for version in ['before','after']:
        part=[x for x in raw if x['version']==version and x['operation']==row['operation'] and x['n']==row['n'] and x['key_length']==row['key_length']]
        assert len(part)==7
        assert sorted(int(x['seed']) for x in part)==list(range(20261120,20261127))
        values=[float(x['ms']) for x in part]
        assert statistics.median(values)==float(row[version+'_median_ms'])
        assert min(values)==float(row[version+'_min_ms'])
        assert max(values)==float(row[version+'_max_ms'])
    assert float(row['speedup'])==float(row['before_median_ms'])/float(row['after_median_ms'])
memory=list(csv.DictReader((r/'memory_raw.csv').open()))
assert len(memory)==48
for row in csv.DictReader((r/'memory_summary.csv').open()):
    for version in ['before','after']:
        values=[int(x['peak_rss_bytes'])/1048576 for x in memory if x['version']==version and x['n']==row['n'] and x['key_length']==row['key_length'] and x['mode']==row['mode']]
        assert len(values)==3
        assert statistics.median(values)==float(row[version+'_median_mib'])
for x in json.loads((r/'quality_status.json').read_text()):
    assert x['returncode']==0
for version in ['before','after']:
    assert '0 leaks for 0 total leaked bytes' in (r/f'leaks_{version}.txt').read_text()
    assert 'PASS random_operations=50000' in (r/f'asan_{version}.txt').read_text()
for x in json.loads((r/'profile_status.json').read_text()):
    assert x['sample_returncode']==0
    assert x['benchmark_returncode']==0
for path in (root/'src').glob('*.cpp'):
    text=path.read_text()
    assert 'using namespace std' not in text
    assert '?' not in text
    assert '//' not in text
    assert '/*' not in text
report={'source_hashes_match':True,'timing_rows':len(raw),'summary_rows':len(summary),'memory_rows':len(memory),'all_checksums_match':True,'all_medians_match_raw':True,'quality_exit_codes_zero':True,'native_leaks_zero':True,'profiles_succeeded':True,'cpp_style_checks_passed':True}
(r/'verification.json').write_text(json.dumps(report,indent=2))
print(json.dumps(report,indent=2))
