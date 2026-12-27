"""Experimental binary integration, NOT hardware-validated, for one exact PAC."""
import argparse, hashlib, struct, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from pac_inspect import crc16
BASE=0x88000000
CAVE=0x88ec0100
TARGET=0x80e71731
SOURCE_SHA="b06cd74cf27437afc6c077eda2e2ae02965d787c7645ccf4eccbfe4ea3800ab6"
STATIONS=(921,928,930,1025,1076)
def movw(r,n):return 0xe3000000 | ((n&0xf000)<<4) | (r<<12) | (n&0xfff)
def strh(r):return 0xe1c000b4 | (r<<16)
class Arm:
    def __init__(self):self.words=[];self.labels={};self.fix=[]
    def emit(self,*words):self.words.extend(words)
    def label(self,n):self.labels[n]=len(self.words)
    def branch(self,cond,label):
        self.fix.append((len(self.words),cond,label));self.emit(0)
    def compare(self,n):self.emit(movw(12,n),0xe150000c)
    def tail(self):self.emit(0xe51ff004,TARGET)
    def done(self):
        for i,c,l in self.fix:self.words[i]=(c<<28)|0x0a000000|((self.labels[l]-i-2)&0xffffff)
        return struct.pack("<"+"I"*len(self.words),*self.words)
def gate():
    a=Arm()
    for f in STATIONS:a.compare(f);a.branch(0,"ok")
    a.emit(0xe3a000ff,0xe12fff1e)
    a.label("ok");a.tail()
    return a.done()
def restore(reg):
    a=Arm()
    for f in STATIONS:a.compare(f);a.branch(0,"ok")
    a.emit(movw(0,928))
    a.label("ok");a.emit(strh(reg));a.tail()
    return a.done()
def step():
    a=Arm();a.emit(0xe3540000);a.branch(4,"down") # MI: negative step
    for f in STATIONS:a.compare(f);a.branch(9,"set") # LS: r0 <= candidate
    a.emit(movw(12,STATIONS[0]));a.branch(14,"set")
    a.label("down")
    for f in reversed(STATIONS):a.compare(f);a.branch(2,"set") # HS: r0 >= candidate
    a.emit(movw(12,STATIONS[-1]))
    a.label("set");a.emit(0xe1a0000c,strh(7));a.tail()
    return a.done()
def blx(src,dst):
    n=dst-((src+4)&~3)
    if n%4 or not -(1<<24)<=n<(1<<24):raise ValueError("BLX range/alignment")
    v=n&0x1ffffff;s=(v>>24)&1;i1=(v>>23)&1;i2=(v>>22)&1
    j1=1^i1^s;j2=1^i2^s
    return struct.pack("<HH",0xf000|(s<<10)|((v>>12)&1023),0xc000|(j1<<13)|(j2<<11)|((v>>1)&0x7fe))
def decode_blx(src,raw):
    h1,h2=struct.unpack("<HH",raw)
    if h1&0xf800!=0xf000 or h2&0xd001!=0xc000:raise ValueError("Not BLX")
    s=(h1>>10)&1;i1=1^((h2>>13)&1)^s;i2=1^((h2>>11)&1)^s
    n=(s<<24)|(i1<<23)|(i2<<22)|((h1&1023)<<12)|((h2&0x7fe)<<1)
    if s:n-=1<<25
    return ((src+4)&~3)+n
def simulate(code,f,direction=1):
    """Restricted independent interpreter for the generated ARM subset."""
    words=list(struct.unpack("<"+"I"*(len(code)//4),code));regs=[0]*16
    regs[0]=f;regs[4]=direction&0xffffffff
    z=c=n=False;pc=0;stored=None
    for _ in range(100):
        w=words[pc];pc+=1
        if w&0x0e000000==0x0a000000:
            cond=w>>28
            do={0:z,2:c,4:n,9:(not c or z),14:True}[cond]
            if do:
                disp=w&0xffffff
                if disp&0x800000:disp-=1<<24
                pc+=disp+1
        elif w&0xfff00000==0xe3000000:
            regs[(w>>12)&15]=((w>>4)&0xf000)|(w&0xfff)
        elif w==0xe150000c:
            z=regs[0]==regs[12];c=regs[0]>=regs[12];n=bool((regs[0]-regs[12])&0x80000000)
        elif w==0xe3540000:
            z=regs[4]==0;c=True;n=bool(regs[4]&0x80000000)
        elif w==0xe3a000ff:regs[0]=255
        elif w==0xe12fff1e:return ("reject",regs[0],stored)
        elif w==0xe51ff004:
            assert words[pc]==TARGET
            return ("tune",regs[0],stored)
        elif w==0xe1a0000c:regs[0]=regs[12]
        elif w&0xfff0ffff==0xe1c000b4:stored=regs[0]
        else:raise ValueError(hex(w))
    raise ValueError("Unexpected flow")
def verify_policy():
    g=gate();r=restore(4);s=step()
    for f in range(65536):
        result=simulate(g,f)
        assert result[:2]==(("tune",f) if f in STATIONS else ("reject",255))
        chosen=f if f in STATIONS else 928
        assert simulate(r,f)==("tune",chosen,chosen)
        for direction in (-1,1):
            x=simulate(s,f,direction);expected=(next((v for v in STATIONS if v>=f),STATIONS[0]) if direction>0 else next((v for v in reversed(STATIONS) if v<=f),STATIONS[-1]))
            assert x==("tune",expected,expected)
def build(source,dest):
    raw=Path(source).read_bytes()
    if hashlib.sha256(raw).hexdigest()!=SOURCE_SHA:raise ValueError("Only exact original full edition is supported")
    if Path(dest).exists():raise ValueError("Refusing to replace an existing file")
    p=0x84c+5*0xa14;size,off=(struct.unpack_from("<I",raw,p+i)[0] for i in (0x604,0x610))
    if size!=0xfff000 or off!=0xec0d8:raise ValueError("Unexpected UserImg")
    data=bytearray(raw);pos=CAVE;changes=[]
    def get(a,n):return data[off+a-BASE:off+a-BASE+n]
    def put(a,old,new):
        if len(old)!=len(new) or get(a,len(old))!=old:raise ValueError("Expected bytes mismatch")
        start=off+a-BASE
        data[start:start+len(new)]=new;changes.append((a,len(new)))
    def place(code):
        nonlocal pos
        addr=pos
        put(addr,bytes(len(code)),code)
        pos+=len(code)
        return addr
    gate_addr=place(gate())
    seek_addr=place(struct.pack("<II",0xe3a000ff,0xe12fff1e))
    r4=place(restore(4));r5=place(restore(5));step_addr=place(step())
    # Known shared manual tuner and hardware seek veneers.
    put(0x885f3f34,bytes.fromhex("04f01fe53117e780"),struct.pack("<II",0xe51ff004,gate_addr))
    put(0x88b58348,bytes.fromhex("04f01fe58b17e780"),struct.pack("<II",0xe51ff004,seek_addr))
    for call,dst in [(0x88b5d036,r5),(0x88b5d6b2,r4),(0x88b21a74,r4),(0x88b5d974,step_addr)]:
        old=get(call,4)
        if decode_blx(call,old)!=0x885f3f34:raise ValueError("Unexpected call target")
        new=blx(call,dst);assert decode_blx(call,new)==dst
        put(call,old,new)
    struct.pack_into("<H",data,2120,crc16(data[:2120]))
    struct.pack_into("<H",data,2122,crc16(memoryview(data)[2124:]))
    assert len(data)==len(raw)
    # No changes may escape the exact UserImg ranges or PAC CRC fields.
    allowed={i for a,n in changes for i in range(off+a-BASE,off+a-BASE+n)}|set(range(2120,2124))
    actual={i for i,(a,b) in enumerate(zip(raw,data)) if a!=b}
    assert actual<=allowed
    Path(dest).write_bytes(data)
    return changes,len(actual),hashlib.sha256(data).hexdigest()
if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("source");p.add_argument("dest");p.add_argument("--experimental",action="store_true",required=True);args=p.parse_args()
    verify_policy()
    print(build(args.source,args.dest))
    print("EXPERIMENTAL ONLY; NOT RELEASE-READY OR HARDWARE TESTED")
