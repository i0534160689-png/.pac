#!/usr/bin/env python3
"""Read-only PAC inspection and comparison for UNIWA V2000 / UMS9117."""
import argparse
import hashlib
import json
import struct
from pathlib import Path

HEADER = 0x84C
ENTRY = 0xA14

def u32(data, off):
    return struct.unpack_from("<I", data, off)[0]

def name(data, start, end):
    return data[start:end].decode("utf-16le", errors="replace").split("\0", 1)[0]

# Reflected CRC-16, polynomial A001, initial value zero.
def crc_table():
    out = []
    for i in range(256):
        for _ in range(8):
            i = (i >> 1) ^ (0xA001 if i & 1 else 0)
        out.append(i)
    return out

TABLE = crc_table()
def crc16(data):
    crc = 0
    for b in data:
        crc = (crc >> 8) ^ TABLE[(crc ^ b) & 255]
    return crc

def inspect(path):
    data = Path(path).read_bytes()
    if len(data) < HEADER or name(data, 0, 48) != "BP_R1.0.0":
        raise ValueError("Unsupported PAC header")
    if u32(data, 48) != len(data):
        raise ValueError("Declared length does not match file")
    count, start = struct.unpack_from("<II", data, 0x434)
    if count > 4096 or start != HEADER or start + count * ENTRY > len(data):
        raise ValueError("Invalid/unsupported partition table")
    if u32(data, 2116) != 0xFFFAFFFA:
        raise ValueError("Unexpected PAC magic")
    result = {"file":str(path), "size":len(data), "sha256":hashlib.sha256(data).hexdigest(),
              "platform":name(data, 0x34, 0x234), "version":name(data, 0x234, 0x434),
              "crc1_ok":crc16(data[:2120]) == struct.unpack_from("<H",data,2120)[0],
              "crc2_ok":crc16(memoryview(data)[2124:]) == struct.unpack_from("<H",data,2122)[0],
              "partitions":[]}
    ranges = []
    for i in range(count):
        p = start + i * ENTRY
        if u32(data,p) != ENTRY:
            raise ValueError("Unexpected partition entry size")
        label = name(data,p+4,p+516)
        filename = name(data,p+516,p+1028)
        size, offset = u32(data,p+0x604), u32(data,p+0x610)
        if size and (offset < start + count*ENTRY or offset + size > len(data)):
            raise ValueError("Partition outside valid payload")
        blob = data[offset:offset+size] if size else b""
        if size:
            ranges.append((offset,offset+size))
        item = {"index":i,"name":label,"filename":filename,"size":size,
                "sha256":hashlib.sha256(blob).hexdigest() if size else None}
        if label in ("UserImg","MMIRes"):
            low = blob.lower()
            item["text_markers"] = {q:low.count(q.lower().encode()) +
                                     low.count(q.lower().encode("utf-16le"))
                                     for q in ("MIDP","CLDC","J2ME","Java","JAR","GPS","GNSS")}
        result["partitions"].append(item)
    ranges.sort()
    if any(a[1] > b[0] for a,b in zip(ranges,ranges[1:])):
        raise ValueError("Overlapping partitions")
    return result

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("pac", nargs="+", type=Path)
    args = ap.parse_args()
    results = [inspect(p) for p in args.pac]
    print(json.dumps(results, ensure_ascii=False, indent=2))

if __name__ == "__main__":
    main()
