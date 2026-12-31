"""Validate each geometry tile against its exact payload length."""
import ctypes as C
import struct
import sys
import unittest
import zipfile
from test_map_tiles import lib,source,Section
CB=C.CFUNCTYPE(C.c_int,C.c_void_p,*([C.c_uint32]*5),C.c_int32,C.c_int32)
lib.map_geometry_read.argtypes=[C.POINTER(type(source(b''))),C.POINTER(Section),CB,C.c_void_p]
class Test(unittest.TestCase):
    def test_deltas(self):
        d=bytes([0,1,3,0,3,7,8,2,10,20,3,5])
        s=source(d);part=Section(0,len(d));points=[]
        @CB
        def cb(_,k,l,f,i,n,x,y):
            points.append((k,l,f,i,n,x,y));return 0
        self.assertEqual(lib.map_geometry_read(C.byref(s),C.byref(part),cb,None),0)
        self.assertEqual(points,[(3,0,3,0,2,5,10),(3,0,3,1,2,3,7)])
        for n in range(len(d)):
            part.size=n
            self.assertNotEqual(lib.map_geometry_read(C.byref(s),C.byref(part),CB(),None),0)
def real(path):
    with zipfile.ZipFile(path) as z:
        d=z.read(next(k for k in z.namelist() if k.endswith('israel.map')))
    s=source(d);total=0;fail=[]
    for i in range(struct.unpack_from('>H',d,6)[0]):
        k,off,size=struct.unpack_from('>BII',d,8+9*i)
        if k not in (1,2,3,4):continue
        ny=struct.unpack_from('>H',d,off+14)[0];cnt=0
        for y in range(ny):
            row,n=struct.unpack_from('>IH',d,off+17+6*y)
            for j in range(n):
                x,at,ln=struct.unpack_from('>HII',d,off+row+10*j)
                p=Section(off+at,ln)
                ret=lib.map_geometry_read(C.byref(s),C.byref(p),CB(),None)
                if ret:fail.append((k,x,y,ret))
                cnt+=1
        total+=cnt;print(k,cnt,'failures',len(fail),flush=True)
    print('Decoded',total-len(fail),'of',total,'tiles;',len(fail),'failures',fail[:10])
    assert not fail
if __name__=='__main__':
    if len(sys.argv)>1 and sys.argv[1]=='--real':real(sys.argv[2])
    else:unittest.main()
