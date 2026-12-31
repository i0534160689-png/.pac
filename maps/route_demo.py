"""Host-only route graph demonstration; raw scores, not driving directions."""
import heapq
import functools
import zipfile
import sys
import ctypes as C
from test_map_graph import lib,setup,NC,EC
def run(path, start, finish, limit=100000):
    with zipfile.ZipFile(path) as z:d=z.read(next(k for k in z.namelist() if k.endswith('israel.map')))
    s,g=setup(d)
    @functools.lru_cache(maxsize=64)
    def get(tile):
        nodes=[];edges=[]
        @NC
        def nc(_,i,n):
            assert i.node==len(nodes)
            nodes.append((n.contents.x,n.contents.y));edges.append([]);return 0
        @EC
        def ec(_,i,e):
            v=e.contents
            edges[i.node].append(((v.target.tile,v.target.node),v.cost));return 0
        status=lib.map_graph_read_tile(C.byref(g),tile,nc,ec,None)
        if status==-3:return [],[]
        if status:raise ValueError(('tile decode',tile,status))
        return nodes,edges
    def nearest(lat,lon):
        x=(lon-g.lon_e6)//g.step_e6;y=(lat-g.lat_e6)//g.step_e6
        best=None
        for yy in range(max(0,y-1),min(g.ny,y+2)):
            for xx in range(max(0,x-1),min(g.nx,x+2)):
                tile=yy*g.nx+xx
                for j,(dx,dy) in enumerate(get(tile)[0]):
                    gx=g.lon_e6+xx*g.step_e6+dx;gy=g.lat_e6+yy*g.step_e6+dy
                    candidate=((gx-lon)**2+(gy-lat)**2,(tile,j),(gy,gx))
                    if best is None or candidate<best:best=candidate
        if best is None:raise ValueError('no nearby node')
        return best[1],best[2]
    a,apos=nearest(*start);b,bpos=nearest(*finish)
    scores={a:0};previous={};queue=[(0,a)];visited=0
    while queue:
        cost,u=heapq.heappop(queue)
        if cost!=scores[u]:continue
        visited+=1
        if u==b:break
        if visited>=limit:raise ValueError('search limit exceeded')
        for v,w in get(u[0])[1][u[1]]:
            alt=cost+w
            if alt<scores.get(v,float('inf')):
                scores[v]=alt;previous[v]=u;heapq.heappush(queue,(alt,v))
    else:raise ValueError('no path')
    chain=[b]
    while chain[-1]!=a:chain.append(previous[chain[-1]])
    chain.reverse()
    print('start node',a,apos,'end node',b,bpos)
    print('graph path',len(chain),'nodes; raw cost',scores[b],'; expanded',visited,'nodes')
    return chain,scores[b]
if __name__=='__main__':
    run(sys.argv[1],(32090000,34880000),(32093000,34883000))
