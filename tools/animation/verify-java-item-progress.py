#!/usr/bin/env python3
"""Compare generated Studio exports with the real mod parser/evaluator sources.

Needs a read-only mod checkout, generated test exports, JDK >=17 and Gson.
No download, mod edit, Gradle execution, or gameplay emulation is performed.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mod-root", type=Path, required=True)
    parser.add_argument("--exports", type=Path, required=True)
    parser.add_argument("--gson", type=Path, default=Path("/usr/share/java/gson.jar"))
    options = parser.parse_args()
    here = Path(__file__).resolve().parent
    runtime = options.mod_root / "src/main/java/com/magneticraft2/client/animation"
    classes = ["AnimationDefinition", "MachineVisualDefinition", "AnimationFrame",
               "DrivenProgress", "DrivenRotation", "DrivenTranslation"]
    sources = [runtime / (name + ".java") for name in classes]
    for path in [options.gson, options.exports / "invalid-cases.json", *sources]:
        if not path.is_file():
            parser.error(f"Required input missing: {path}")
    for tool in ("javac", "java"):
        if shutil.which(tool) is None:
            parser.error(f"{tool} is required (JDK 17 or newer)")
    evidence = {str(path.relative_to(options.mod_root)): hashlib.sha256(path.read_bytes()).hexdigest() for path in sources}
    with tempfile.TemporaryDirectory(prefix="studio-java-item-contract-") as temp:
        cmd = ["javac", "--release", "17", "-cp", str(options.gson.resolve()), "-d", temp]
        cmd += [str(p) for p in sources]
        cmd += [str(p) for p in sorted((here / "java-test-stubs").rglob("*.java"))]
        cmd += [str(here / "ItemProgressContract.java")]
        subprocess.run(cmd, check=True)
        subprocess.run(["java", "-cp", temp + ":" + str(options.gson.resolve()),
                        "ItemProgressContract", str(options.exports.resolve())], check=True)
    (options.exports / "java-source-sha256.json").write_text(json.dumps(evidence, indent=2) + "\n")


if __name__ == "__main__":
    main()
