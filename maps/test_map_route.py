import ctypes as C
import sys,unittest,zipfile
from test_map_graph import lib,Id,setup,fixture,Grid
class Record(C.Structure):
    _fields_=[('id',Id),('cost',C.c_uint32),('parent',C.c_uint32),('heap_pos',C.c_uint32)]
class Work(C.Structure):
    _fields_=[('records',C.POINTER(Record)),('heap',C.POINTER(C.c_uint32)),('hash',C.POINTER(C.c_uint32)),('capacity',C.c_uint32),('hash_capacity',C.c_uint32)]
lib.map_route_search.argtypes=[C.POINTER(Grid),Id,Id,C.POINTER(Work),C.POINTER(Id),C.c_uint32,C.POINTER(C.c_uint32),C.POINTER(C.c_uint32)]
def route(d,a,b,capacity=4096):
    s,g=setup(d);hcap=1<<(2*capacity-1).bit_length()
    w=Work((Record*capacity)(),(C.c_uint32*capacity)(),(C.c_uint32*hcap)(),capacity,hcap)
    p=(Id*capacity)();n=C.c_uint32();cost=C.c_uint32()
    status=lib.map_route_search(C.byref(g),Id(*a),Id(*b),C.byref(w),p,capacity,C.byref(n),C.byref(cost))
    return status,cost.value,[(p[i].tile,p[i].node) for i in range(n.value)]
class Test(unittest.TestCase):
    def test_route(self):
        self.assertEqual(route(fixture(),(0,0),(0,1)),(0,7,[(0,0),(0,1)]))
        self.assertEqual(route(fixture(),(0,1),(0,0))[0],-5)
        self.assertEqual(route(fixture(),(0,0),(0,1),1)[0],-4)
        self.assertEqual(route(fixture(),(0,2),(0,2))[0],-1)
def real(path):
    with zipfile.ZipFile(path) as z:d=z.read(next(k for k in z.namelist() if k.endswith('israel.map')))
    from route_demo import run
    expected,score=run(path,(32090000,34880000),(32093000,34883000))
    status,cost,chain=route(d,expected[0],expected[-1])
    assert status==0 and cost==score and chain[0]==expected[0] and chain[-1]==expected[-1],(status,cost,chain)
    print('Native C route matches independent Python cost:',cost,'nodes:',len(chain))
if __name__=='__main__':
    if len(sys.argv)>1 and sys.argv[1]=='--real':real(sys.argv[2])
    else:unittest.main()
