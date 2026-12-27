# SPDX-License-Identifier: MIT
"""Offline preflight for locally built Windows ZIPs, before extraction."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import zipfile

NOTICES = ("LICENSE", "NOTICE.md", "licenses/SOURCES.txt", "licenses/qt/LGPL-3.0.md",
           "licenses/qt/GPL-3.0.md", "licenses/libuiohook/COPYING.LESSER.md",
           "licenses/libuiohook/COPYING.md", "licenses/wordfreq/LICENSE-CC-BY-SA-4.0.txt",
           "licenses/wordfreq/NOTICE-wordfreq.md", "licenses/german-spelling/LICENSE-CC0-1.0.txt",
           "licenses/german-spelling/NOTICE-german-spelling.md")
SECRET = re.compile(rb"-----BEGIN (?:[A-Z0-9 ]+ )?PRIVATE KEY-----|gh[pousr]_[a-zA-Z0-9]{36}|github_pat_[a-zA-Z0-9_]{82}")


def audit(path, revision):
    if not re.fullmatch("[a-f0-9]{40}", revision):
        raise ValueError("Expected full source commit")
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    if path.with_name("SHA256SUMS").read_text("ascii").strip() != f"{digest}  {path.name}":
        raise ValueError("Candidate checksum mismatch")
    hashes = {}
    manifest = {}
    seen = set()
    with zipfile.ZipFile(path) as archive:
        for member in archive.infolist():
            parts = member.filename.replace("\\", "/").rstrip("/").split("/")
            if parts[0] != path.stem or any(not p or p.endswith((" ", ".")) or ":" in p
                                             or not p.isprintable() for p in parts):
                raise ValueError("Unexpected archive path")
            name = "/".join(parts[1:])
            if name.casefold() in seen:
                raise ValueError("Duplicate Windows path")
            seen.add(name.casefold())
            if member.is_dir():
                continue
            data = archive.read(member)
            if (any(p.lower() in (".git", ".ssh", ".env") for p in parts)
                    or name.lower().endswith((".key", ".pfx", ".p12", ".dmp", ".log"))
                    or SECRET.search(data)):
                raise ValueError("Unexpected private material in candidate")
            if name in NOTICES and not data.strip():
                raise ValueError("Empty notice")
            hashes[name] = hashlib.sha256(data).hexdigest()
            if name == "BUILD-MANIFEST.json":
                manifest = json.loads(data)
                if manifest["build"]["commit"] != revision:
                    raise ValueError("Incorrect build revision")
    if not set((*NOTICES, "BUILD-MANIFEST.json", "schnellerTyp-e.exe")).issubset(hashes):
        raise ValueError("Missing executable, manifest or notices")
    hook = "uiohook.dll" if manifest["build"]["compiler"] == "MSVC" else "libuiohook.dll"
    if (hashes["schnellerTyp-e.exe"] != manifest["exeSha256"].lower()
            or hashes.get(hook) != manifest["libuiohookSha256"].lower()):
        raise ValueError("Incorrect executable or hook DLL hash")
    return {"archiveSha256": digest, "commit": revision, "files": hashes}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("zip", type=Path)
    parser.add_argument("commit")
    args = parser.parse_args()
    print(json.dumps(audit(args.zip, args.commit), indent=2, sort_keys=True))
