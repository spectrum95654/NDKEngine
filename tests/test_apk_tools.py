#!/usr/bin/env python3
"""Synthetic packaging tests. Fake build-tools are not Android SDK validation."""
import contextlib
import io
import runpy
import shutil
from unittest.mock import patch
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
import zipfile

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = '''A: package="com.abelelias.ndkengine.studio" (Raw: "com.abelelias.ndkengine.studio")
  A: android:hasCode(0x0101000c)=(type 0x12)0x0
    A: android:name(0x01010003)="android.app.NativeActivity" (Raw: "android.app.NativeActivity")
'''

class Packaging(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.tools = self.root / 'tools'
        self.tools.mkdir()
        self.src, self.dst = self.root/'input.apk', self.root/'output.apk'
        self.fake('aapt', f'print({MANIFEST!r})')
        self.fake('dexdump', 'import pathlib,sys\nprint("Class descriptor  : \'"+pathlib.Path(sys.argv[1]).read_text()+"\'")')
        self.fake('zipalign', 'import sys,shutil\nif "-f" in sys.argv: shutil.copyfile(sys.argv[-2],sys.argv[-1])')

    def fake(self, name, code):
        p = self.tools/name
        p.write_text('#!/usr/bin/env python3\n'+code+'\n')
        p.chmod(0o755)

    def fixture(self, entries=(), machine=183, alignment=16384):
        b = bytearray(64+56)
        b[:6] = b'\x7fELF\x02\x01'
        struct.pack_into('<H',b,18,machine)
        struct.pack_into('<Q',b,32,64)
        struct.pack_into('<HH',b,54,56,1)
        struct.pack_into('<IIQQQQQQ',b,64,1,0,0,0,0,0,0,alignment)
        with zipfile.ZipFile(self.src,'w') as z:
            z.writestr('AndroidManifest.xml',b'synthetic')
            z.writestr('lib/arm64-v8a/libndkstudio.so',b)
            for n,v in entries: z.writestr(n,v)

    def invoke(self, script, *args, ok=True):
        def check_output(argv, **kwargs):
            name = Path(argv[0]).name
            if name == 'aapt':
                # Extract the fixture printed by fake aapt, without starting a subprocess.
                namespace = {}
                out = io.StringIO()
                with contextlib.redirect_stdout(out):
                    exec((self.tools/'aapt').read_text(),namespace)
                return out.getvalue()
            if name == 'dexdump': return "Class descriptor  : '"+Path(argv[1]).read_text()+"'"
            raise AssertionError(f'Unexpected fake command: {argv}')
        def run(argv, **kwargs):
            if Path(argv[0]).name != 'zipalign': raise AssertionError(f'Unexpected fake command: {argv}')
            if '-f' in argv: shutil.copyfile(argv[-2],argv[-1])
        with patch.object(sys,'argv',[str(ROOT/'tools'/script),*map(str,args)]), patch.object(subprocess,'check_output',check_output), patch.object(subprocess,'run',run), contextlib.redirect_stdout(io.StringIO()):
            if ok: runpy.run_path(str(ROOT/'tools'/script),run_name='__main__')
            else:
                with self.assertRaises((AssertionError,RuntimeError)): runpy.run_path(str(ROOT/'tools'/script),run_name='__main__')

    def strip(self, ok=True):
        self.invoke('strip_resource_dex.py',self.src,self.dst,self.tools,ok=ok)
    def verify(self, p=None, ok=True):
        self.invoke('verify_apk.py',p or self.src,self.tools,ok=ok)

    def test_native(self):
        self.fixture();self.strip();self.verify(self.dst)
    def test_resource_dex_removed(self):
        self.fixture([('classes.dex','Lcom/abelelias/ndkengine/studio/R;'),('classes2.dex','Lcom/abelelias/ndkengine/studio/R$style;')])
        self.strip();self.verify(self.dst)
        with zipfile.ZipFile(self.src) as a, zipfile.ZipFile(self.dst) as b:
            self.assertEqual(set(b.namelist()),set(a.namelist())-{'classes.dex','classes2.dex'})
            for n in b.namelist(): self.assertEqual(a.read(n),b.read(n))
    def test_custom_dex_rejected(self):
        self.fixture([('classes.dex','Lcom/abelelias/ndkengine/PlatformActivity;')]);self.strip(False);self.verify(ok=False)
        self.assertFalse(self.dst.exists())
    def test_nested_dex_rejected(self):
        self.fixture([('assets/payload.DEX','x')]);self.strip(False);self.verify(ok=False)
    def test_hascode_true_rejected(self):
        self.fixture();self.fake('aapt',f'print({MANIFEST.replace("0x12)0x0","0x12)0xffffffff")!r})');self.strip(False);self.verify(ok=False)
    def test_wrong_activity_rejected(self):
        self.fixture();self.fake('aapt',f'print({MANIFEST.replace("android.app.NativeActivity","com.abelelias.ndkengine.PlatformActivity")!r})');self.strip(False);self.verify(ok=False)
    def test_signed_input_rejected(self):
        self.fixture([('META-INF/OLD.RSA','signature')]);self.strip(False)
    def test_wrong_machine_rejected(self):
        self.fixture(machine=62);self.verify(ok=False)
    def test_wrong_alignment_rejected(self):
        self.fixture(alignment=4096);self.verify(ok=False)

if __name__=='__main__': unittest.main(verbosity=2)
