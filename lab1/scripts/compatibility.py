import os
import random
import subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[1]
os.chdir(root)
random.seed(20261120)
keys=[''.join(random.choice('abcdefghijklmnopqrstuvwxyz') for _ in range(16)) for i in range(3000)]
values=[random.randrange(2**64) for k in keys]
queries=''.join(k.upper()+'\n' for k in keys)
expected=''.join(f'OK: {v}\n' for v in values)
for writer in ['before','after']:
    path=root/'build'/f'compat_{writer}.bin'
    commands=''.join(f'+ {k.upper()} {v}\n' for k,v in zip(keys,values))
    commands+=f'! Save {path}\n'
    p=subprocess.run([str(root/'build'/f'avl_{writer}')],input=commands,capture_output=True,text=True,check=True)
    assert p.stdout=='OK\n'*3001
    for reader in ['before','after']:
        p=subprocess.run([str(root/'build'/f'avl_{reader}')],input=f'! Load {path}\n'+queries,capture_output=True,text=True,check=True)
        assert p.stdout=='OK\n'+expected
        print(f'PASS Save={writer} Load={reader} records=3000 mixed_case=ASCII uint64=full_range')
assert (root/'build/compat_before.bin').read_bytes()==(root/'build/compat_after.bin').read_bytes()
print('PASS serialized_bytes_identical')
