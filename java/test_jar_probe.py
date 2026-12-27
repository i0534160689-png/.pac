import tempfile
import unittest
import zipfile
from pathlib import Path
from jar_probe import probe

MANIFEST = 'Manifest-Version: 1.0\nMIDlet-1: Demo, , demo.Main\nMicroEdition-Profile: MIDP-2.0\nMicroEdition-Configuration: CLDC-1.1\n\n'
# Synthetic header only; the probe intentionally cannot certify bytecode validity.
HEADER = bytes.fromhex('cafebabe0000002e0001')

class ProbeTests(unittest.TestCase):
    def run_probe(self, manifest=MANIFEST, entries=None):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / 'demo.jar'
            with zipfile.ZipFile(p, 'w') as z:
                z.writestr('META-INF/MANIFEST.MF', manifest)
                for k, v in (entries if entries is not None else {'demo/Main.class': HEADER}).items():
                    z.writestr(k, v)
            return probe(p)
    def test_candidate(self):
        r = self.run_probe()
        self.assertTrue(r['screening_pass'])
        self.assertEqual(r['device_compatibility'], 'UNVERIFIED')
    def test_missing_entry(self):
        self.assertFalse(self.run_probe(entries={})['screening_pass'])
    def test_invalid_header(self):
        self.assertFalse(self.run_probe(entries={'demo/Main.class': b'bad'})['screening_pass'])
    def test_modern_class(self):
        self.assertFalse(self.run_probe(entries={'demo/Main.class': bytes.fromhex('cafebabe0000003d0001')})['screening_pass'])
    def test_network_marker(self):
        self.assertTrue(self.run_probe(entries={'demo/Main.class': HEADER + b'javax/microedition/io/Connector'})['potential_network_api'])
    def test_traversal(self):
        with self.assertRaises(ValueError):
            self.run_probe(entries={'../escape.class': HEADER})
    def test_duplicate_manifest_field(self):
        with self.assertRaises(ValueError):
            self.run_probe(manifest=MANIFEST.replace('MIDlet-1:', 'MIDlet-1: X, , X\nMIDlet-1:'))
    def test_oversized(self):
        with self.assertRaises(ValueError):
            self.run_probe(entries={'demo/Main.class': b'x' * (4 * 1024 * 1024 + 1)})

if __name__ == '__main__':
    unittest.main()
