#!/usr/bin/env python3
"""Check compiled Studio profile against the default manifests at its pinned mod revision.

This verifies the catalog and physical-source names present in shipped
manifests, not every Java renderer branch, state, or model.
"""
import argparse
import json
from pathlib import Path
import subprocess

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--mod-root", type=Path, required=True)
parser.add_argument("--studio-core-tests", type=Path, required=True)
args = parser.parse_args()
lines = subprocess.check_output(
    [str(args.studio_core_tests.resolve()), "--dump-runtime-profile"], text=True
).splitlines()
key, revision = lines[0].split("\t")
if key != "revision":
    raise ValueError("Missing compiled runtime revision")
actual_revision = subprocess.check_output(
    ["git", "-C", str(args.mod_root), "rev-parse", "HEAD"], text=True
).strip()
if revision != actual_revision:
    raise ValueError(f"Profile pins {revision}, not {actual_revision}")
root = args.mod_root / "src/main/resources/assets/magneticraft2/machine_visuals"
catalog = {}
for line in lines[1:]:
    machine, kind, *channels = line.split("\t")
    bindings = catalog.setdefault(machine, {})
    if kind in bindings:
        raise ValueError(f"Duplicate channel map: {machine}/{kind}")
    bindings[kind] = set(channels)
manifests = {path.stem: path for path in root.glob("*.json")}
if catalog.keys() != manifests.keys():
    raise ValueError(f"Manifest catalog difference: {catalog.keys() ^ manifests.keys()}")
for machine, bindings in catalog.items():
    data = json.loads(manifests[machine].read_text())
    for kind, sources in bindings.items():
        actual = set(data.get(kind, {}).values())
        if actual != sources:
            raise ValueError(f"{machine}/{kind}: Studio {sources}, mod manifest {actual}")
print(f"PASS: {len(catalog)} machine manifests and four typed channel maps at {revision}")
