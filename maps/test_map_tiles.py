"""Native tile index verification against independent Python parsing."""
import ctypes as C
import struct
import sys
import unittest
import zipfile
from pathlib import Path
from test_map_data import Source,Section,source
class Grid(C.Structure):
    _fields_=[('source',C.POINTER(Source)),('section',Section),('lat_e6',C.c_uint32),('lon_e6',C.c_uint32),('step_e6',C.c_uint32),('nx',C.c_uint16),('ny',C.c_uint16),('type',C.c_uint8)]
lib=C.CDLL(str(Path(__file__).with_name('libtiles.so')))
lib.map_grid_open.argtypes=[C.POINTER(Source),C.c_uint8,C.POINTER(Grid)]
lib.map_grid_tile.argtypes=[C.POINTER(Grid),C.c_uint16,C.c_uint16,C.POINTER(Section)]
lib.map_grid_locate.argtypes=[C.POINTER(Grid),C.c_int32,C.c_int32,C.POINTER(C.c_uint16),C.POINTER(C.c_uint16)]
def fixture():
    body=struct.pack('>IIIHHB',29000000,34000000,8000,3,2,4)
    body+=struct.pack('>IHIH',29,1,0,0)
    body+=struct.pack('>HII',1,39,3)+b'abc'
    return struct.pack('>4sHHBII',b'ILMP',1,1,4,17,len(body))+body
class Test(unittest.TestCase):
    def test_lookup(self):
        s=source(fixture());g=Grid();o=Section()
        self.assertEqual(lib.map_grid_open(C.byref(s),4,C.byref(g)),0)
        self.assertEqual(lib.map_grid_tile(C.byref(g),1,0,C.byref(o)),0)
        self.assertEqual((o.offset,o.size),(56,3))
        self.assertEqual(lib.map_grid_tile(C.byref(g),0,0,C.byref(o)),-3)
        self.assertEqual(lib.map_grid_tile(C.byref(g),1,1,C.byref(o)),-3)
        x=C.c_uint16();y=C.c_uint16()
        self.assertEqual(lib.map_grid_locate(C.byref(g),29000000,34008000,C.byref(x),C.byref(y)),0)
        self.assertEqual((x.value,y.value),(1,0))
        self.assertEqual(lib.map_grid_locate(C.byref(g),28999999,34008000,C.byref(x),C.byref(y)),-3)
    def test_bad_payload(self):
        d=bytearray(fixture());struct.pack_into('>I',d,17+29+2,0xffffffff)
        s=source(bytes(d));g=Grid();o=Section()
        self.assertEqual(lib.map_grid_open(C.byref(s),4,C.byref(g)),0)
        self.assertEqual(lib.map_grid_tile(C.byref(g),1,0,C.byref(o)),-1)
def real(path):
    with zipfile.ZipFile(path) as z:
        data=z.read(next(k for k in z.namelist() if k.endswith('israel.map')))
    s=source(data);count=0
    for i in range(struct.unpack_from('>H',data,6)[0]):
        k,off,size=struct.unpack_from('>BII',data,8+9*i)
        if k not in (1,2,3,4,6,7,16,17,18,19,20,21,22):continue
        g=Grid();assert lib.map_grid_open(C.byref(s),k,C.byref(g))==0,k
        o=Section();total=0
        for y in range(g.ny):
            row,n=struct.unpack_from('>IH',data,off+17+6*y)
            last=-1
            for j in range(n):
                x,at,ln=struct.unpack_from('>HII',data,off+row+10*j)
                assert last<x<g.nx;last=x
                assert lib.map_grid_tile(C.byref(g),x,y,C.byref(o))==0,(k,x,y)
                assert (o.offset,o.size)==(off+at,ln)
                total+=1
        count+=total;print(k,total,flush=True)
    print(f'All {count} actual tile descriptors matched.')
if __name__=='__main__':
    if len(sys.argv)>1 and sys.argv[1]=='--real':real(sys.argv[2])
    else:unittest.main()
