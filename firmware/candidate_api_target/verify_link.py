"""Exact source/ABI inventory for isolated, non-actuating candidate link."""
import hashlib
import json
import os
import pathlib
import re
import shlex
import subprocess
import sys
root = pathlib.Path(sys.argv[1]).resolve()
parent = root.parent
sdk = pathlib.Path(os.environ["IDF_PATH"]).resolve()
expected = {
    "candidate_api_target/main/entry.cpp",
    "candidate_api_target/main/api_fixture.cpp",
    "software_candidate/components/thm_wifi/network_status_owner.cpp",
    "software_candidate/components/thm_mqtt/mqtt_message_reader.cpp",
    "software_candidate/components/thm_http/http_api_wire.cpp",
    "software_candidate/components/thm_mqtt/mqtt_api_wire.cpp",
    "software_candidate/components/thm_websocket/websocket_api_wire.cpp",
    "software_candidate/components/thm_api/api_wire_input.cpp",
    "software_candidate/components/thm_web_ui/web_ui_proof.cpp",
    "software_candidate/components/thm_http/api_eof_socket_ingress.cpp",
    "software_candidate/components/thm_printer_snapmaker/snapmaker_status_request.cpp",
}
generated = {
    "candidate_api_target/build/project_elf_src_esp32c3.c",
    "candidate_api_target/build/x509_crt_bundle.S",
}
def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()
found, seen_generated, sdk_sources = {}, set(), set()
config = (root / "sdkconfig").read_text()
assert re.search(r"^CONFIG_LIBC_PICOLIBC=y$", config, re.M)
assert re.search(r'^CONFIG_IDF_TARGET="esp32c3"$', config, re.M)
assert re.search(r"^CONFIG_COMPILER_OPTIMIZATION_SIZE=y$", config, re.M)
for c in json.loads((root / "build/compile_commands.json").read_text()):
    source = pathlib.Path(c["file"])
    if not source.is_absolute():
        source = pathlib.Path(c["directory"]) / source
    source = source.resolve()
    assert source.is_file(), source
    args = c.get("arguments") or shlex.split(c["command"])
    if source.is_relative_to(sdk):
        sdk_sources.add(source.relative_to(sdk).as_posix())
        continue
    assert source.is_relative_to(parent), source
    path = source.relative_to(parent).as_posix()
    if path in generated:
        assert path not in seen_generated, path
        seen_generated.add(path)
        continue
    assert path in expected and path not in found, path
    standards = [x for x in args if x.startswith("-std=")]
    assert standards and standards[-1] == "-std=gnu++23", (path, standards)
    assert any(pathlib.Path(x).name == "riscv32-esp-elf-g++" for x in args[:3]), path
    assert all(x in args for x in ("-Wall", "-Wextra", "-Wconversion", "-Wsign-conversion", "-Werror")), path
    found[path] = digest(source)
assert set(found) == expected and sdk_sources, found
assert seen_generated == generated, seen_generated
elf = root / "build/thm_candidate_api_target.elf"
mapfile = root / "build/thm_candidate_api_target.map"
assert elf.is_file() and mapfile.is_file()
header = subprocess.check_output(["riscv32-esp-elf-readelf", "-h", str(elf)], text=True)
assert "RISC-V" in header and re.search(r"Type:\s+EXEC", header), header
symbols = subprocess.check_output(["riscv32-esp-elf-nm", "-C", "--defined-only", str(elf)], text=True)
for s in ("candidate_api_fixture()", "app_main", "ApiEofSocketIngress::step(", "ApiEofSocketIngress::take_unverified(", "decode_http_api(", "decode_mqtt_api(", "decode_websocket_api(", "make_snapmaker_status_request(", "lwip_recv"):
    assert s in symbols, s
# Exact first-party inventory excludes auth bypass, TLS and actuator units.
print("THERMION_CANDIDATE_API_TARGET_LINK " + json.dumps({
    "passed": True, "scope": "API_PREAUTH_SOCKET_AND_SNAPMAKER_QUERY_LINK_ONLY",
    "first_party": found, "sdk_source_count": len(sdk_sources),
    "elf_bytes": elf.stat().st_size, "elf_sha256": digest(elf),
    "map_sha256": digest(mapfile), "sdkconfig_sha256": digest(root / "sdkconfig"),
    "target": "esp32c3", "libc": "Picolibc", "physical_operation_authorized": False,
    "product_link_accepted": False
}, sort_keys=True))
