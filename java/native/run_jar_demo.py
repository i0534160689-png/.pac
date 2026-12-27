#!/usr/bin/env python3
"""Host-only experimental execution of a single static ()I method from a JAR.
No objects, calls, Java library, MIDlet lifecycle, or device firmware integration.
"""
import argparse
import ctypes
import struct
import zipfile
from pathlib import Path

class Cursor:
    def __init__(self, data):
        self.data=memoryview(data)
        self.pos=0
    def take(self,n):
        if n<0 or n>len(self.data)-self.pos:
            raise ValueError('Truncated class')
        a=self.data[self.pos:self.pos+n]
        self.pos+=n
        return a
    def u1(self): return self.take(1)[0]
    def u2(self): return int.from_bytes(self.take(2),'big')
    def u4(self): return int.from_bytes(self.take(4),'big')

def method_code(data,name):
    c=Cursor(data)
    if c.u4()!=0xcafebabe: raise ValueError('Bad class magic')
    c.u2()
    if not 45<=c.u2()<=48: raise ValueError('Unsupported class version')
    count=c.u2()
    if not count or count>4096: raise ValueError('Constant pool limit')
    pool={}
    i=1
    while i<count:
        t=c.u1()
        if t==1: pool[i]=bytes(c.take(c.u2()))
        elif t in (3,4,9,10,11,12): c.take(4)
        elif t in (5,6):
            c.take(8); i+=1
            if i>=count: raise ValueError('Invalid double-slot constant')
        elif t in (7,8): c.take(2)
        else: raise ValueError('Unsupported constant pool tag')
        i+=1
    c.take(6)
    c.take(2*c.u2())
    def attributes():
        n=c.u2()
        for _ in range(n):
            key=c.u2()
            if key not in pool: raise ValueError('Invalid attribute name')
            yield pool[key],c.take(c.u4())
    for _ in range(c.u2()):
        c.take(6)
        for _ in attributes(): pass
    chosen=None
    for _ in range(c.u2()):
        flags,key,desc=c.u2(),c.u2(),c.u2()
        for attr,value in attributes():
            if pool.get(key)==name.encode('ascii') and pool.get(desc)==b'()I' and flags&8 and attr==b'Code':
                if chosen is not None: raise ValueError('Duplicate method')
                x=Cursor(value)
                stack,locals_=x.u2(),x.u2()
                code=bytes(x.take(x.u4()))
                if x.u2(): raise ValueError('Exception handlers unsupported')
                for _ in range(x.u2()):
                    x.u2();x.take(x.u4())
                if x.pos!=len(x.data): raise ValueError('Trailing Code bytes')
                chosen=(stack,locals_,code)
    for _ in attributes(): pass
    if c.pos!=len(c.data) or chosen is None: raise ValueError('Invalid class or method not found')
    return chosen

def run(jar,class_name,method,library):
    if Path(jar).stat().st_size>16*1024*1024: raise ValueError('JAR too large')
    with zipfile.ZipFile(jar) as z:
        entry=class_name.replace('.','/')+'.class'
        matches=[i for i in z.infolist() if i.filename==entry]
        if len(matches)!=1 or matches[0].file_size>256*1024: raise ValueError('Missing, duplicate or oversized class')
        stack,locals_,code=method_code(z.read(matches[0]),method)
    vm=ctypes.CDLL(str(Path(library).resolve())).v2000_run_int
    vm.argtypes=[ctypes.POINTER(ctypes.c_uint8),ctypes.c_size_t,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint32,ctypes.POINTER(ctypes.c_uint32)]
    vm.restype=ctypes.c_int
    buf=(ctypes.c_uint8*len(code)).from_buffer_copy(code)
    result=ctypes.c_uint32()
    status=vm(buf,len(code),stack,locals_,10000,ctypes.byref(result))
    if status: raise ValueError('VM rejected method: '+str(status))
    return ctypes.c_int32(result.value).value

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('jar');p.add_argument('class_name');p.add_argument('method')
    p.add_argument('--library',default='./libv2000vm.so')
    a=p.parse_args()
    print(run(a.jar,a.class_name,a.method,a.library))
