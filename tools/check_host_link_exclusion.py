#!/usr/bin/env python3
"""Bounded host foundation link isolation witness, not production certification."""
import hashlib
import json
import pathlib
import re
import shlex
import subprocess
import sys

def require(ok, message):
    if not ok:
        raise ValueError(message)

def command(*args):
    return subprocess.run(args, check=True, capture_output=True, text=True).stdout

def audit(binary, link_file):
    require(binary.is_file() and link_file.is_file(), "missing input")
    # Require the exact host root and the two expected project archives.
    # CMake Unix Makefiles, unstripped Debug build; no target ELF assumptions.
    link = link_file.read_text(encoding="utf-8")
    tokens = shlex.split(link)
    objects = [t for t in tokens if t.endswith(".o")]
    archives = [t for t in tokens if t.endswith(".a")]
    require(objects == ["CMakeFiles/thm_app.dir/components/thm_app/main.cpp.o"], "unexpected root objects")
    require(archives == ["libthm_foundation.a", "libthm_runtime.a"], "unexpected project archive list")
    # Reject unclassified link inputs/options as well as extra project archives.
    dependency_flag="-Wl,--dependency-file=CMakeFiles/thm_app.dir/link.d"
    require(tokens.count(dependency_flag)<=1, "duplicate linker dependency output")
    normalized=[t for t in tokens if t!=dependency_flag]
    require(len(normalized)==7 and pathlib.Path(normalized[0]).name in ("c++","g++") and
            normalized[1:]==["-g",objects[0],"-o","thm_app",*archives], "unexpected link tokens: "+repr(tokens))
    raw = command("nm", "-C", str(binary))
    require("no symbols" not in raw and raw.strip(), "no symbol inventory")
    symbols = []
    for line in raw.splitlines():
        m = re.fullmatch(r"(?:[0-9a-fA-F]+\s+)?\s*([a-zA-Z?])\s+(.+)", line.strip())
        require(m is not None, "unrecognized symbol record: "+repr(line))
        symbols.append((m[1], m[2]))
    names = [name for _, name in symbols]
    require(sum(name == "main" and kind.upper() == "T" for kind,name in symbols) == 1, "missing unique main")
    require("thm::run_foundation_smoke()" in names, "missing foundation root")
    require("thm::Runtime::initialize()" in names and "thm::Runtime::finish_stop()" in names, "missing runtime owner")
    # Only the specific foundational project namespace is in scope.
    # Scan both defined and unresolved, local and global symbols.
    allowed = re.compile(r"thm::(?:(?:Runtime|ManualClock|ClockPort)(?=::|[ ,)&*<>]|$)|run_foundation_smoke\(\))")
    for name in names:
        for match in re.finditer(r"thm::", name):
            require(allowed.match(name,match.start()) is not None,
                    "unexpected project namespace symbol: "+name)
        require(not re.search(r"(?i)(?:^|[^a-z])(?:gpio_|esp_gpio|thm_test_|thm_fixture_|thm_actuator_)", name),
                "excluded marker: "+name)
    return {"scope":"HOST_FOUNDATION_LINK_ISOLATION_ONLY", "sha256":hashlib.sha256(binary.read_bytes()).hexdigest(),
            "symbols":len(symbols), "root_objects":objects, "archives":archives, "product_acceptance":False}

def test(build):
    link = build/"CMakeFiles/thm_app.dir/link.txt"
    result = audit(build/"thm_app", link)
    # Real linked full host test executable must fail even with a copied clean link record.
    negative_rejected = 0
    def rejects(binary, record):
        nonlocal negative_rejected
        try:
            audit(binary, record)
        except ValueError:
            negative_rejected += 1
            return
        raise AssertionError("negative link accepted")
    rejects(build/"thm_full_host_tests", link)
    rejects(build/"thm_app", build/"CMakeFiles/thm_full_host_tests.dir/link.txt")
    # Mutated link records and a genuinely linked foreign symbol.
    import tempfile
    with tempfile.TemporaryDirectory() as tmp:
        root = pathlib.Path(tmp)
        fake = root/"link.txt"
        original = link.read_text(encoding="utf-8")
        for addition in [" extra_fixture.o", " libthm_actuator_hal.a", " libunexpected.a", " -lfixture", " @extra.rsp", " -Wl,--whole-archive", " libfixture.so", " -Wl,--dependency-file=elsewhere.d"]:
            fake.write_text(original.rstrip()+addition, encoding="utf-8")
            rejects(build/"thm_app", fake)
        source = root/"injected.cpp"
        source.write_text('extern "C" int thm_fixture_injected(){return 0;}\n', encoding="utf-8")
        injected = root/"injected"
        # Relink the actual root and archives with a harmless extra sentinel.
        command("g++","-g",str(build/"CMakeFiles/thm_app.dir/components/thm_app/main.cpp.o"),
                str(build/"libthm_foundation.a"),str(build/"libthm_runtime.a"),str(source),"-o",str(injected))
        require("thm_fixture_injected" in command("nm","-C",str(injected)), "missing negative sentinel")
        rejects(injected,link)
        source.write_text("namespace thm { int ClockPortExtra(){return 0;} }\n", encoding="utf-8")
        command("g++","-g",str(build/"CMakeFiles/thm_app.dir/components/thm_app/main.cpp.o"),
                str(build/"libthm_foundation.a"),str(build/"libthm_runtime.a"),str(source),"-o",str(injected))
        require("thm::ClockPortExtra()" in command("nm","-C",str(injected)), "missing near-name sentinel")
        rejects(injected,link)
        stripped = root/"stripped"
        stripped.write_bytes((build/"thm_app").read_bytes())
        command("strip","--strip-all",str(stripped))
        rejects(stripped,link)
    print("THERMION_HOST_LINK_EXCLUSION "+json.dumps({**result,"positive":1,"negative_rejected":negative_rejected},sort_keys=True))

if __name__=="__main__":
    if len(sys.argv)!=2:
        raise SystemExit("usage: check_host_link_exclusion.py BUILD_DIR")
    test(pathlib.Path(sys.argv[1]).resolve())
