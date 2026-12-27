#!/usr/bin/env python3
"""Read-only Java ME JAR screening; does not execute or install applications."""
import argparse
import json
import re
import struct
import zipfile
from pathlib import Path, PurePosixPath

MAX_ARCHIVE = 16 * 1024 * 1024
MAX_UNPACKED = 32 * 1024 * 1024
MAX_ENTRY = 4 * 1024 * 1024
MAX_ENTRIES = 4096
API_PREFIXES = (b'javax/microedition/io/', b'javax/microedition/lcdui/',
                b'javax/microedition/rms/', b'javax/microedition/media/',
                b'javax/microedition/location/', b'javax/bluetooth/',
                b'java/net/', b'java/awt/', b'com/nokia/mid/')

def fields(data):
    result = {}
    lines = []
    for line in data.decode('utf-8', 'strict').splitlines():
        if not line:
            break  # only the main manifest section
        if line.startswith(' '):
            if not lines:
                raise ValueError('Manifest continuation without field')
            lines[-1] += line[1:]
        else:
            lines.append(line)
    for line in lines:
        key, sep, value = line.partition(':')
        key = key.lower()
        if not sep or not key or key in result:
            raise ValueError('Malformed or duplicate manifest field')
        result[key] = value.strip()
    return result

def probe(path):
    path = Path(path)
    if path.stat().st_size > MAX_ARCHIVE:
        raise ValueError('Archive exceeds screening limit')
    with zipfile.ZipFile(path) as z:
        entries = z.infolist()
        if len(entries) > MAX_ENTRIES or sum(i.file_size for i in entries) > MAX_UNPACKED:
            raise ValueError('Archive expands beyond screening limit')
        seen = set()
        for i in entries:
            n = i.filename
            if n in seen or '\\' in n or ':' in n or n.startswith('/') or '..' in PurePosixPath(n).parts:
                raise ValueError('Duplicate or unsafe archive path')
            if i.flag_bits & 1 or i.file_size > MAX_ENTRY:
                raise ValueError('Encrypted or oversized archive member')
            seen.add(n)
        if 'META-INF/MANIFEST.MF' not in seen:
            raise ValueError('Missing Java manifest')
        m = fields(z.read('META-INF/MANIFEST.MF'))
        midlets, problems, api, versions = [], [], set(), set()
        for key, val in m.items():
            if re.fullmatch(r'midlet-[1-9][0-9]*', key):
                parts = [s.strip() for s in val.split(',', 2)]
                if len(parts) != 3 or not parts[0] or not re.fullmatch(r'[\w$]+(?:\.[\w$]+)*', parts[2]):
                    problems.append('Invalid ' + key)
                    continue
                cls = parts[2].replace('.', '/') + '.class'
                midlets.append({'name': parts[0], 'class': parts[2], 'found': cls in seen})
                if cls not in seen:
                    problems.append('Missing entry class: ' + cls)
        if not midlets:
            problems.append('No MIDlet entry')
        if m.get('microedition-profile') not in ('MIDP-1.0', 'MIDP-2.0', 'MIDP-2.1'):
            problems.append('Missing or unsupported MIDP profile')
        if m.get('microedition-configuration') not in ('CLDC-1.0', 'CLDC-1.1'):
            problems.append('Missing or unsupported CLDC configuration')
        for i in entries:
            if i.is_dir():
                continue
            data = z.read(i)  # validates member CRC; never extracts files
            if i.filename.endswith('.class'):
                if len(data) < 10 or data[:4] != b'\xca\xfe\xba\xbe':
                    problems.append('Invalid class header: ' + i.filename)
                    continue
                minor, major = struct.unpack_from('>HH', data, 4)
                versions.add((major, minor))
                if major > 48 or major < 45:
                    problems.append('Class version outside legacy screening range: ' + i.filename)
                api.update(p.decode() for p in API_PREFIXES if p in data)
        permissions = ','.join(m.get(k, '') for k in ('midlet-permissions', 'midlet-permissions-opt'))
        network = any(p in api for p in ('javax/microedition/io/', 'java/net/')) or 'connection' in permissions.lower()
        return {'file': path.name, 'midlets': midlets, 'configuration': m.get('microedition-configuration'),
                'profile': m.get('microedition-profile'), 'class_versions': sorted(versions),
                'api_markers': sorted(api), 'declared_permissions': permissions.strip(','),
                'potential_network_api': network, 'screening_pass': not problems, 'problems': problems,
                'device_compatibility': 'UNVERIFIED', 'runtime_enforcement': 'NOT IMPLEMENTED'}

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('jar', type=Path)
    a = p.parse_args()
    try:
        report = probe(a.jar)
    except (OSError, ValueError, RuntimeError, NotImplementedError, zipfile.BadZipFile) as e:
        p.exit(2, f'Invalid archive: {e}\n')
    print(json.dumps(report, ensure_ascii=False, indent=2))
    return 0 if report['screening_pass'] else 1

if __name__ == '__main__':
    raise SystemExit(main())
