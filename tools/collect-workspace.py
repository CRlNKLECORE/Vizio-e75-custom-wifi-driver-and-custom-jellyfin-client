#!/usr/bin/env python3
"""Collect explicit local source candidates. Never upload, execute or modify originals."""
from __future__ import annotations
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess

HERE = Path(__file__).resolve().parent.parent
MAX = 2 * 1024 * 1024
# Review findings are quarantined, not redacted silently.
CHECKS = {
    "private key material": re.compile(r"-----BEGIN [A-Z ]*PRIVATE KEY-----"),
    "local IPv4 address": re.compile(r"\b(?:192\.168|10\.\d{1,3}|172\.(?:1[6-9]|2\d|3[01]))\.\d{1,3}\.\d{1,3}\b"),
    "credential-like assignment": re.compile(r'''(?im)\b(?:psk|password|passwd|api[_-]?key|access[_-]?token|app_cookie|authorization|secret|client_secret)\s*[:=]\s*["']?[^\s"';,}]{4,}'''),
    "MAC/BSSID": re.compile(r"(?i)\b(?:[0-9a-f]{2}:){5}[0-9a-f]{2}\b"),
    "local user path": re.compile(r"/home/[^/\s]+/|/mnt/c/Users/[^/\s]+/"),
    "SSH public key": re.compile(r"\b(?:ssh-rsa|ssh-ed25519|ecdsa-sha2-nistp\d+)\s+[A-Za-z0-9+/=]{20,}"),
}
ALLOWED = {".c", ".h", ".cpp", ".hpp", ".cc", ".hh", ".inc", ".sh", ".py", ".cmake", ".map", ".patch", ".diff"}
SPECIAL = {"CMakeLists.txt", "Makefile", "Kconfig", ".config", "arm-cc", "arm-cxx", "LICENSE", "COPYING", "NOTICE"}
DENIED = {".git", "__pycache__", "private", "config", ".ssh", "tls", "dependencies", "node_modules", "bundle", "original", "toolchains", "CMakeFiles", "_deps"}
JELLYFIN_GLOBS = [
    "src/**/*", "ports/vizio/bin/*", "ports/vizio/*.cmake", "ports/vizio/CMakeLists.txt",
    "build/switchfin-port-src-201/CMakeLists.txt", "build/switchfin-port-src-201/app/src/**/*",
    "build/switchfin-port-src-201/app/include/**/*", "build/switchfin-port-src-201/vizio/**/*",
    "build/native-player-230/*", "build/native-player-233/*", "build/persistence-242/start-jellyfin-243a.sh",
    "analysis/launcher-233.sh", "analysis/permanent-application-211.diff", "analysis/plutovg-pthread-200a.diff",
    "upstream/switchfin/LICENSE*", "ports/vizio/borealis/LICENSE*",
]
WIFI_GLOBS = ["linux-vanilla/.config", "abi-probe/abi_probe.c", "abi-probe/Makefile", "realtek-route*.c", "start-wifi.sh", "dhcp-hook.sh", "realtek/LICENSE*", "linux-vanilla/COPYING"]
REQUIRED_JF = ["src/platform/vizio/native-tmp-222.c", "src/platform/vizio/native-tmp-222.h", "src/platform/vizio/managed-ui-223.h", "src/managed-sdk-callbacks-205.cpp", "build/native-player-233/managed-host-233.c", "build/native-player-233/managed-platform-233.cpp", "build/native-player-233/main-233.cpp", "build/native-player-230/native-player-230.cpp", "build/native-player-230/player-view-230.cpp", "build/native-player-230/server-add-230.cpp", "build/native-player-230/application-230.cpp", "build/native-player-230/managed-video-230.cpp", "build/native-player-230/managed-host-230.c", "analysis/launcher-233.sh", "build/persistence-242/start-jellyfin-243a.sh", "ports/vizio/bin/arm-cc", "ports/vizio/bin/arm-cxx", "build/switchfin-port-src-201/CMakeLists.txt"]
REQUIRED_WIFI = ["linux-vanilla/.config", "abi-probe/abi_probe.c", "realtek-route-jellyfin.c"]

def safe_source(path: Path, root: Path) -> bool:
    try:
        rel = path.relative_to(root)
    except ValueError:
        return False
    if any(part in DENIED for part in rel.parts[:-1]):
        return False
    if any(x.is_symlink() for x in [path, *path.parents] if x != root):
        return False
    return (path.is_file() and (path.suffix in ALLOWED or path.name in SPECIAL or path.name.startswith("LICENSE.")))

def inspect(data: bytes) -> tuple[str | None, list[str]]:
    if len(data) > MAX or b"\0" in data:
        return None, ["binary or oversized"]
    try:
        source = data.decode("utf-8")
    except UnicodeDecodeError:
        return None, ["not UTF-8"]
    return source, [label for label, regex in CHECKS.items() if regex.search(source)]

def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--jellyfin", type=Path, default=Path.home()/"vizio-jellyfin")
    p.add_argument("--wifi", type=Path, default=Path.home()/"vizio-wifi")
    args = p.parse_args()
    out = HERE/"local-import"
    if out.exists():
        p.error("local-import already exists; move it aside after review before running again")
    out.mkdir(mode=0o700)
    records: list[dict] = []
    missing: list[str] = []
    os.umask(0o077)

    def save(name: str, data: bytes, provenance: str):
        source, findings = inspect(data)
        row = {"path": name, "source": provenance, "bytes": len(data), "sha256": hashlib.sha256(data).hexdigest(), "findings": findings}
        if source is None:
            row["status"] = "excluded"
        else:
            group = "quarantine" if findings else "candidates"
            target = out/group/name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
            row["status"] = group
        records.append(row)

    for label, raw, patterns, required in [("jellyfin", args.jellyfin, JELLYFIN_GLOBS, REQUIRED_JF), ("wifi", args.wifi, WIFI_GLOBS, REQUIRED_WIFI)]:
        root = raw.expanduser().resolve()
        if not root.is_dir():
            missing.append(f"{label}: workspace missing")
            continue
        for rel in required:
            if not safe_source(root/rel, root):
                missing.append(f"{label}/{rel}")
        seen = set()
        for pat in patterns:
            for f in sorted(root.glob(pat)):
                if f in seen or not safe_source(f, root):
                    continue
                seen.add(f)
                rel = f.relative_to(root).as_posix()
                if f.stat().st_size > MAX:
                    records.append({"path": f"{label}/{rel}", "status":"excluded", "findings":["oversized"]})
                    continue
                save(f"{label}/{rel}", f.read_bytes(), f"{label}/{rel}")
        git_trees = ["ports/vizio/borealis", "upstream/switchfin"] if label == "jellyfin" else ["linux-vanilla", "realtek"]
        for tree in git_trees:
            d = root/tree
            if not d.is_dir():
                missing.append(f"{label}/{tree}: Git tree missing")
                continue
            try:
                head = subprocess.check_output(["git", "-C", str(d), "rev-parse", "HEAD"], stderr=subprocess.DEVNULL, timeout=20)
                save(f"{label}/{tree}/recorded-head.txt", head, "git rev-parse HEAD")
                diff = subprocess.check_output(["git", "-C", str(d), "-c", "core.quotePath=false", "diff", "--no-ext-diff", "--no-textconv", "HEAD", "--", "*.c", "*.h", "*.cpp", "*.hpp", "*.cmake", "Makefile", "CMakeLists.txt", "Kconfig"], stderr=subprocess.DEVNULL, timeout=60)
                if diff:
                    save(f"{label}/{tree}/local-changes.patch", diff, "git diff HEAD (tracked source only)")
            except (subprocess.SubprocessError, OSError):
                missing.append(f"{label}/{tree}: Git metadata/diff unavailable")
    (out/"manifest.json").write_text(json.dumps({"records": records, "missing": missing}, indent=2)+"\n")
    counts = {k: sum(r["status"] == k for r in records) for k in ["candidates", "quarantine", "excluded"]}
    lines = ["# Local source collection", "", "Nothing was published. Review every candidate, including files with no automated findings. Quarantined files are local only. Git diffs omit untracked files and may omit committed changes; compare pinned upstream commits separately.", "", f"Collected: {counts}", "", "## Missing required items", ""]
    lines += [f"- `{s}`" for s in missing] or ["None detected by this limited inventory."]
    lines += ["", "## Files needing review", ""]
    lines += [f"- `{r['path']}`: {', '.join(r['findings'])}" for r in records if r.get("findings")] or ["No patterns matched (not a guarantee)."]
    (out/"REPORT.md").write_text("\n".join(lines)+"\n")
    print(f"Collected {counts}; missing {len(missing)}. Read {out/'REPORT.md'} before staging anything.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
