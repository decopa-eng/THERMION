#!/usr/bin/env python3
"""Original host-only reproducibility probe. No SDK or hardware interaction."""
from pathlib import Path
import tempfile, subprocess, os, hashlib, json
source = '#include <cstdio>\nint main() { return std::puts(__FILE__ "|" __DATE__ "|" __TIME__) < 0; }\n'
with tempfile.TemporaryDirectory(prefix="a98-r002-") as work:
    results = {}
    for name, map_path, fixed_date in [
        ("baseline", False, False), ("path_only", True, False),
        ("epoch_only", False, True), ("both", True, True)
    ]:
        builds = []
        for i, dirname in enumerate(("checkout-A", "different-checkout-B")):
            d = Path(work) / dirname
            d.mkdir(exist_ok=True)
            p = d / "probe.cpp"
            p.write_text(source)
            env = dict(os.environ, LC_ALL="C", TZ="UTC",
                       SOURCE_DATE_EPOCH=str(946684800 if fixed_date or i == 0 else 946771200))
            args = ["g++", "-std=c++23", "-O2", "-g"]
            if map_path:
                args += ["-ffile-prefix-map=" + str(d) + "=/RESEARCH"]
            obj, elf = d / (name + ".o"), d / (name + ".elf")
            subprocess.run(args + ["-c", str(p), "-o", str(obj)], env=env, cwd=d, check=True)
            subprocess.run(args + ["-Wl,--build-id=sha1", str(p), "-o", str(elf)], env=env, cwd=d, check=True)
            hashes = {f.suffix[1:]: {"sha256": hashlib.sha256(f.read_bytes()).hexdigest(),
                                      "size": f.stat().st_size} for f in (obj, elf)}
            builds.append({"source_epoch": int(env["SOURCE_DATE_EPOCH"]), "hashes": hashes,
                           "stdout": subprocess.check_output([str(elf)], env=env, text=True).strip().replace(str(d), "[CHECKOUT_" + str(i) + "]"),
                           "original_path_bytes_in_elf": str(d).encode() in elf.read_bytes()})
        results[name] = {"builds": builds,
                         "same_object": builds[0]["hashes"]["o"] == builds[1]["hashes"]["o"],
                         "same_elf": builds[0]["hashes"]["elf"] == builds[1]["hashes"]["elf"]}
    print(json.dumps({"compiler": subprocess.check_output(["g++", "--version"], text=True).splitlines()[0],
                      "target": subprocess.check_output(["g++", "-dumpmachine"], text=True).strip(),
                      "source_sha256": hashlib.sha256(source.encode()).hexdigest(), "results": results}, indent=2))
    assert all(results[n]["same_object"] == (n == "both") and
               results[n]["same_elf"] == (n == "both") for n in results)
