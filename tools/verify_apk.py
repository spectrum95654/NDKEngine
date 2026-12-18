"""Check prototype payload shape and ELF machine; not a signing or runtime test."""
import sys, zipfile, struct, re, subprocess
from pathlib import Path
with zipfile.ZipFile(sys.argv[1]) as z:
    assert z.testzip() is None
    libs = [n for n in z.namelist() if n.startswith("lib/") and n.endswith(".so")]
    assert libs == ["lib/arm64-v8a/libndkstudio.so"], libs
    b = z.read(libs[0])
    assert b[:6] == b"\x7fELF\x02\x01"
    assert struct.unpack_from("<H", b, 18)[0] == 183, "Not AArch64"
    assert not any(n.lower().endswith(".dex") for n in z.namelist()), "Unexpected managed bytecode"
    assert len(z.namelist()) == len(set(z.namelist())), "Duplicate entries"
    if len(sys.argv)>2:
        tools=Path(sys.argv[2])
        manifest=subprocess.check_output([str(tools/"aapt"),"dump","xmltree",sys.argv[1],"AndroidManifest.xml"],text=True)
        assert re.search(r"android:hasCode\([^\n]*?\)=\(type 0x12\)0x0\s*$",manifest,re.M), "Expected hasCode=false"
        assert '"android.app.NativeActivity"' in manifest, "NativeActivity missing"
        assert '"com.abelelias.ndkengine.studio"' in manifest, "Unexpected package"
        assert "PlatformActivity" not in manifest, "Old Java activity"
    # Check PT_LOAD alignment in ELF64. APK entry alignment/signature separate.
    phoff = struct.unpack_from("<Q", b, 32)[0]
    phentsize, phnum = struct.unpack_from("<HH", b, 54)
    loads = []
    for i in range(phnum):
        ph = struct.unpack_from("<IIQQQQQQ", b, phoff + i*phentsize)
        if ph[0] == 1:
            loads.append(ph[-1])
    assert loads and min(loads) >= 16384, loads
    print("PASS: ARM64-only native APK, ELF load alignment >=16 KiB")
