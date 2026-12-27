import struct
import tempfile
import unittest
import zipfile
from pathlib import Path
from run_jar_demo import run,method_code
p=lambda *v:struct.pack('>'+'H'*len(v),*v)
def utf(s):
    b=s.encode('ascii')
    return b'\x01'+p(len(b))+b
def class_bytes():
    cp=utf('Demo')+b'\x07'+p(1)+utf('java/lang/Object')+b'\x07'+p(3)+utf('answer')+utf('()I')+utf('Code')
    code=bytes([0x10,40,0x05,0x60,0xac])
    body=p(2,0)+struct.pack('>I',len(code))+code+p(0,0)
    return struct.pack('>I',0xcafebabe)+p(0,46,8)+cp+p(0x21,2,4,0,0,1,0x9,5,6,1,7)+struct.pack('>I',len(body))+body+p(0)
class Tests(unittest.TestCase):
    def test_jar(self):
        with tempfile.TemporaryDirectory() as d:
            jar=Path(d)/'demo.jar'
            with zipfile.ZipFile(jar,'w',compression=zipfile.ZIP_DEFLATED) as z:
                z.writestr('Demo.class',class_bytes())
            self.assertEqual(run(jar,'Demo','answer','./libv2000vm.so'),42)
    def test_truncated(self):
        data=class_bytes()
        for n in range(len(data)):
            with self.assertRaises(ValueError):method_code(data[:n],'answer')
    def test_wrong_method(self):
        with self.assertRaises(ValueError):method_code(class_bytes(),'missing')
if __name__=='__main__':unittest.main()
