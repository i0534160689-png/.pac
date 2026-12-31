"""Validate native parser and graph links on the supplied private map."""
import ctypes as C
import struct,sys,zipfile,unittest
from test_map_tiles import lib,source,Grid
class Id(C.Structure):
    _fields_=[('tile',C.c_uint32),('node',C.c_uint32)]
class Node(C.Structure):
    _fields_=[(k,C.c_uint32) for k in ('x','y','flags','extra1','extra2','degree')]
class Edge(C.Structure):
    _fields_=[('target',Id)]+[(k,C.c_uint32) for k in ('cost','attr','label','points')]
NC=C.CFUNCTYPE(C.c_int,C.c_void_p,Id,C.POINTER(Node))
EC=C.CFUNCTYPE(C.c_int,C.c_void_p,Id,C.POINTER(Edge))
lib.map_graph_read_tile.argtypes=[C.POINTER(Grid),C.c_uint32,NC,EC,C.c_void_p]
def setup(d):
    s=source(d);g=Grid();assert lib.map_grid_open(C.byref(s),6,C.byref(g))==0
    return s,g
def fixture():
    body=bytes([0,2,1,2,1,3,4,1,0,1,7,8,0,0,2,3,0,0])
    grid=struct.pack('>IIIHHB',29000000,34000000,15625,1,1,1)+struct.pack('>IH',23,1)+struct.pack('>HII',0,33,len(body))+body
    return struct.pack('>4sHHBII',b'ILMP',1,1,6,17,len(grid))+grid
class Test(unittest.TestCase):
    def test_graph(self):
        s,g=setup(fixture());nodes=[];edges=[]
        @NC
        def nc(_,i,n):
            nodes.append((i.node,n.contents.x,n.contents.extra2));return 0
        @EC
        def ec(_,i,e):
            edges.append((i.node,e.contents.target.node,e.contents.cost));return 0
        self.assertEqual(lib.map_graph_read_tile(C.byref(g),0,nc,ec,None),0)
        self.assertEqual(nodes,[(0,1,4),(1,2,0)])
        self.assertEqual(edges,[(0,1,7)])
        s,g=setup(fixture()[:-1]+bytes([1]))
        self.assertNotEqual(lib.map_graph_read_tile(C.byref(g),0,NC(),EC(),None),0)
def real(path):
    with zipfile.ZipFile(path) as z:d=z.read(next(k for k in z.namelist() if k.endswith('israel.map')))
    s,g=setup(d);counts={};edges=0;bad=0
    tiles=[]
    for y in range(g.ny):
        row,n=struct.unpack_from('>IH',d,g.section.offset+17+y*6)
        for j in range(n):
            x,_,_=struct.unpack_from('>HII',d,g.section.offset+row+10*j);tiles.append(y*g.nx+x)
    @NC
    def nc(_,i,n):
        counts[i.tile]=i.node+1;return 0
    for t in tiles:assert lib.map_graph_read_tile(C.byref(g),t,nc,EC(),None)==0,t
    @EC
    def ec(_,i,e):
        nonlocal edges,bad
        edges+=1;target=e.contents.target
        if target.node>=counts.get(target.tile,0):bad+=1
        return 0
    for t in tiles:assert lib.map_graph_read_tile(C.byref(g),t,NC(),ec,None)==0,t
    print(len(tiles),'tiles;',sum(counts.values()),'nodes;',edges,'edges;',bad,'invalid references')
    assert not bad
if __name__=='__main__':
    if len(sys.argv)>1 and sys.argv[1]=='--real':real(sys.argv[2])
    else:unittest.main()
