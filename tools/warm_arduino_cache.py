#!/usr/bin/env python3
"""Refresh a stale GitHub redirect for mkspiffs; preserve index checksum verification.

CI-only Linux/x86_64 workaround for HTTP 618 from an old cached release redirect.
Does NOT fabricate installed tools or disable Arduino's checksum validation.
"""
import hashlib
import json
from pathlib import Path
import platform
import time
import urllib.request

if platform.system() != "Linux" or platform.machine() != "x86_64":
    raise SystemExit("This optional CI cache workaround is Linux/x86_64 only")
root = Path.home() / ".arduino15"
index = json.loads((root / "package_esp32_index.json").read_text())
package = next(p for p in index["packages"] if p["name"] == "esp32")
tool = next(t for t in package["tools"] if t["name"] == "mkspiffs" and t["version"] == "0.2.3")
system = next(s for s in tool["systems"] if s["host"] == "x86_64-pc-linux-gnu")
cache = root / "staging" / "packages"
cache.mkdir(parents=True, exist_ok=True)
request = urllib.request.Request(system["url"] + "?df4_cache_refresh=" + str(time.time_ns()))
with urllib.request.urlopen(request, timeout=120) as response:
    payload = response.read()
kind, expected = system["checksum"].split(":", 1)
if kind != "SHA-256" or hashlib.sha256(payload).hexdigest() != expected.lower():
    raise SystemExit("REFUSING cache write: archive checksum differs from official index")
if len(payload) != int(system["size"]):
    raise SystemExit("REFUSING cache write: unexpected archive size")
(cache / system["archiveFileName"]).write_bytes(payload)
print("Verified original mkspiffs archive cached using official SHA-256:", expected)
