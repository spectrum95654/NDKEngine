#!/usr/bin/env python3
"""Remove only verified generated resource classes from an unsigned Studio APK."""
import copy
import re
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

ALLOWED = {"Lcom/abelelias/ndkengine/studio/R;",
           "Lcom/abelelias/ndkengine/studio/R$style;"}

def require(ok, msg):
    if not ok:
        raise RuntimeError(msg)

def run(*args):
    return subprocess.check_output([str(x) for x in args], text=True)

def clean(src, dst, tools):
    src, dst, tools = map(Path, (src, dst, tools))
    # A hasCode=true APK must never be stripped.
    manifest = run(tools / 'aapt', 'dump', 'xmltree', src, 'AndroidManifest.xml')
    require(re.search(r'android:hasCode\([^\n]*?\)=\(type 0x12\)0x0\s*$', manifest, re.M),
            'Compiled manifest must declare hasCode=false')
    require('"android.app.NativeActivity"' in manifest, 'NativeActivity missing')
    require('"com.abelelias.ndkengine.studio"' in manifest, 'Unexpected package')
    with tempfile.TemporaryDirectory(dir=dst.parent) as tmp:
        tmp = Path(tmp)
        raw, aligned = tmp / 'raw.apk', tmp / 'aligned.apk'
        with zipfile.ZipFile(src) as z:
            names = z.namelist()
            require(len(names) == len(set(names)), 'Duplicate ZIP entries')
            require(not any(re.fullmatch(r'META-INF/(?:MANIFEST\.MF|[^/]+\.(?:SF|RSA|DSA|EC))', n, re.I) for n in names),
                    'Expected an unsigned APK, not a signed APK')
            # A v2/v3 signature has an APK Signing Block just before the central directory.
            with src.open('rb') as f:
                if z.start_dir >= 16:
                    f.seek(z.start_dir - 16)
                    require(f.read(16) != b'APK Sig Block 42', 'Expected unsigned APK')
            dexes = [n for n in names if n.lower().endswith('.dex')]
            for n in dexes:
                require(re.fullmatch(r'classes(?:[0-9]+)?\.dex', n), f'Unexpected DEX path: {n}')
                d = tmp / 'input.dex'
                d.write_bytes(z.read(n))
                out = run(tools / 'dexdump', d)
                classes = set(re.findall(r"Class descriptor\s*:\s*'([^']+)'", out))
                require(classes and classes <= ALLOWED, f'Unexpected or unreadable DEX classes: {classes}')
                print(f'Removing {n}: {sorted(classes)}')
            with zipfile.ZipFile(raw, 'w') as w:
                for info in z.infolist():
                    if info.filename in dexes:
                        continue
                    entry = copy.copy(info)
                    entry.extra = b''  # zipalign regenerates padding
                    w.writestr(entry, z.read(info))
            subprocess.run([str(tools / 'zipalign'), '-P', '16', '-f', '4', str(raw), str(aligned)], check=True)
            subprocess.run([str(tools / 'zipalign'), '-c', '-P', '16', '4', str(aligned)], check=True)
            with zipfile.ZipFile(aligned) as w:
                require(set(w.namelist()) == set(names) - set(dexes), 'Unexpected payload change')
                for n in w.namelist():
                    require(w.read(n) == z.read(n), f'Payload changed: {n}')
        aligned.replace(dst)
    print(f'Native-only APK: {dst} ({dst.stat().st_size} bytes)')

if __name__ == '__main__':
    if len(sys.argv) != 4:
        raise SystemExit('Usage: strip_resource_dex.py INPUT.apk OUTPUT.apk BUILD_TOOLS_DIR')
    clean(*sys.argv[1:])
