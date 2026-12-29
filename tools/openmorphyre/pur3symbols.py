#!/usr/bin/env python3
import argparse, struct
from pathlib import Path

def inspect(path):
    data = path.read_bytes()
    if len(data)%8: raise ValueError('Unaligned bytecode')
    ins = list(struct.iter_unpack('<Ii',data))
    imports, exports = {}, {}
    def signature(end):
        chunks=[]
        while end>=0 and ins[end][0] in (30,31):
            op,arg=ins[end]
            if op==30 and not 0<=arg<=127: break
            chunks.append(bytes([arg]) if op==30 else struct.pack('<I',arg&0xffffffff))
            end-=1
        return b''.join(chunks).rstrip(b'\0').decode('ascii','replace'),end
    for i,(op,arg) in enumerate(ins):
        if op==2:
            s,j=signature(i-1)
            if j>=0 and ins[j][0]==10 and '(' in s and s.endswith(')'):
                imports[ins[j][1]]=s
        elif op==1 and i and ins[i-1][0]==30:
            addr=ins[i-1][1]; s,j=signature(i-2)
            if '(' in s and s.endswith(')') and 0<=addr<len(data)//4 and addr%2==0:
                exports[s]=addr
    print(f'{path.name}: {len(ins)} instruction records')
    for k,v in sorted(imports.items()): print(f'IMPORT {k:5} {v}')
    for k,v in exports.items(): print(f'EXPORT {v:5} byte={v*4:#x} {k}')
    for op in (40,43,44,45):
        targets=[a for o,a in ins if o==op]
        invalid=[a for a in targets if a<0 or a%2 or a>=len(data)//4]
        print(f'OP {op}: {len(targets)} targets, {len(invalid)} invalid/alignment candidates')
    return imports,exports
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('file',type=Path);inspect(p.parse_args().file)
