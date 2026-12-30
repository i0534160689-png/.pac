"""Native C archive/class loader tests; Python only supplies an in-memory file callback."""
import ctypes as C
import io
import random
import unittest
import zipfile
from pathlib import Path
from test_jar_demo import class_bytes

READ=C.CFUNCTYPE(C.c_int,C.c_void_p,C.c_uint32,C.POINTER(C.c_uint8),C.c_size_t)
class Archive(C.Structure):
    _fields_=[('ctx',C.c_void_p),('read_at',READ),('size',C.c_uint32)]
LIB=C.CDLL(str(Path(__file__).with_name('libnativejar.so')))
LIB.v2000_jar_read_class.argtypes=[C.POINTER(Archive),C.c_char_p,C.POINTER(C.c_uint8),C.c_size_t,C.POINTER(C.c_size_t)]
LIB.v2000_jar_read_class.restype=C.c_int
LIB.v2000_class_run.argtypes=[C.POINTER(C.c_uint8),C.c_size_t,C.c_char_p,C.c_uint32,C.POINTER(C.c_uint32)]
LIB.v2000_class_run.restype=C.c_int
def archive_bytes(compression=zipfile.ZIP_STORED,comment=b''):
    f=io.BytesIO()
    with zipfile.ZipFile(f,'w',compression=compression) as z:
        z.writestr('Demo.class',class_bytes())
        z.comment=comment
    return f.getvalue()
def read_class(raw,entry=b'Demo.class',capacity=65535):
    @READ
    def read(_,off,dst,n):
        if off+n>len(raw):return -1
        C.memmove(dst,raw[off:off+n],n);return 0
    a=Archive(None,read,len(raw));buf=(C.c_uint8*capacity)();used=C.c_size_t()
    status=LIB.v2000_jar_read_class(C.byref(a),entry,buf,capacity,C.byref(used))
    return status,bytes(buf[:used.value])
def run(data,method=b'answer'):
    a=(C.c_uint8*len(data)).from_buffer_copy(data);out=C.c_uint32()
    status=LIB.v2000_class_run(a,len(data),method,10000,C.byref(out))
    return status,out.value
class NativeTests(unittest.TestCase):
    def test_actual_jar(self):
        status,data=read_class(archive_bytes())
        self.assertEqual(status,0);self.assertEqual(run(data),(0,42))
    def test_comment(self):
        self.assertEqual(read_class(archive_bytes(comment=b'hello'))[0],0)
    def test_deflated(self):
        status,data=read_class(archive_bytes(zipfile.ZIP_DEFLATED))
        self.assertEqual(status,0);self.assertEqual(run(data),(0,42))
    def test_deflate_matrix(self):
        rng=random.Random(84)
        for data in (b'',b'x',bytes(range(256))*200,b'hello world '*4000,
                     rng.randbytes(60000),b'a'*65535):
            for level in (0,1,6,9):
                f=io.BytesIO()
                with zipfile.ZipFile(f,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=level) as z:
                    z.writestr('Demo.class',data)
                self.assertEqual(read_class(f.getvalue()),(0,data))
    def test_deflate_corruption(self):
        base=archive_bytes(zipfile.ZIP_DEFLATED)
        rng=random.Random(99)
        for _ in range(300):
            raw=bytearray(base)
            for i in range(rng.randint(1,5)):raw[rng.randrange(len(raw))]^=rng.randrange(1,256)
            status,data=read_class(bytes(raw))
            if status==0:self.assertEqual(data,class_bytes())
    def test_missing_entry(self):
        self.assertEqual(read_class(archive_bytes(),b'Wrong.class')[0],-12)
    def test_capacity(self):
        self.assertEqual(read_class(archive_bytes(),capacity=16)[0],-13)
    def test_crc(self):
        raw=bytearray(archive_bytes());raw[raw.index(b'\xca\xfe\xba\xbe')+1]^=1
        self.assertEqual(read_class(bytes(raw))[0],-10)
    def test_truncation(self):
        raw=archive_bytes()
        for n in range(len(raw)):
            self.assertNotEqual(read_class(raw[:n])[0],0)
        raw=class_bytes()
        for n in range(len(raw)):
            self.assertNotEqual(run(raw[:n])[0],0)
    def test_missing_method(self):
        self.assertEqual(run(class_bytes(),b'missing')[0],-12)
    def test_mutation_smoke(self):
        rng=random.Random(42);raw=class_bytes()
        for _ in range(1000):
            m=bytearray(raw)
            for i in range(rng.randint(1,5)):m[rng.randrange(len(m))]^=rng.randrange(1,256)
            run(bytes(m))
if __name__=='__main__':unittest.main()
