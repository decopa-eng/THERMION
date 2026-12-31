"""Selected ELF map attribution evidence, not a complete or legally reviewed SBOM."""
from collections import Counter, defaultdict
from pathlib import Path
import re
import subprocess

from selected_dependency_inventory import evidence, normalized

SCOPE = "SELECTED_ELF_ALLOCATED_MAP_INPUT_ATTRIBUTION_PARTIAL"
# GNU readelf -SW is stable for the pinned GNU toolchain. Only positive-sized
# SHF_ALLOC sections, not debugging metadata or discarded inputs, qualify.
SECTION = re.compile(r"^\s*\[\s*\d+\]\s+(\S+)\s+\S+\s+([0-9a-fA-F]+)\s+[0-9a-fA-F]+\s+([0-9a-fA-F]+)\s+[0-9a-fA-F]+\s+([A-Za-z]+)\s+\d+\s+\d+\s+\d+\s*$")
ROW = re.compile(r"^\s+(?:\S+\s+)?(0x[0-9a-fA-F]+)\s+(0x[0-9a-fA-F]+)\s+(.+?)\s*$")
MEMBER = re.compile(r"(.+\.a)\(([^()]+)\)")
OBJECT = re.compile(r".+\.(?:o|obj)")
LICENSE = re.compile(r"^(?:LICENSE|NOTICE|COPYING)(?:[0-9]*)(?:$|[._-].*)", re.I)


def allocated_sections(readelf_text):
    out = {}
    for line in readelf_text.splitlines():
        match = SECTION.fullmatch(line)
        if match and "A" in match[4] and int(match[3], 16):
            name = match[1]
            if name in out:
                raise ValueError("duplicate allocated ELF section")
            out[name] = (int(match[2], 16), int(match[3], 16))
    if not out or ".text" not in out and ".flash.text" not in out:
        raise ValueError("missing allocated ELF text section")
    return out


def union_bytes(intervals):
    total = 0
    end = -1
    for start, stop in sorted(intervals):
        if stop > end:
            total += stop - max(start, end)
            end = stop
    return total


def resolve_input(raw, build, roots):
    path = Path(raw)
    if not path.is_absolute():
        path = build / path
    return normalized(path, roots), path.resolve(strict=True)


def attribution(map_text, sections, build, roots, archives, list_members):
    if map_text.count("Linker script and memory map") != 1:
        raise ValueError("missing or ambiguous linker map body")
    body = map_text.split("Linker script and memory map", 1)[1]
    current = None
    identities = {}
    ignored = Counter()
    covered = defaultdict(list)
    members = {}
    direct = {}
    for line in body.splitlines():
        # GNU ld output section headings start at column zero, unlike
        # input rows. Long input names may wrap to the next indented line.
        if line and not line[0].isspace():
            current = line.split()[0]
            continue
        if current not in sections:
            continue
        match = ROW.fullmatch(line)
        if not match:
            continue
        addr, size, token = int(match[1], 16), int(match[2], 16), match[3]
        a = MEMBER.fullmatch(token)
        is_obj = OBJECT.fullmatch(token)
        if not size or not (a or is_obj):
            continue
        start, length = sections[current]
        if addr < start or addr + size > start + length:
            ignored["outside_elf_section"] += 1
            continue
        try:
            name, path = resolve_input(a[1] if a else token, build, roots)
        except (OSError, ValueError):
            ignored["unresolved_input_path"] += 1
            continue
        if a:
            if name not in archives:
                ignored["archive_not_in_load_inventory"] += 1
                continue
            if name not in members:
                if evidence(path) != archives[name]:
                    raise ValueError("link archive identity changed")
                members[name] = Counter(list_members(path))
            if members[name][a[2]] != 1:
                ignored["archive_member_missing_or_ambiguous"] += 1
                continue
            key = (name, a[2])
        else:
            if name not in direct:
                direct[name] = evidence(path)
            key = (name, "")
        # Aggregate map contributions by exact archive/member or standalone
        # object, retain both raw row sums and union coverage (not equivalent
        # to on-device resource consumption; linker aliases may overlap).
        dest = identities.setdefault(key, defaultdict(list))
        span = (addr, addr + size)
        dest[current].append(span)
        covered[current].append(span)
    if not members or not identities:
        raise ValueError("no matched retained archive members")
    rows = []
    for (name, member), by_section in sorted(identities.items()):
        rows.append({"input":name, "member":member or None,
            "sections":{k:{"map_rows":len(v), "map_row_bytes":sum(b-a for a,b in v),
                            "union_bytes":union_bytes(v)} for k,v in sorted(by_section.items())}})
    section_rows = {}
    for name, (addr, size) in sorted(sections.items()):
        count = union_bytes(covered[name])
        if count > size:
            raise ValueError("section coverage exceeds ELF section")
        section_rows[name] = {"address":addr, "elf_bytes":size, "attributed_union_bytes":count,
                              "unattributed_bytes":size-count}
    if not any(row["sections"].get(".flash.text", row["sections"].get(".text")) for row in rows):
        raise ValueError("no retained text attribution")
    return {"scope":SCOPE,"retained_inputs":rows,"direct_object_evidence":direct,
            "allocated_sections":section_rows,"unresolved_map_rows":dict(ignored),
            "linked_code_attribution_complete":False,
            "coverage_scope":"ELF_ALLOC_SECTION_ADDRESS_UNIONS_NOT_FLASH_OR_RUNTIME_BYTES"}


def toolchain_license_evidence(toolchain):
    out = {}
    for p in sorted(toolchain.rglob("*")):
        if p.is_file() and LICENSE.fullmatch(p.name):
            name = normalized(p,[("toolchain",toolchain)])
            out[name] = evidence(p.resolve(strict=True))
    return out


def sbom_evidence(link, inventory, licenses):
    # This is a custom machine-readable inventory, not an SPDX-conformant
    # document, and NOASSERTION is deliberately not a license conclusion.
    retained = defaultdict(list)
    for row in link["retained_inputs"]:
        retained[row["input"]].append(row["member"])
    components = []
    for name, identity in sorted(inventory["link_archive_inputs"].items()):
        components.append({"build_input":name,"kind":"archive","identity":identity,
            "retention":"MATCHED_ALLOCATED_MAP_MEMBER" if name in retained else "LOAD_INPUT_RETENTION_UNRESOLVED",
            "retained_members":retained[name],"license_concluded":"NOASSERTION"})
    for name, identity in sorted(link["direct_object_evidence"].items()):
        components.append({"build_input":name,"kind":"direct_object","identity":identity,
            "retention":"MATCHED_ALLOCATED_MAP_OBJECT","retained_members":[],"license_concluded":"NOASSERTION"})
    return {"scope":"MACHINE_READABLE_PARTIAL_BUILD_SBOM_EVIDENCE",
            "components":components,
            "toolchain_license_file_evidence":licenses,
            "toolchain_license_disposition":"OBSERVED_FILES_NO_LICENSE_CONCLUSION" if licenses else "NO_LICENSE_FILES_OBSERVED",
            "complete_sbom":False,"license_review_complete":False,
            "toolchain_license_review_complete":False,"linked_code_attribution_complete":False}


def build_retained_inventory(build, sdk, project, managed, toolchain, elf, inventory, readelf, ar):
    roots = [("build",build),("managed",managed),("sdk",sdk),("first_party",project),("toolchain",toolchain)]
    sections = allocated_sections(subprocess.check_output([readelf,"-SW",str(elf)],text=True))
    map_path=build/"thm_selected_runtime.map"
    if evidence(map_path)["sha256"] != inventory["link_map_sha256"]:
        raise ValueError("selected link map identity changed")
    link = attribution(map_path.read_text(encoding="utf-8"),sections,build,roots,
                       inventory["link_archive_inputs"],
                       lambda p:subprocess.check_output([ar,"t",str(p)],text=True).splitlines())
    if not any(row["input"].startswith("build/esp-idf/") for row in link["retained_inputs"]):
        raise ValueError("missing selected SDK retained attribution")
    if not any(row["input"].startswith("toolchain/") for row in link["retained_inputs"]):
        raise ValueError("missing selected toolchain retained attribution")
    licenses=toolchain_license_evidence(toolchain)
    link["elf_sha256"]=evidence(elf)["sha256"]
    link["link_map_sha256"]=inventory["link_map_sha256"]
    return link,sbom_evidence(link,inventory,licenses)
