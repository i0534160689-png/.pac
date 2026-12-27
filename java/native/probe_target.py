"""Read-only exact-target probe. Never writes or patches a PAC."""
import argparse
import hashlib
import json
import struct
from pathlib import Path

BASE=0x88000000
EXPECTED='b06cd74cf27437afc6c077eda2e2ae02965d787c7645ccf4eccbfe4ea3800ab6'
# Observed prefixes on the supplied full firmware. These are byte fingerprints,
# not proof of runtime behavior or the community's claimed function signatures.
API={
 'alloc_veneer':(0x880A1D3C,'04f01fe5a9350e81'),
 'free_veneer':(0x880A1D4C,'04f01fe507370e81'),
 'file_open_candidate':(0x885D4402,'5df0839b05461e46'),
 'file_close_candidate':(0x885D45B4,'7cb5044601466548'),
 'file_size_candidate':(0x885D4E1C,'10b50446dd480021'),
 'file_read_candidate':(0x885D4E4E,'2de9ff410446d048'),
 'file_seek_candidate':(0x885D4F3A,'2de9fc4107469548'),
 'window_create_candidate':(0x88364010,'30b587b00d461821'),
 'lcd_layer_candidate':(0x88B4BD2C,'2de9f04186b01c46')
}
CAVES=((0x88EC0100,0x88EE4000),(0x88D9FD05,0x88DAE000),
       (0x88EF9E62,0x88F00400),(0x88F24157,0x88F29000),(0x88FB47EA,0x88FB8000))
def probe(path):
    data=Path(path).read_bytes()
    digest=hashlib.sha256(data).hexdigest()
    if digest!=EXPECTED: raise ValueError('Not the exact supplied full baseline PAC; refuse target assumptions')
    count,offset=struct.unpack_from('<II',data,0x434)
    image=None
    for i in range(count):
        p=offset+i*0xa14
        name=data[p+4:p+516].decode('utf-16le').split('\0',1)[0]
        if name=='UserImg':
            n,o=(struct.unpack_from('<I',data,p+x)[0] for x in (0x604,0x610))
            image=data[o:o+n];break
    if image is None:raise ValueError('No UserImg')
    matches={}
    for name,(address,expected) in API.items():
        prefix=bytes.fromhex(expected)
        matches[name]=image[address-BASE:address-BASE+len(prefix)]==prefix
    caves=[]
    for start,end in CAVES:
        data=image[start-BASE:end-BASE]
        caves.append({'start':hex(start),'end':hex(end),'size':end-start,
                      'all_zero':len(data)==end-start and not any(data)})
    return {'sha256':digest,'fingerprints':matches,'caves':caves,
            'total_zero_bytes':sum(c['size'] for c in caves if c['all_zero']),
            'largest_zero_cave':max((c['size'] for c in caves if c['all_zero']),default=0),
            'note':'Zero bytes are not proof of safe unused memory. Existing FM patch occupies part of first region.'}
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('pac')
    print(json.dumps(probe(p.parse_args().pac),indent=2))
