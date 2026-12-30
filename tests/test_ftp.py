# SPDX-License-Identifier: CC0-1.0
"""Run with python3 test_ftp.py. Only loopback sockets and synthetic data."""
import os
from pathlib import Path
import socket
import socketserver
import subprocess
import tempfile
import threading
import unittest
import xml.etree.ElementTree as ET


class Fixture(socketserver.StreamRequestHandler):
    def handle(self):
        try:
            self.session()
        except (ConnectionResetError, BrokenPipeError):
            # libcurl abandons FTP sessions on a failed header, a failed
            # transfer or a bounded read. The driver asserts the outcome.
            if self.server.mode not in {
                "other", "redirect", "cwd-code", "pwd-code", "pwd-prefix", "upload-redirect",
                "delete-swapped", "delete-code", "version-large", "version-partial",
                "version-fallback", "version-denied", "version-recovery-failed", "version-corrupt"
            }:
                raise

    def session(self):
        state = self.server
        self.request.settimeout(4)
        cwd = "/"
        pending = None

        def send(s):
            self.wfile.write((s+"\r\n").encode())

        send("220 Welcome to " + ("Another" if state.mode == "other" else "GoFree FTP") + " service.")
        with socket.socket() as sock:
            sock.bind(("127.0.0.1", 0))
            sock.listen()
            sock.settimeout(2)
            high, low = divmod(sock.getsockname()[1], 256)
            for line in self.rfile:
                cmd, _, arg = line.decode().strip().partition(" ")
                state.calls.append(cmd)
                if cmd == "PASV":
                    send(f"227 Passive (127,0,0,1,{high},{low})")
                elif cmd == "CWD":
                    cwd = "/media/card" if state.mode == "redirect" else arg
                    state.cwd.append(arg)
                    send("200 Wrong code" if state.mode == "cwd-code" else "250 OK")
                elif cmd == "PWD":
                    if cwd == "/userdata/OpenCPN" and state.mode == "pwd-code":
                        send(f'200 "{cwd}"')
                    elif cwd == "/userdata/OpenCPN" and state.mode == "pwd-prefix":
                        send(f'257 "{cwd}"junk')
                    elif state.mode == "upload-redirect" and state.cwd.count("/userdata/OpenCPN") > 1:
                        send('257 "/media/card"')
                    else:
                        send(f'257 "{cwd}" is the current directory')
                elif cmd == "MKD":
                    state.created.append((cwd, arg))
                    send(f'257 "{arg}" created')
                elif cmd == "RNFR":
                    if state.mode in ("version-fallback", "version-recovery-failed",
                                      "version-corrupt", "version-partial"):
                        send("502 Not implemented")
                    else:
                        pending = arg
                        send("350 Send target")
                elif cmd == "RNTO":
                    if state.mode == "version-denied":
                        send("550 Rename unsupported")
                    else:
                        state.files[arg] = state.files.pop(pending)
                        if state.mode == "version-rename-corrupt":
                            state.files[arg] = b"bad"
                        send("250 Rename successful")
                elif cmd == "DELE":
                    state.deleted.append((cwd, arg))
                    state.files.pop(arg, None)
                    send("200 Wrong code" if state.mode == "delete-code" else "250 deleted")
                elif cmd == "SIZE":
                    send(f"213 {len(state.files.get(arg, state.content))}")
                elif cmd in ("LIST", "STOR", "RETR"):
                    send("150 Data")
                    with sock.accept()[0] as stream:
                        if cmd == "STOR":
                            state.uploads.append((cwd, arg))
                            with stream.makefile("rb") as f:
                                state.content = f.read()
                            if state.mode.startswith(("version-", "card-")):
                                state.files[arg] = state.content
                                if arg.endswith(".part") and state.mode == "version-stage-corrupt":
                                    state.files[arg] = b"bad"
                                if arg == "Test.gpx":
                                    if state.mode == "version-recovery-failed":
                                        state.files[arg] = b"bad"
                                    if state.content != b"original":
                                        if state.mode == "version-corrupt":
                                            state.files[arg] = b"bad"
                                        if state.mode == "version-partial":
                                            state.files[arg] = state.content[:10]
                                            send("426 Transfer aborted")
                                            continue
                        elif cmd == "RETR":
                            data = state.files.get(arg, state.content)
                            if arg == "OPENCPN.TAG" and state.mode != "card-wrong":
                                data = b"OpenCPN data card v1\n"
                            stream.sendall(data if state.mode != "mismatch" else b"!"+data[1:])
                        else:
                            def row(kind, name):
                                stream.sendall(f"{kind}rwxrwxr-t    1 ftp      ftp           42 Dec 25 12:00 {name}\r\n".encode())
                            row("d", ".")
                            row("d", "..")
                            if cwd == "/":
                                if state.mode != "card-empty":
                                    slot = 2 if state.mode == "card-two" else 1
                                    mount = "uuid_abcd-1234"
                                    if state.mode == "card-swap" and state.listings: mount = "uuid_1111"
                                    if state.mode == "card-bad": mount = "uuid_../userdata"
                                    row("l", f"Memory Card - {slot} -> {mount}")
                                if state.mode == "root-link":
                                    row("l","userdata -> sdcard")
                                else:
                                    row("d","userdata")
                            elif cwd == "/uuid_abcd-1234":
                                row("d","OpenCPN")
                                if state.created: row("d","Routes")
                            elif cwd == "/uuid_abcd-1234/OpenCPN":
                                state.listings += 1
                                if state.mode != "card-unmarked": row("-","OPENCPN.TAG")
                                for name in state.files:
                                    row("-",name)
                            elif cwd == "/userdata":
                                row("l","Manuals -> /media/factorydata/manuals")
                                if state.mode in ("link","delete-link"):
                                    row("l","OpenCPN -> /media/card")
                                else:
                                    row("d","OpenCPN")
                                if state.mode == "create-link":
                                    row("l","New Routes -> /media/card")
                                elif state.created:
                                    row("d","New Routes")
                            elif cwd == "/userdata/OpenCPN":
                                state.listings += 1
                                row("l","Inside -> /media/card")
                                row("d","Folder")
                                row("l","Link -> target")
                                if state.mode.startswith("delete-") or state.mode == "manage":
                                    if state.mode == "delete-swapped" and state.listings > 1:
                                        row("l","A File.txt -> target")
                                    elif not state.deleted or state.mode == "delete-still-there":
                                        row("-","A File.txt")
                                if state.mode in ("manage", "collision"):
                                    row("-","Test.gpx")
                                if state.mode == "collision-link":
                                    row("l","Test.gpx -> other")
                                if state.mode == "version-link":
                                    row("l","Test.gpx -> other")
                                if state.mode == "version-dir":
                                    row("d","Test.gpx")
                                for name in state.files:
                                    row("-",name)
                    send("226 OK")
                elif cmd == "QUIT":
                    send("221 Bye")
                    break
                else:
                    send({"USER":"331 Password", "PASS":"230 OK", "TYPE":"200 OK"}.get(cmd, "500 No"))


class TransferTest(unittest.TestCase):
    def test_driver(self):
        with tempfile.TemporaryDirectory() as tmp:
            binary = Path(tmp)/"test"
            subprocess.run([os.environ.get("CXX","c++"), "-std=c++17", "-Wall", "-Wextra",
                            str(Path(__file__).with_name("ftp_driver.cpp")), "-lcurl", "-o",
                            str(binary)], check=True)
            for mode in ("card-one","card-two","card-empty","card-unmarked","card-wrong",
                         "card-swap","card-bad","card-create","check", "upload", "collision", "redirect", "other", "mismatch",
                         "create", "manage", "root-link", "link", "nested-link", "create-link",
                         "delete-link", "delete-swapped", "delete-code", "delete-still-there",
                         "cwd-code", "pwd-code", "pwd-prefix", "upload-redirect", "collision-link",
                         "version-first", "version-existing", "version-keep", "version-gap",
                         "version-missing", "version-link", "version-dir", "version-rename",
                         "version-fallback", "version-denied", "version-stage-corrupt",
                         "version-rename-corrupt", "version-corrupt", "version-recovery-failed",
                         "version-partial", "version-large"):
                with self.subTest(mode=mode), socketserver.TCPServer(("127.0.0.1",0), Fixture) as ftp:
                    ftp.calls, ftp.uploads, ftp.deleted, ftp.created = [], [], [], []
                    ftp.cwd, ftp.listings = [], 0
                    ftp.mode, ftp.content = mode, b""
                    ftp.files = {}
                    if mode.startswith("version-") and mode not in (
                            "version-first", "version-link", "version-dir", "version-missing"):
                        ftp.files["Test.gpx"] = b"original"
                    if mode == "version-gap":
                        ftp.files.update({"Test_03.gpx":b"old","Test_12.gpx":b"old",
                                          "Other_50.gpx":b"other", "Test_abc.gpx":b"old"})
                    if mode == "version-large":
                        ftp.files["Test.gpx"] = b"x"*2000001
                    before = dict(ftp.files)
                    thread = threading.Thread(target=ftp.serve_forever,args=(.01,),daemon=True)
                    thread.start()
                    try:
                        proc = subprocess.run([str(binary),str(ftp.server_address[1]),mode],
                                              timeout=12, capture_output=True)
                    finally:
                        ftp.shutdown()
                        thread.join()
                    self.assertEqual(proc.returncode, 0, (proc.stderr,ftp.calls))
                    self.assertNotIn("PORT",ftp.calls)
                    if mode.startswith("card-"):
                        self.assertNotIn("/userdata",ftp.cwd)
                        if mode in ("card-one","card-two"):
                            self.assertEqual(len(ftp.uploads),1)
                            self.assertEqual(ftp.uploads[0][0],"/uuid_abcd-1234/OpenCPN")
                        elif mode=="card-create":
                            self.assertEqual(ftp.created,[("/uuid_abcd-1234","Routes")])
                        else:
                            self.assertFalse(ftp.uploads or ftp.created or ftp.deleted)
                        continue
                    if mode.startswith("version-"):
                        self.assertFalse(any(n.endswith(".part") for n in ftp.files))
                        self.assertTrue(all(n.endswith(".part") for _,n in ftp.deleted))
                        if mode in ("version-first", "version-rename", "version-fallback", "version-denied"):
                            self.assertEqual(list(ftp.files),["Test.gpx"])
                            root = ET.fromstring(ftp.files["Test.gpx"])
                            self.assertEqual(root.findtext(".//{*}name"), "Test")
                            if mode == "version-rename":
                                self.assertIn("RNTO",ftp.calls)
                                self.assertFalse(any(n=="Test.gpx" for _,n in ftp.uploads))
                        elif mode in ("version-keep","version-gap"):
                            for name,data in before.items():
                                self.assertEqual(ftp.files[name],data)
                            expected = ["Test_01.gpx","Test_02.gpx"] if mode=="version-keep" else ["Test_13.gpx"]
                            self.assertEqual([n for _,n in ftp.uploads],expected)
                        elif mode == "version-recovery-failed":
                            self.assertEqual(ftp.files,{"Test.gpx":b"bad"})
                        else:
                            self.assertEqual(ftp.files,before)
                            if mode in ("version-existing","version-missing","version-link",
                                        "version-dir","version-large"):
                                self.assertNotIn("STOR",ftp.calls)
                        continue
                    self.assertEqual(ftp.created, [("/userdata","New Routes")] if mode=="create" else [])
                    deleted = mode in ("manage","delete-code","delete-still-there")
                    self.assertEqual(ftp.deleted, [("/userdata/OpenCPN","A File.txt")] if deleted else [])
                    if mode == "root-link":
                        self.assertNotIn("/userdata",ftp.cwd)
                    if mode in ("link","delete-link"):
                        self.assertNotIn("/userdata/OpenCPN",ftp.cwd)
                    if mode == "nested-link":
                        self.assertNotIn("/userdata/OpenCPN/Inside",ftp.cwd)
                    if mode in ("upload","mismatch"):
                        self.assertEqual(ftp.uploads,[("/userdata/OpenCPN","Test.gpx")])
                        self.assertIn("RETR",ftp.calls)
                        root=ET.fromstring(ftp.content)
                        self.assertEqual([x.text for x in root.findall(".//{*}name")],
                                         ["Ü & <Test>", "abc", "ABC_2", "WP003"])
                        self.assertEqual([p.get("lat") for p in root.findall(".//{*}rtept")],
                                         ["0.100000000", "0.200000000", "0.300000000"])
                    else:
                        self.assertEqual(ftp.uploads,[])
                    if mode=="check":
                        self.assertIn("LIST",ftp.calls)


if __name__ == "__main__":
    unittest.main()
