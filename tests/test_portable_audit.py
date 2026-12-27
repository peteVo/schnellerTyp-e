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
