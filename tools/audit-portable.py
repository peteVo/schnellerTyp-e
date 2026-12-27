# SPDX-License-Identifier: MIT
"""Offline preflight for locally built Windows ZIPs, before extraction."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys
import zipfile

NOTICES = ("LICENSE", "NOTICE.md", "licenses/SOURCES.txt", "licenses/qt/LGPL-3.0.md",
           "licenses/qt/GPL-3.0.md", "licenses/libuiohook/COPYING.LESSER.md",
           "licenses/libuiohook/COPYING.md", "licenses/wordfreq/LICENSE-CC-BY-SA-4.0.txt",
           "licenses/wordfreq/NOTICE-wordfreq.md", "licenses/german-spelling/LICENSE-CC0-1.0.txt",
           "licenses/german-spelling/NOTICE-german-spelling.md")
PEM = re.compile(rb"-----BEGIN (?:[A-Z0-9 ]+ )?PRIVATE KEY-----")
TOKEN = re.compile(rb"gh[pousr]_[a-zA-Z0-9]{36}|github_pat_[a-zA-Z0-9_]{82}")


# Qt 6.8.3 MSVC x64 stores four adjacent fixed-width C strings.
QT_HEADERS = b"".join((b"-----BEGIN " + kind + b"PRIVATE KEY-----").ljust(32, b"\0")
                      for kind in (b"RSA ", b"DSA ", b"EC ", b""))


class RejectedMember(ValueError):
    pass


def scan(index, name, data, digest, qt_network):
    # Neither archive paths nor matching bytes are safe for CI logs.
    identity = f"member={index} sha256={digest}"
    if TOKEN.search(data):
        raise RejectedMember(f"{identity} rule=token")
    first = PEM.search(data)
    if not first:
        return
    start = first.start()
    end = start + len(QT_HEADERS)
    if (name != "Qt6Network.dll" or not start or data[start - 1] != 0
            or not data.startswith(QT_HEADERS + b"-----END PUBLIC KEY-----\0", start)
            or PEM.search(data, end) or qt_network is None
            or qt_network.read_bytes() != data):
        raise RejectedMember(f"{identity} rule=private-key")
    print(f"{identity} rule=verified-qt-network-parser", file=sys.stderr)


def audit(path, revision, qt_network=None):
    if not re.fullmatch("[a-f0-9]{40}", revision):
        raise ValueError("Expected full source commit")
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    if path.with_name("SHA256SUMS").read_text("ascii").strip() != f"{digest}  {path.name}":
        raise ValueError("Candidate checksum mismatch")
    hashes = {}
    manifest = {}
    seen = set()
    with zipfile.ZipFile(path) as archive:
        for index, member in enumerate(archive.infolist(), 1):
            parts = member.filename.replace("\\", "/").rstrip("/").split("/")
            if parts[0] != path.stem or any(not p or p.endswith((" ", ".")) or ":" in p
                                             or not p.isprintable() for p in parts):
                raise ValueError("Unexpected archive path")
            name = "/".join(parts[1:])
            if name.casefold() in seen:
                raise ValueError("Duplicate Windows path")
            seen.add(name.casefold())
            if (any(p.lower() in (".git", ".ssh", ".env") for p in parts)
                    or name.lower().endswith((".key", ".pfx", ".p12", ".dmp", ".log"))
                    or TOKEN.search(name.encode()) or PEM.search(name.encode())):
                raise RejectedMember(f"member={index} rule=private-path")
            if member.is_dir():
                continue
            data = archive.read(member)
            hashes[name] = hashlib.sha256(data).hexdigest()
            scan(index, name, data, hashes[name], qt_network)
            if name in NOTICES and not data.strip():
                raise ValueError("Empty notice")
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
    parser.add_argument("--qt-network", type=Path, help="Trusted original Qt 6.8.3 MSVC kit DLL")
    args = parser.parse_args()
    try:
        report = audit(args.zip, args.commit, args.qt_network)
    except RejectedMember as error:
        parser.exit(1, f"{error}\n")
    except (OSError, ValueError, KeyError, TypeError, AttributeError, zipfile.BadZipFile, RuntimeError):
        parser.exit(1, "rule=invalid-archive-or-reference\n")
    print(json.dumps(report, indent=2, sort_keys=True))
