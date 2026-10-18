"""Independent exact oracle in Q(i,sqrt(3),sqrt(5)); never used by NPCs."""
from fractions import Fraction as F
from pathlib import Path
import csv
import json
import sys

def add(a,b): return [x+y for x,y in zip(a,b)]
def mul(a,b):
    r=[F(0)]*8
    for i,x in enumerate(a):
        for j,y in enumerate(b):
            both=i&j
            factor=(-1 if both&1 else 1)*(3 if both&2 else 1)*(5 if both&4 else 1)
            r[i^j]+=x*y*factor
    return r

one=[F(1)]+[F(0)]*7
z=[F(0),F(1,2),F(1,2),F(0),F(0),F(0),F(0),F(0)]
phi=[F(1,2),F(0),F(0),F(0),F(1,2),F(0),F(0),F(0)]
basis=[]
for k in range(2):
    p=one if not k else phi
    for j in range(4):
        basis.append(p)
        p=mul(p,z)

def decode(row,prefix):
    result=[F(0)]*8
    for i,b in enumerate(basis):
        value=F(int(row[f'{prefix}{i}']),2**int(row[f'{prefix}_s']))
        result=add(result,[value*x for x in b])
    return result

root=Path(sys.argv[1]); count=0
with (root/'exact_cases.csv').open(newline='',encoding='utf-8-sig') as stream:
    for row in csv.DictReader(stream):
        a,b,r=(decode(row,p) for p in 'abr')
        expected=mul(a,b) if row['op']=='mul' else add(a,b)
        if r!=expected: raise RuntimeError(f"oracle mismatch {row['id']} {row['op']}")
        count+=1
if count!=8192: raise RuntimeError(f'incomplete oracle stream: {count}')
result={'status':'PASS','rows':count,'oracle':'Python Fraction, independent multiquadratic basis Q(i,sqrt3,sqrt5)',
        'scope':'test process only; not a runtime dependency'}
(root/'independent_oracle.json').write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps(result))
