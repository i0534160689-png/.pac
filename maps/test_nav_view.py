"""Headless keypad/render integration on the private SD map."""
import ctypes as C
import sys,zipfile
from test_map_graph import Id,Grid,lib,setup
from test_map_route import Work,Record
class Coord(C.Structure):
    _fields_=[('lat',C.c_int32),('lon',C.c_int32)]
class View(C.Structure):
    _fields_=[('layers',Grid*4),('graph',Grid),('center',Coord),('start',Coord),('dest',Coord),
        ('span',C.c_uint32),('route_length',C.c_uint32),('route_cost',C.c_uint32),('mode',C.c_int),
        ('path',C.POINTER(Id)),('path_capacity',C.c_uint32),('workspace',C.POINTER(Work))]
CLEAR=C.CFUNCTYPE(None,C.c_void_p,C.c_uint16)
LINE=C.CFUNCTYPE(None,C.c_void_p,*([C.c_int32]*4),C.c_uint16)
class Screen(C.Structure):
    _fields_=[('width',C.c_int32),('height',C.c_int32),('ctx',C.c_void_p),('clear',CLEAR),('line',LINE)]
from test_map_tiles import Source
lib.nav_open.argtypes=[C.POINTER(View),C.POINTER(Source),Coord,C.POINTER(Work),C.POINTER(Id),C.c_uint32]
lib.nav_press.argtypes=[C.POINTER(View),C.c_int]
lib.nav_draw.argtypes=[C.POINTER(View),C.POINTER(Screen)]
def test(path):
    with zipfile.ZipFile(path) as z:d=z.read(next(k for k in z.namelist() if k.endswith('israel.map')))
    s,g=setup(d)
    limit=4096
    w=Work((Record*limit)(),(C.c_uint32*limit)(),(C.c_uint32*(2*limit))(),limit,2*limit)
    p=(Id*limit)();v=View()
    assert lib.nav_open(C.byref(v),C.byref(s),Coord(32090000,34880000),C.byref(w),p,limit)==0
    stats={};bad=[]
    @CLEAR
    def clear(_,color):stats.clear()
    @LINE
    def draw(_,x,y,X,Y,color):
        if not (0<=x<240 and 0<=X<240 and 0<=y<320 and 0<=Y<320):bad.append((x,y,X,Y))
        stats[color]=stats.get(color,0)+1
    display=Screen(240,320,None,clear,draw)
    assert lib.nav_draw(C.byref(v),C.byref(display))==0
    assert stats[0x8410]>0 and stats[0xf800]==2 and not bad
    print('Initial viewport:',stats,flush=True)
    for key in (6,0,3,6):assert lib.nav_press(C.byref(v),key)==0,key
    assert v.mode==2 and v.route_length>1
    assert lib.nav_draw(C.byref(v),C.byref(display))==0
    assert stats[0x031f]>0 and not bad
    print('Route viewport:',stats,'route nodes:',v.route_length,'raw cost:',v.route_cost,flush=True)
    for key in (4,5,7):assert lib.nav_press(C.byref(v),key)==0
    assert v.route_length==0 and v.mode==0
    assert lib.nav_draw(C.byref(v),C.byref(display))==0
    assert 0x031f not in stats and not bad
    print('Keypad, zoom, back, route, clipping: PASS')
if __name__=='__main__':test(sys.argv[1])
