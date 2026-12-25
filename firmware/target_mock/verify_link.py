import hashlib
import json
import os
import pathlib
import re
import shlex
import subprocess
import sys
import tempfile

EXPECTED = {
    "host/components/thm_runtime/runtime.cpp",
    "host/components/thm_sensor/mock_sensor.cpp",
    "host/components/thm_safety/mock_safety.cpp",
    "host/components/thm_output_gate/mock_output_gate.cpp",
    "host/components/thm_modes/mock_modes.cpp",
    "host/components/thm_regulation/mock_regulation.cpp",
    "host/components/thm_heater/mock_heater.cpp",
    "host/components/thm_fan/mock_fan.cpp",
    "host/components/thm_config/mock_config.cpp",
    "host/components/thm_config/mock_fault_journal.cpp",
    "host/components/thm_diagnostics/mock_diagnostics.cpp",
    "host/components/thm_local_ui/mock_local_ui.cpp",
    "host/components/thm_app/foundation.cpp",
    "target_mock/main/entry.cpp",
    "target_mock/main/unavailable_composition.cpp",
    "target_mock/components/thm_board/mock_board.cpp",
    "target_mock/components/thm_hal/mock_hal.cpp",
    "target_mock/components/thm_storage/mock_unavailable_storage.cpp",
}
GENERATED = {
    "target_mock/build/project_elf_src_esp32c3.c": "SDK_GENERATED_LINK_STUB",
    "target_mock/build/x509_crt_bundle.S": "SDK_GENERATED_CERTIFICATE_BUNDLE_ASSEMBLY",
}


def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()


def compiler_is(args, name):
    return any(pathlib.Path(x).name == name for x in args[:3])


def inspect_commands(root, sdk, commands):
    found, generated, sdk_sources = {}, {}, set()
    for command in commands:
        source = pathlib.Path(command["file"])
        if not source.is_absolute():
            source = pathlib.Path(command["directory"]) / source
        source = source.resolve()
        args = command.get("arguments") or shlex.split(command["command"])
        try:
            relative = source.relative_to(root.parent).as_posix()
        except ValueError:
            if not source.is_relative_to(sdk):
                raise AssertionError(f"unexpected external source: {source}")
            assert source.is_file(), source
            sdk_sources.add(source.relative_to(sdk).as_posix())
            continue
        if relative in GENERATED:
            assert relative not in generated, relative
            assert compiler_is(args, "riscv32-esp-elf-gcc"), relative
            generated[relative] = {"classification": GENERATED[relative], "sha256": digest(source)}
            continue
        if relative not in EXPECTED:
            raise AssertionError(f"unexpected first-party translation unit: {relative}")
        flags = [x for x in args if x.startswith("-std=")]
        assert flags and flags[-1] == "-std=gnu++23", (relative, flags)
        assert compiler_is(args, "riscv32-esp-elf-g++"), relative
        assert relative not in found, relative
        found[relative] = {"effective_standard": flags[-1], "source_sha256": digest(source)}
    assert set(found) == EXPECTED, found
    assert set(generated) == set(GENERATED), generated
    assert sdk_sources, "no pinned SDK sources observed"
    return found, generated, {
        "unique_sources": len(sdk_sources),
        "relative_path_inventory_sha256": hashlib.sha256(
            "\n".join(sorted(sdk_sources)).encode()
        ).hexdigest(),
    }


def selftest():
    with tempfile.TemporaryDirectory() as directory:
        parent = pathlib.Path(directory) / "project"
        root = parent / "target_mock"
        sdk = pathlib.Path(directory) / "official-sdk"
        def row(relative, compiler, standard, base=parent):
            path = base / relative
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text("/* fixture */\n")
            return {"directory": str(root), "file": str(path), "arguments": [compiler, standard, "-c", str(path)]}
        rows = [row(p, "riscv32-esp-elf-g++", "-std=gnu++23") for p in sorted(EXPECTED)]
        rows += [row(p, "riscv32-esp-elf-gcc", "-std=gnu17") for p in sorted(GENERATED)]
        rows.append(row("components/example.c", "riscv32-esp-elf-gcc", "-std=gnu17", sdk))
        a, b, c = inspect_commands(root, sdk, rows)
        assert len(a) == len(EXPECTED) and len(b) == 2 and c["unique_sources"] == 1
        cases = [
            rows[:-1],
            rows[1:],
            rows + [rows[0]],
            rows + [rows[len(EXPECTED)]],
            rows[:len(EXPECTED)] + rows[len(EXPECTED)+1:],
            rows[:len(EXPECTED)+1] + rows[len(EXPECTED)+2:],
            rows + [row("target_mock/build/unknown.c", "riscv32-esp-elf-gcc", "-std=gnu17")],
            rows + [row("host/unexpected.cpp", "riscv32-esp-elf-g++", "-std=gnu++23")],
            [{**rows[0], "arguments": ["riscv32-esp-elf-g++", "-std=gnu++23", "-std=gnu++17"]}] + rows[1:],
            rows[:len(EXPECTED)] + [{**rows[len(EXPECTED)], "arguments": ["gcc", "-std=gnu17"]}] + rows[len(EXPECTED)+1:],
            rows + [row("unexpected.c", "riscv32-esp-elf-gcc", "-std=gnu17", pathlib.Path(directory)/"other")],
            [{**rows[0], "arguments": ["not-riscv32-esp-elf-g++", "-std=gnu++23"]}] + rows[1:],
        ]
        for case in cases:
            try:
                inspect_commands(root, sdk, case)
            except AssertionError:
                continue
            raise AssertionError("negative fixture accepted")
    print("THERMION_TARGET_MOCK_LINK_PARSER 12/12 negative cases rejected")


if sys.argv[1] == "--selftest":
    selftest()
    sys.exit(0)

root = pathlib.Path(sys.argv[1]).resolve()
build = root / "build"
config = (root / "sdkconfig").read_text()
assert re.search(r"^CONFIG_LIBC_PICOLIBC=y$", config, re.M)
assert re.search(r'^CONFIG_IDF_TARGET="esp32c3"$', config, re.M)
commands = json.loads((build / "compile_commands.json").read_text())
sdk = pathlib.Path(os.environ['IDF_PATH']).resolve()
found, generated, sdk_inventory = inspect_commands(root, sdk, commands)
elf = build / "thm_target_mock.elf"
mapfile = build / "thm_target_mock.map"
assert elf.is_file() and mapfile.is_file()
header = subprocess.check_output(["riscv32-esp-elf-readelf", "-h", str(elf)], text=True)
assert "RISC-V" in header and re.search(r"Type:\s+EXEC", header), header
symbols = subprocess.check_output(["riscv32-esp-elf-nm", "-C", "--defined-only", str(elf)], text=True)
assert re.search(r"\bapp_main$", symbols, re.M)
assert "thm::run_foundation_smoke()" in symbols
for symbol in ("unavailable_composition()", "thm::MockBoard::observe()", "thm::MockHal::raw(", "thm::MockUnavailableStorage::config()", "thm::MockSafety::evaluate(", "thm::MockConfig::reload()", "thm::MockFaultJournal::restore_for_boot()", "thm::MockOutputGate::observe()", "thm::MockRegulationBoundary::evaluate(", "thm::MockHeater::evaluate(", "thm::MockFan::evaluate(", "thm::MockDiagnostics::record(", "thm::MockLocalUi::stop()", "thm::MockModes::observe(", "thm::MockSensor::snapshot(", "thm::Runtime::initialize()"):
    assert symbol in symbols, symbol
assert "thm_actuator_hal" not in mapfile.read_text()

# First-party physical backend absence is enforced by exact translation-unit inventory,
# not by absence of SDK-provided symbols.
print("THERMION_TARGET_MOCK_LINK " + json.dumps({
    "passed": True, "scope": "UNAVAILABLE_PROVIDER_LINK_ONLY",
    "first_party": found, "sdk_generated": generated, "sdk_source_inventory": sdk_inventory, "elf_sha256": digest(elf), "elf_bytes": elf.stat().st_size,
    "map_sha256": digest(mapfile), "map_bytes": mapfile.stat().st_size,
    "sdkconfig_sha256": digest(root / "sdkconfig"),
    "libc": "Picolibc", "target": "esp32c3", "physical_operation_authorized": False,
    "product_link_accepted": False
}, sort_keys=True))
