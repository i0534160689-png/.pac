"""Generate a tiny self-contained original stored-JAR fixture for C tests."""
from io import BytesIO
from zipfile import ZipFile, ZIP_STORED, ZipInfo
from test_jar_demo import class_bytes
b=BytesIO()
with ZipFile(b,'w',compression=ZIP_STORED) as z:
    z.writestr(ZipInfo('Demo.class',date_time=(2000,1,1,0,0,0)),class_bytes())
print('static const unsigned char fixture[] = {')
for i in range(0,len(b.getvalue()),16):
    print('  '+','.join(str(v) for v in b.getvalue()[i:i+16])+',')
print('};')
