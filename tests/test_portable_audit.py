# SPDX-License-Identifier: MIT
import hashlib
import json
from pathlib import Path
import runpy
import tempfile
import unittest
import zipfile

tool = runpy.run_path(str(Path(__file__).resolve().parents[1] / "tools/audit-portable.py"))


class PortableAudit(unittest.TestCase):
    def test_preflight(self):
        with tempfile.TemporaryDirectory(prefix="Test é ") as directory:
            commit = "a" * 40
            files = dict.fromkeys(tool["NOTICES"], b"notice")
            files["schnellerTyp-e.exe"] = b"fixture"
            files["uiohook.dll"] = b"dll"
            files["BUILD-MANIFEST.json"] = json.dumps({
                "build": {"commit": commit, "compiler": "MSVC"},
                "exeSha256": hashlib.sha256(b"fixture").hexdigest(),
                "libuiohookSha256": hashlib.sha256(b"dll").hexdigest()
            }).encode("utf-8-sig")

            def write(entries):
                with zipfile.ZipFile(path, "w") as archive:
                    for name, value in entries.items():
                        archive.writestr(path.stem + "/" + name, value)
                digest = hashlib.sha256(path.read_bytes()).hexdigest()
                path.with_name("SHA256SUMS").write_text(f"{digest}  {path.name}\n", encoding="utf-8")

            # The checksum file uses ASCII package names in production.
            path = Path(directory) / "Workstation.zip"
            write(files)
            audit = tool["audit"]
            self.assertEqual(set(audit(path, commit)["files"]), set(files))
            with self.assertRaisesRegex(ValueError, "revision"):
                audit(path, "b" * 40)
            path.write_bytes(b"changed")
            with self.assertRaisesRegex(ValueError, "checksum"):
                audit(path, commit)
            for name, value in (("uiohook.dll", b"changed"), ("LICENSE", b""), ("license", b"duplicate"),
                                ("../file", b""), (".env", b""), ("data", b"ghp_" + b"x" * 36)):
                write({**files, name: value})
                with self.assertRaises(ValueError):
                    audit(path, commit)

    def test_parser_provenance_and_diagnostics(self):
        import contextlib
        import io

        headers = [(b"-----BEGIN " + kind + b"PRIVATE KEY-----") for kind in
                   (b"RSA ", b"DSA ", b"EC ", b"")]
        fixture = b"MZ\0" + b"".join(h.ljust(32, b"\0") for h in headers) + b"-----END PUBLIC KEY-----\0"
        name = "Qt6Network.dll"
        with tempfile.TemporaryDirectory() as directory:
            original = Path(directory) / name
            original.write_bytes(fixture)

            def check(data, member=name, reference=original, rule="private-key"):
                digest = hashlib.sha256(data).hexdigest()
                with self.assertRaisesRegex(tool["RejectedMember"],
                                            rf"^member=5 sha256={digest} rule={rule}$"):
                    tool["scan"](5, member, data, digest, reference)

            log = io.StringIO()
            with contextlib.redirect_stderr(log):
                tool["scan"](5, name, fixture, hashlib.sha256(fixture).hexdigest(), original)
            self.assertRegex(log.getvalue(), r"^member=5 sha256=[a-f0-9]{64} rule=verified-qt-network-parser$")
            check(fixture, reference=None)
            check(fixture, member="sensitive-name.dll")
            check(fixture + b"tampered")
            for bad in (fixture.replace(b"MZ\0", b"MZX"), fixture.replace(b"RSA", b"XYZ"),
                        fixture.replace(b"-----END", b"QUJD"), fixture + headers[2],
                        fixture.replace(headers[0], headers[0] + b"\nQUJD"),
                        fixture + headers[3] + b"\nQUJD\n-----END PRIVATE KEY-----"):
                original.write_bytes(bad)
                check(bad)
            for token in ([b"gh" + bytes([k]) + b"_" + b"x" * 36 for k in b"pousr"]
                          + [b"github_pat_" + b"x" * 82]):
                original.write_bytes(fixture + token)
                check(fixture + token, rule="token")
