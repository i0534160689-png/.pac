"""Read-only data inspection for the observed V2000 offline data package."""
import argparse
import hashlib
import json
import struct
import zipfile
from pathlib import PurePosixPath

NAMES={'israel.map':b'ILMP','Bus/bus.dat':b'ILBS','Maps/cells.bin':b'UCL1'}
MAX_BYTES=256*1024*1024

def inspect(name,data):
    magic=NAMES[name]
    if data[:4]!=magic:raise ValueError('Incorrect magic: '+name)
    out={'size':len(data),'sha256':hashlib.sha256(data).hexdigest(),'magic':magic.decode()}
    if magic in (b'ILMP',b'ILBS'):
        v,n=struct.unpack_from('>HH',data,4)
        if v!=1 or not 0<n<=256 or 8+9*n>len(data):raise ValueError('Invalid directory')
        expected=8+9*n;sections={}
        for i in range(n):
            k,off,size=struct.unpack_from('>BII',data,8+9*i)
            if k in sections or off!=expected or off+size>len(data):raise ValueError('Invalid section')
            sections[k]={'offset':off,'size':size};expected=off+size
        if expected!=len(data):raise ValueError('Unexpected trailing bytes')
        out.update(version=v,sections=sections)
        if magic==b'ILMP' and 8 in sections:
            a=sections[8];out['attribution']=data[a['offset']:a['offset']+a['size']].decode('utf-8','replace')
        if magic==b'ILMP':
            for k in (9,10,11):
                if k in sections:sections[k]['prefix']=data[sections[k]['offset']:sections[k]['offset']+4].decode('ascii','replace')
    else:
        if len(data)<64:raise ValueError('Invalid cells header')
        groups,directory,n,off,raw_count,start,end,date=struct.unpack_from('<8I',data,4)
        if directory!=64 or directory+groups*16!=start or not start<=off==end<=len(data) or off+n*20!=len(data):
            raise ValueError('Invalid UCL1 bounds')
        prev=None
        for r in struct.iter_unpack('<HHIiiI',memoryview(data)[off:]):
            if prev is not None and prev>=r[:3]:raise ValueError('Unsorted UCL1 fallback table')
            if not (29000000<=r[3]<=34000000 and 34000000<=r[4]<=36000000):raise ValueError('Invalid coordinates')
            prev=r[:3]
        out.update(groups=groups,raw_count=raw_count,fallback_records=n,fallback_offset=off,header_date=date)
    return out

def inspect_zip(path):
    report={}
    with zipfile.ZipFile(path) as z:
        for member in z.infolist():
            p=PurePosixPath(member.filename)
            if member.is_dir():continue
            name=next((n for n in NAMES if '/'.join(p.parts[-len(PurePosixPath(n).parts):])==n),None)
            if not name:continue
            if name in report or member.file_size>MAX_BYTES:raise ValueError('Duplicate or oversized member')
            report[name]=inspect(name,z.read(member))
    if set(report)!=set(NAMES):raise ValueError('Missing required data')
    return report

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('zip');a=p.parse_args()
    print(json.dumps(inspect_zip(a.zip),indent=2,ensure_ascii=False))
