"""Inspect only archive members first listed in the matched mock linker MAP.

A member containing an exact global definition is corroborating evidence, not
proof of final relocation selection, executed code, or physical authority.
"""
import hashlib
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

import symbol_inventory
import archive_section_inventory


SCOPE = "MOCK_MAP_FIRST_LISTED_ARCHIVE_MEMBER_DEFINITION_OBSERVATION"


def require(ok, message):
    if not ok:
        raise ValueError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def candidate(file_string, build, toolchain):
    match = re.fullmatch(r"([^()]+\.a)\(([A-Za-z0-9_.+-]+)\)", file_string)
    require(match is not None, "unsupported archive candidate")
    path, member = match.groups()
    require(member not in (".", "..") and not member.startswith("-"),
            "unsafe archive member name")
    archive = Path(path)
    if archive.is_absolute():
        archive = archive.resolve()
        root = (toolchain / "picolibc").resolve()
        require(archive.is_relative_to(root), "archive outside pinned toolchain")
        identity = "<TOOLCHAIN>/picolibc/" + archive.relative_to(root).as_posix()
    else:
        require(".." not in archive.parts, "relative archive traversal")
        root = (build / "esp-idf").resolve()
        archive = (build / archive).resolve()
        require(archive.is_relative_to(root), "archive outside SDK build")
        identity = "<BUILD>/esp-idf/" + archive.relative_to(root).as_posix()
    require(archive.is_file(), "archive candidate missing")
    return archive, member, identity


def unique_member(listing, member):
    require(listing.decode("utf-8").splitlines().count(member) == 1,
            "archive member absent or ambiguous")


def observe(map_report, build, toolchain, inspect_member):
    require(map_report["scope"] == "GNU_LD_MAP_EXACT_EXTERNAL_NAME_ROWS_ONLY"
            and map_report["table_present"] is True, "archive input scope")
    require(type(map_report["observed_names"]) is int and
            map_report["observed_names"] == map_report["selected_names"] ==
            len(map_report["records"]), "archive input coverage")
    records = []
    names = set()
    cache = {}
    for row in map_report["records"]:
        name = row["symbol"]
        require(row["status"] == "ROW_OBSERVED" and
                re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", name) and
                name not in names, "archive input row")
        names.add(name)
        archive, member, identity = candidate(row["first_listed_file"], build, toolchain)
        key = (archive, member)
        if key not in cache:
            cache[key] = inspect_member(archive, member)
        observation = cache[key]
        kind = observation["definitions"].get(name)
        require(kind is None or kind not in ("U", "w", "v"),
                "archive definition kind")
        records.append({"symbol": name, "archive": identity, "member": member,
                        "archive_sha256": observation["archive_sha256"],
                        "member_sha256": observation["member_sha256"],
                        "section_observation": observation["section_observation"],
                        "definition_kind": kind,
                        "status": "EXACT_GLOBAL_DEFINITION_OBSERVED" if kind
                                  else "EXACT_GLOBAL_DEFINITION_NOT_OBSERVED"})
    return {"scope": SCOPE, "selected_names": len(records),
            "exact_definitions_observed": sum(r["definition_kind"] is not None for r in records),
            "records": records, "provider_identity_verified": False,
            "final_link_resolution_verified": False, "runtime_measured": False,
            "physical_operation_authorized": False}


def capture(map_report, build):
    require(build in (Path("/work/target_mock/build"), Path("/work-alt/target_mock/build")),
            "archive capture outside disposable build")
    ar = shutil.which("riscv32-esp-elf-ar")
    nm = shutil.which("riscv32-esp-elf-nm")
    require(ar is not None and nm is not None, "target archive tools unavailable")
    ar, nm = Path(ar).resolve(), Path(nm).resolve()
    require(ar.parent == nm.parent and ar.parent.name == "bin",
            "archive toolchain identity")
    toolchain = ar.parent.parent

    def run(*args):
        return subprocess.run([str(a) for a in args], check=True,
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout

    def inspect(archive, member):
        before = digest(archive.read_bytes())
        unique_member(run(ar, "t", archive), member)
        raw = run(ar, "p", archive, member)
        require(len(raw) >= 20 and raw[:6] == b"\x7fELF\x01\x01" and
                int.from_bytes(raw[16:18], "little") == 1 and
                int.from_bytes(raw[18:20], "little") == 243,
                "archive member not a little-endian RISC-V ELF32 relocatable")
        with tempfile.TemporaryDirectory(prefix="thm-archive-") as directory:
            obj = Path(directory) / "member.o"
            obj.write_bytes(raw)
            definitions = symbol_inventory.parse_nm(
                run(nm, "-P", "-g", "--defined-only", obj).decode("utf-8"))
        require(digest(archive.read_bytes()) == before, "archive changed during observation")
        return {"archive_sha256": before, "member_sha256": digest(raw),
                "definitions": definitions, "section_observation": archive_section_inventory.observe(raw)}

    return observe(map_report, build, toolchain, inspect)
