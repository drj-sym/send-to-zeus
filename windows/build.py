# SPDX-License-Identifier: CC0-1.0
"""Build the OpenCPN 5.14.2 x86 plugin on Windows. Do not touch the live app."""
import argparse
import hashlib
import io
import os
from pathlib import Path
import struct
import subprocess
import tarfile
import tempfile
import xml.etree.ElementTree as ET

HERE = Path(__file__).resolve().parent
VERSION = "0.1.5"
DLL = "sendtozeus_pi.dll"
NAME = f"SendToZeus-{VERSION}-msvc-wx32-10-x86"


class PE:
    """Read the PE32 names needed to check the DLL against this OpenCPN host."""
    def __init__(self, path):
        self.b = path.read_bytes()
        pe = self.u32(60)
        if self.b[pe:pe+6] != b"PE\0\0L\x01" or self.u16(pe+24) != 0x10b:
            raise ValueError(f"{path}: x86 PE32 expected")
        start = pe+24+self.u16(pe+20)
        self.sections = [struct.unpack_from("<III", self.b, start+i*40+12)
                         for i in range(self.u16(pe+6))]
        self.exports_rva, _, self.imports_rva = struct.unpack_from("<III", self.b, pe+120)

    def u16(self, offset):
        return struct.unpack_from("<H", self.b, offset)[0]

    def u32(self, offset):
        return struct.unpack_from("<I", self.b, offset)[0]

    def offset(self, rva):
        for addr, length, offset in self.sections:
            if addr <= rva < addr+length:
                return offset+rva-addr
        raise ValueError(f"Unknown RVA {rva}")

    def string(self, rva):
        pos = self.offset(rva)
        return self.b[pos:self.b.index(0, pos)].decode("ascii")

    def exports(self):
        pos = self.offset(self.exports_rva)
        names = self.offset(self.u32(pos+32))
        return {self.string(self.u32(names+4*i)) for i in range(self.u32(pos+24))}

    def imports(self):
        pos = self.offset(self.imports_rva)
        while self.u32(pos+12):
            dll = self.string(self.u32(pos+12))
            entry = self.offset(self.u32(pos) or self.u32(pos+16))
            names = set()
            while self.u32(entry):
                val = self.u32(entry)
                if val & 0x80000000:
                    raise ValueError(f"Unchecked ordinal import: {dll}")
                names.add(self.string(val+2))
                entry += 4
            yield dll, names
            pos += 20


def validate(plugin, root):
    image = PE(plugin)
    missing = {"create_pi", "destroy_pi"} - image.exports()
    if missing:
        raise ValueError(f"Missing plugin exports: {missing}")
    checked = set()
    for name, imports in image.imports():
        lower = name.lower()
        if lower.startswith("wx") or lower in {"opencpn.exe", "libcurl.dll"}:
            missing = imports - PE(root/name).exports()
            if missing:
                raise ValueError(f"{name}: unresolved imports {missing}")
            checked.add(lower)
        elif not ((Path(os.environ["SystemRoot"])/"SysWOW64"/name).exists()
                  or lower.startswith("api-ms-win-") or (root/name).exists()):
            raise ValueError(f"Missing dependency {name}")
        print(f"{name}: {len(imports)} imports")
    if not {"opencpn.exe", "wxbase32u_vc14x.dll", "wxmsw32u_core_vc14x.dll", "libcurl.dll"} <= checked:
        raise ValueError(f"Unexpected dependencies: {checked}")


def package(dll, out):
    meta = (HERE / "metadata.xml").read_bytes()
    xml = ET.fromstring(meta)
    for field, expected in (("open-source","true"), ("name","SendToZeus"), ("version",VERSION), ("release","1"), ("target","msvc-wx32"),
                            ("api-version","1.20"), ("target-version","10"), ("target-arch","x86")):
        if xml.findtext(field) != expected:
            raise ValueError("Invalid metadata: " + field)
    content = {NAME+"/metadata.xml": meta, NAME+"/plugins/"+DLL: dll.read_bytes()}
    with tarfile.open(out, "w:gz", format=tarfile.USTAR_FORMAT) as tar:
        for name, data in content.items():
            entry = tarfile.TarInfo(name)
            entry.size = len(data)
            entry.mode = 0o644
            tar.addfile(entry, io.BytesIO(data))
    with tarfile.open(out, "r:gz") as tar:
        if tar.getnames() != list(content) or any(tar.extractfile(k).read() != v for k,v in content.items()):
            raise ValueError("Package contents mismatch")
    print(hashlib.sha256(out.read_bytes()).hexdigest(), out)


def build():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sdk", type=Path, required=True)
    parser.add_argument("--host", type=Path, default=Path(os.environ["ProgramFiles(x86)"])/"OpenCPN")
    parser.add_argument("--out", type=Path, default=Path.cwd()/f"{NAME}.tar.gz")
    args = parser.parse_args()
    sdk = args.sdk.resolve()
    api = sdk/"opencpn-libs"/"api-20"
    wx = sdk/"wx"
    vc = wx/"lib"/"vc14x_dll"
    curl = sdk/"buildwin"
    src = HERE.parent/"src"
    PE(args.host/"opencpn.exe")
    vswhere = Path(os.environ["ProgramFiles(x86)"])/"Microsoft Visual Studio"/"Installer"/"vswhere.exe"
    vs = subprocess.check_output([vswhere, "-latest", "-products", "*", "-requires",
        "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"],
        text=True).strip()
    vcvars = Path(vs)/"VC"/"Auxiliary"/"Build"/"vcvars32.bat"
    if not vcvars.is_file():
        raise FileNotFoundError(vcvars)
    with tempfile.TemporaryDirectory(prefix="zeus-msvc-") as tmp:
        work = Path(tmp)
        (work/"build.cmd").write_text(
            '@echo off\ncall "%ZEUS_VCVARS%" || exit /b 1\n'
            'cl.exe @build.rsp || exit /b 1\n'
            'cl.exe /nologo /std:c++17 /MD /utf-8 /EHsc loadcheck.cpp\n'
            'exit /b %errorlevel%\n', encoding="ascii")
        (work/"loadcheck.cpp").write_bytes((HERE/"loadcheck.cpp").read_bytes())
        flags = ["/nologo", "/std:c++17", "/utf-8", "/EHsc", "/MD", "/LD", "/O2", "/W3",
                 "/DWIN32", "/D_WINDOWS", "/DNDEBUG", "/DUNICODE", "/D_UNICODE", "/DWXUSINGDLL",
                 "/D__MSVC__", "/D_DISABLE_CONSTEXPR_MUTEX_CONSTRUCTOR", "/DNOMINMAX",
                 "/D_CRT_SECURE_NO_WARNINGS", "/D_CRT_NONSTDC_NO_WARNINGS"]
        flags += [f'/I"{p}"' for p in (api,vc/"mswu",wx/"include",curl/"include",src)]
        flags += [f'"{src/name}"' for name in ("plugin.cpp","transfer.cpp")]
        flags += ["/link", "/OUT:"+DLL, "/MACHINE:X86", "/INCREMENTAL:NO", "/OPT:REF", "/OPT:ICF",
                  f'"{api / "msvc-wx32" / "opencpn.lib"}"', f'"{curl / "libcurl.lib"}"', f'/LIBPATH:"{vc}"',
                  "wxmsw32u_core.lib","wxbase32u.lib","wxbase32u_xml.lib","wxbase32u_net.lib",
                  "user32.lib","gdi32.lib","ole32.lib","shell32.lib","advapi32.lib","ws2_32.lib"]
        # cl.exe accepts linker options only on the line containing /link.
        (work/"build.rsp").write_text(" ".join(flags)+"\n", encoding="utf-16")
        subprocess.run(["cmd.exe", "/d", "/c", "build.cmd"], cwd=work,
                       env=dict(os.environ, ZEUS_VCVARS=str(vcvars)), check=True)
        validate(work/DLL, args.host)
        root = args.host.resolve()
        subprocess.run([work/"loadcheck.exe", root, root/"opencpn.exe", work/DLL],
                       cwd=work, timeout=15, check=True)
        package(work/DLL, args.out)


if __name__ == "__main__":
    build()
