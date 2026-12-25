import hashlib
import json
import pathlib
import re
import shlex
import subprocess
import sys
import tempfile

EXPECTED = {
    "host/components/thm_runtime/runtime.cpp",
    "host/components/thm_app/foundation.cpp",
    "target/main/entry.cpp",
}
GENERATED = "target/build/project_elf_src_esp32c3.c"


def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()


def inspect_commands(root, commands):
    found, generated = {}, {}
    for command in commands:
        source = pathlib.Path(command["file"])
        if not source.is_absolute():
            source = pathlib.Path(command["directory"]) / source
        source = source.resolve()
        try:
            relative = source.relative_to(root.parent).as_posix()
        except ValueError:
            continue
        args = command.get("arguments") or shlex.split(command["command"])
        if relative == GENERATED:
            assert relative not in generated, relative
            assert any("riscv32-esp-elf-gcc" in x for x in args[:3]), relative
            generated[relative] = {"classification": "SDK_GENERATED_LINK_STUB", "sha256": digest(source)}
            continue
        if relative not in EXPECTED:
            raise AssertionError(f"unexpected first-party translation unit: {relative}")
        flags = [x for x in args if x.startswith("-std=")]
        assert flags and flags[-1] == "-std=gnu++23", (relative, flags)
        assert any("riscv32-esp-elf-g++" in x for x in args[:3]), relative
        assert relative not in found, relative
        found[relative] = {"effective_standard": flags[-1], "source_sha256": digest(source)}
    assert set(found) == EXPECTED, found
    assert set(generated) == {GENERATED}, generated
    return found, generated


def selftest():
    with tempfile.TemporaryDirectory() as directory:
        parent = pathlib.Path(directory)
        root = parent / "target"
        def row(relative, compiler, standard):
            path = parent / relative
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text("/* fixture */\n")
            return {"directory": str(root), "file": str(path), "arguments": [compiler, standard, "-c", str(path)]}
        rows = [row(p, "riscv32-esp-elf-g++", "-std=gnu++23") for p in sorted(EXPECTED)]
        rows.append(row(GENERATED, "riscv32-esp-elf-gcc", "-std=gnu17"))
        assert len(inspect_commands(root, rows)[0]) == 3
        cases = [
            rows[:-1],
            rows[1:],
            rows + [rows[0]],
            rows + [rows[-1]],
            rows + [row("target/build/unknown.c", "riscv32-esp-elf-gcc", "-std=gnu17")],
            rows + [row("host/unexpected.cpp", "riscv32-esp-elf-g++", "-std=gnu++23")],
            [{**rows[0], "arguments": ["riscv32-esp-elf-g++", "-std=gnu++23", "-std=gnu++17"]}] + rows[1:],
            rows[:-1] + [{**rows[-1], "arguments": ["gcc", "-std=gnu17"]}],
        ]
        for case in cases:
            try:
                inspect_commands(root, case)
            except AssertionError:
                continue
            raise AssertionError("negative fixture accepted")
    print("THERMION_WF04_LINK_PARSER 8/8 negative cases rejected")


if sys.argv[1] == "--selftest":
    selftest()
    sys.exit(0)

root = pathlib.Path(sys.argv[1]).resolve()
build = root / "build"
config = (root / "sdkconfig").read_text()
assert re.search(r"^CONFIG_LIBC_PICOLIBC=y$", config, re.M)
assert re.search(r'^CONFIG_IDF_TARGET="esp32c3"$', config, re.M)
commands = json.loads((build / "compile_commands.json").read_text())
found, generated = inspect_commands(root, commands)
elf = build / "thm_wf04_target.elf"
mapfile = build / "thm_wf04_target.map"
assert elf.is_file() and mapfile.is_file()
header = subprocess.check_output(["riscv32-esp-elf-readelf", "-h", str(elf)], text=True)
assert "RISC-V" in header and re.search(r"Type:\s+EXEC", header), header
symbols = subprocess.check_output(["riscv32-esp-elf-nm", "-C", "--defined-only", str(elf)], text=True)
assert re.search(r"\bapp_main$", symbols, re.M)
assert "thm::run_foundation_smoke()" in symbols
# First-party physical backend absence is enforced by exact translation-unit inventory,
# not by absence of SDK-provided symbols.
print("THERMION_WF04_LINK " + json.dumps({
    "passed": True, "scope": "NON_ACTUATING_LINK_ONLY",
    "first_party": found, "sdk_generated": generated, "elf_sha256": digest(elf), "elf_bytes": elf.stat().st_size,
    "map_sha256": digest(mapfile), "map_bytes": mapfile.stat().st_size,
    "sdkconfig_sha256": digest(root / "sdkconfig"),
    "libc": "Picolibc", "target": "esp32c3", "physical_operation_authorized": False,
    "product_link_accepted": False
}, sort_keys=True))
