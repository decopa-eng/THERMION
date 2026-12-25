import hashlib
import json
import pathlib
import re
import shlex
import subprocess
import sys

root = pathlib.Path(sys.argv[1]).resolve()
build = root / "build"
config = (root / "sdkconfig").read_text()
assert re.search(r"^CONFIG_LIBC_PICOLIBC=y$", config, re.M)
assert re.search(r'^CONFIG_IDF_TARGET="esp32c3"$', config, re.M)
commands = json.loads((build / "compile_commands.json").read_text())
expected = {
    "host/components/thm_runtime/runtime.cpp",
    "host/components/thm_app/foundation.cpp",
    "target/main/entry.cpp",
}
found = {}
for command in commands:
    source = pathlib.Path(command["file"])
    if not source.is_absolute():
        source = pathlib.Path(command["directory"]) / source
    source = source.resolve()
    try:
        relative = source.relative_to(root.parent).as_posix()
    except ValueError:
        continue
    if relative not in expected:
        raise AssertionError(f"unexpected first-party translation unit: {relative}")
    args = command.get("arguments") or shlex.split(command["command"])
    flags = [x for x in args if x.startswith("-std=")]
    assert flags and flags[-1] == "-std=gnu++23", (relative, flags)
    assert any("riscv32-esp-elf-g++" in x for x in args[:3]), relative
    assert relative not in found, relative
    found[relative] = {"effective_standard": flags[-1], "source_sha256": hashlib.sha256(source.read_bytes()).hexdigest()}
assert set(found) == expected, found
elf = build / "thm_wf04_target.elf"
mapfile = build / "thm_wf04_target.map"
assert elf.is_file() and mapfile.is_file()
def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()
header = subprocess.check_output(["riscv32-esp-elf-readelf", "-h", str(elf)], text=True)
assert "RISC-V" in header and re.search(r"Type:\s+EXEC", header), header
symbols = subprocess.check_output(["riscv32-esp-elf-nm", "-C", "--defined-only", str(elf)], text=True)
assert re.search(r"\bapp_main$", symbols, re.M)
assert "thm::run_foundation_smoke()" in symbols
# First-party physical backend absence is enforced by exact translation-unit inventory,
# not by absence of SDK-provided symbols.
print("THERMION_WF04_LINK " + json.dumps({
    "passed": True, "scope": "NON_ACTUATING_LINK_ONLY",
    "first_party": found, "elf_sha256": digest(elf), "elf_bytes": elf.stat().st_size,
    "map_sha256": digest(mapfile), "map_bytes": mapfile.stat().st_size,
    "sdkconfig_sha256": digest(root / "sdkconfig"),
    "libc": "Picolibc", "target": "esp32c3", "physical_operation_authorized": False,
    "product_link_accepted": False
}, sort_keys=True))
