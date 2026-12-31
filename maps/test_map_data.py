import ctypes as C
import glob
import struct
import sys
import unittest
import zipfile
from pathlib import Path
from inspect_data import inspect,inspect_zip
READ=C.CFUNCTYPE(C.c_int,C.c_void_p,C.c_uint32,C.POINTER(C.c_uint8),C.c_size_t)
class Source(C.Structure):
    _fields_=[('ctx',C.c_void_p),('read',READ),('size',C.c_uint32)]
class Section(C.Structure):
    _fields_=[('offset',C.c_uint32),('size',C.c_uint32)]
class Estimate(C.Structure):
    _fields_=[('lat_e6',C.c_int32),('lon_e6',C.c_int32),('raw_quality',C.c_uint32)]
lib=C.CDLL(str(Path(__file__).with_name('libmaps.so')))
lib.map_open_section.argtypes=[C.POINTER(Source),C.c_uint8,C.POINTER(Section)]
lib.map_cell_estimate.argtypes=[C.POINTER(Source),C.c_uint16,C.c_uint16,C.c_uint32,C.POINTER(Estimate)]
def source(data):
    @READ
    def read(_,off,out,n):
        if off+n>len(data):return -1
        C.memmove(out,data[off:off+n],n);return 0
    return Source(None,read,len(data))
def section(data,k):
    s=source(data);o=Section();ret=lib.map_open_section(C.byref(s),k,C.byref(o))
    return ret,o.offset,o.size
def cell(data,key):
    s=source(data);o=Estimate();ret=lib.map_cell_estimate(C.byref(s),*key,C.byref(o))
    return ret,o.lat_e6,o.lon_e6,o.raw_quality
def fixture():
    data=b'abcde'
    return struct.pack('>4sHHBII',b'ILMP',1,1,8,17,len(data))+data
def cells():
    h=struct.pack('<4s15I',b'UCL1',0,64,2,64,0,64,64,20261216,*([0]*7))
    return h+struct.pack('<HHIiiI',425,1,1,31000000,35000000,1000)+struct.pack('<HHIiiI',425,1,2,32000000,35100000,2000)
class Test(unittest.TestCase):
    def test_sections(self):
        self.assertEqual(section(fixture(),8),(0,17,5))
        self.assertEqual(section(fixture(),9)[0],-3)
    def test_bad_section(self):
        self.assertEqual(section(fixture()[:-1],8)[0],-1)
    def test_cells(self):
        self.assertEqual(cell(cells(),(425,1,2)),(0,32000000,35100000,2000))
        self.assertEqual(cell(cells(),(425,1,3))[0],-3)
    def test_bad_cells(self):
        self.assertEqual(cell(cells()[:-1],(425,1,1))[0],-1)
    def test_truncation(self):
        for data in (fixture(),cells()):
            for n in range(len(data)):
                if data[:4]==b'ILMP':self.assertNotEqual(section(data[:n],8)[0],0)
                else:self.assertNotEqual(cell(data[:n],(425,1,1))[0],0)

def real_zip(path):
    report=inspect_zip(path)
    with zipfile.ZipFile(path) as z:
        for f in z.infolist():
            if f.filename.endswith('israel.map'):name='israel.map'
            elif f.filename.endswith('Bus/bus.dat'):name='Bus/bus.dat'
            elif f.filename.endswith('Maps/cells.bin'):name='Maps/cells.bin'
            else:continue
            d=z.read(f);info=report[name]
            if name=='Maps/cells.bin':
                count=info['fallback_records'];offset=info['fallback_offset']
                for r in struct.iter_unpack('<HHIiiI',memoryview(d)[offset:]):
                    assert cell(d,r[:3])==(0,*r[3:]),r
                print(f'All {count} cell fallback records matched native lookup.')
            else:
                for k,v in info['sections'].items():
                    assert section(d,k)==(0,v['offset'],v['size'])
                print(f'{name}: all {len(info["sections"])} sections matched native reader.')
if __name__=='__main__':
    if len(sys.argv)>1 and sys.argv[1]=='--real':
        real_zip(sys.argv[2])
    else:unittest.main()
