# SPDX-License-Identifier: CC0-1.0
"""Verify a freshly built native OpenCPN module and package it for local import."""

import gzip
import hashlib
import io
from pathlib import Path
import re
import subprocess
import sys
import tarfile
import xml.etree.ElementTree as ET


def check(condition, message):
    if not condition:
        raise SystemExit(message)


def exports(path):
    output = subprocess.check_output(["nm", "-D", "--defined-only", path], text=True)
    return {row.split()[-1].split("@")[0] for row in output.splitlines() if row.strip()}


def verify_elf(host, shared):
    for path in (host, shared):
        header = path.read_bytes()[:20]
        check(header[:6] == b"\x7fELF\x02\x01" and header[18:20] == b"\xb7\x00",
              f"Expected a little-endian 64-bit AArch64 ELF: {path}")
    check(shared.name == "libsendtozeus_pi.so", "Unexpected plugin filename")
    check({"create_pi", "destroy_pi"} <= exports(shared), "Missing plugin entry points")
    libs = subprocess.check_output(["ldd", "-r", shared], stderr=subprocess.STDOUT, text=True)
    check("not found" not in libs, libs)
    needed = set(re.findall(r"undefined symbol:\s+(\S+)", libs))
    missing = needed - exports(host)
    check(not missing, "Symbols unavailable in host: " + ", ".join(sorted(missing)))
    print(f"Native dependencies present. {len(needed)} host symbols verified.")


def make_archive(shared, out):
    metadata = Path(__file__).with_name("metadata.xml").read_bytes()
    xml = ET.fromstring(metadata)
    check(xml.findtext("open-source") == "true", "Expected open-source metadata")
    values = {key: xml.findtext(key) for key in
              ("name", "version", "api-version", "target", "target-version", "target-arch")}
    check(list(values.values()) == ["SendToZeus", "0.1.5", "1.20", "debian-arm64", "12", "arm64"],
          f"Unexpected metadata: {values}")
    source = (Path(__file__).parent.parent / "src/plugin.cpp").read_text(encoding="utf-8")
    for field, part in zip(("Major", "Minor", "Patch"), values["version"].split(".")):
        check(re.search(rf"GetPlugInVersion{field}\s*\(\s*\)\s*override\s*\{{\s*return\s+{part}\s*;",
                        source), f"Source and metadata differ: GetPlugInVersion{field}")
    prefix = f"{values['name']}-{values['version']}_debian-arm64-12-arm64"
    files = {f"{prefix}/metadata.xml": metadata,
             f"{prefix}/lib/opencpn/{shared.name}": shared.read_bytes()}
    raw = io.BytesIO()
    with tarfile.open(fileobj=raw, mode="w", format=tarfile.USTAR_FORMAT) as tar:
        for name, data in files.items():
            item = tarfile.TarInfo(name)
            item.mode = 0o755 if name.endswith(".so") else 0o644
            item.size = len(data)
            tar.addfile(item, io.BytesIO(data))
    payload = gzip.compress(raw.getvalue(), mtime=0)
    with tarfile.open(fileobj=io.BytesIO(payload), mode="r:gz") as tar:
        check(tar.getnames() == list(files), "Unexpected archive entries")
        for name, data in files.items():
            check(tar.extractfile(name).read() == data, "Archive mismatch: " + name)
    destination = out / (prefix + ".tar.gz")
    with destination.open("xb") as target:
        target.write(payload)
    check(destination.read_bytes() == payload, "Output mismatch")
    print(hashlib.sha256(payload).hexdigest(), destination)


if __name__ == "__main__":
    host, so, output = map(Path, sys.argv[1:])
    verify_elf(host, so)
    make_archive(so, output)
