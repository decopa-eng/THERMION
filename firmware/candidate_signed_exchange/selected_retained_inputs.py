"""Selected ELF map attribution evidence, not a complete or legally reviewed SBOM."""
from collections import Counter, defaultdict
from selected_archive_occurrences import (archive_occurrences, allocated_member_sections, compile_object_index,
                                          compile_match, symbol_evidence, member_symbol_evidence,
                                          corroborate_duplicate)
from pathlib import Path
import re
import subprocess

from selected_dependency_inventory import evidence, normalized

SCOPE = "SELECTED_ELF_ALLOCATED_MAP_INPUT_ATTRIBUTION_PARTIAL"
# GNU readelf -SW is stable for the pinned GNU toolchain. Only positive-sized
# SHF_ALLOC sections, not debugging metadata or discarded inputs, qualify.
SECTION = re.compile(r"^\s*\[\s*\d+\]\s+(\S+)\s+\S+\s+([0-9a-fA-F]+)\s+[0-9a-fA-F]+\s+([0-9a-fA-F]+)\s+[0-9a-fA-F]+\s+([A-Za-z]+)\s+\d+\s+\d+\s+\d+\s*$")
ROW = re.compile(r"^\s+(?:(\S+)\s+)?(0x[0-9a-fA-F]+)\s+(0x[0-9a-fA-F]+)\s+(.+?)\s*$")
WRAPPED = re.compile(r"^\s+(\.\S+|COMMON)\s*$")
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


def uncovered_spans(start, stop, intervals):
    # Exact complement of positively attributed address spans. Uncovered
    # bytes are NOT automatically code, padding, or unaccounted runtime RAM.
    gaps=[]
    cursor=start
    for left,right in sorted(intervals):
        if left<start or right>stop or left>=right:
            raise ValueError("invalid allocated interval")
        if left>cursor:
            gaps.append([cursor,left])
        cursor=max(cursor,right)
    if cursor<stop:
        gaps.append([cursor,stop])
    return gaps


def resolve_input(raw, build, roots):
    path = Path(raw)
    if not path.is_absolute():
        path = build / path
    return normalized(path, roots), path.resolve(strict=True)


def attribution(map_text, sections, build, roots, archives, inspect_archive, inspect_sections, compiled,
                inspect_symbols=None, final_symbols=()):
    if map_text.count("Linker script and memory map") != 1:
        raise ValueError("missing or ambiguous linker map body")
    body = map_text.split("Linker script and memory map", 1)[1]
    # Symbols in the actual memory-map body, not the discarded section list.
    map_symbols = defaultdict(set)
    output = None
    for line in body.splitlines():
        if line and not line[0].isspace():
            output = line.split()[0]
        elif output in sections:
            m = re.fullmatch(r"\s+(0x[0-9a-fA-F]+)\s+([^\s=]+)\s*", line)
            if m:
                map_symbols[(output, int(m[1], 16))].add(m[2])
    current = None
    identities = {}
    ignored = Counter()
    covered = defaultdict(list)
    members = {}
    direct = {}
    pending = None
    details = []
    resolved = []
    occurrence_records = {}
    section_cache = {}
    symbol_cache = {}
    historical_ambiguous = 0
    for line in body.splitlines():
        # GNU ld output section headings start at column zero, unlike
        # input rows. Long input names may wrap to the next indented line.
        if line and not line[0].isspace():
            current = line.split()[0]
            pending = None
            continue
        if current not in sections:
            continue
        wrapped=WRAPPED.fullmatch(line)
        if wrapped:
            pending=wrapped[1]
            continue
        match = ROW.fullmatch(line)
        input_section=(match[1] or pending) if match else None
        pending=None
        if not match:
            continue
        addr, size, token = int(match[2], 16), int(match[3], 16), match[4]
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
                members[name] = inspect_archive(path)
            candidates=members[name].get(a[2],[])
            detail={"input":name,"member":a[2],"input_section":input_section,
                    "output_section":current,"address":addr,"bytes":size}
            if len(candidates)!=1:
                historical_ambiguous+=1
                if not candidates:
                    ignored["archive_member_missing"]+=1
                    details.append({**detail,"reason":"archive_member_missing","candidates":[]})
                    continue
                # Same-name members: choose ONLY if exactly one occurrence
                # has this positive allocated input section. Never infer from
                # row size (relaxation/merge) or map appearance order.
                matches=[]
                inspectable=True
                for occurrence in candidates:
                    ck=(name,occurrence["payload_offset"])
                    if ck not in section_cache:
                        section_cache[ck]=inspect_sections(path,occurrence)
                    if section_cache[ck] is None:
                        inspectable=False
                    elif input_section in section_cache[ck]:
                        matches.append(occurrence)
                corroboration = None
                chosen = None
                if inspectable and len(matches) > 1 and inspect_symbols is not None:
                    observations = []
                    for candidate in matches:
                        ck = (name, candidate["payload_offset"])
                        if ck not in symbol_cache:
                            symbol_cache[ck] = inspect_symbols(path, candidate)
                        observations.append((candidate, symbol_cache[ck]))
                    chosen, corroboration = corroborate_duplicate(
                        input_section, current, addr, size, map_symbols[(current, addr)],
                        final_symbols, observations)
                if inspectable and len(matches) == 1:
                    occurrence = matches[0]
                    resolved.append({**detail,"occurrence":occurrence,"reason":"UNIQUE_POSITIVE_ALLOCATED_INPUT_SECTION"})
                elif chosen is not None:
                    occurrence = next(row for row in matches if row["occurrence"] == chosen)
                    resolved.append({**detail,"occurrence":occurrence,
                                     "reason":"UNIQUE_OBJECT_MAP_FINAL_ELF_SYMBOL","corroboration":corroboration})
                else:
                    ignored["archive_member_duplicate_unresolved"]+=1
                    details.append({**detail,"reason":"archive_member_duplicate_unresolved",
                                    "candidates":candidates,"section_matches":[x["occurrence"] for x in matches],
                                    "corroboration":corroboration})
                    continue
            else:
                occurrence=candidates[0]
            key = (name, a[2], occurrence["occurrence"])
            occurrence_records[key]=occurrence
        else:
            if name not in direct:
                direct[name] = evidence(path)
            key = (name, "", 0)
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
    for (name, member, ordinal), by_section in sorted(identities.items()):
        occurrence=occurrence_records[(name,member,ordinal)] if member else direct[name]
        rows.append({"input":name, "member":member or None,
            "archive_occurrence":occurrence if member else None,
            "compile_match":compile_match(occurrence,compiled),
            "sections":{k:{"map_rows":len(v), "map_row_bytes":sum(b-a for a,b in v),
                            "union_bytes":union_bytes(v),"map_spans":[[a,b] for a,b in sorted(v)]} for k,v in sorted(by_section.items())}})
    section_rows = {}
    for name, (addr, size) in sorted(sections.items()):
        count = union_bytes(covered[name])
        if count > size:
            raise ValueError("section coverage exceeds ELF section")
        section_rows[name] = {"address":addr, "elf_bytes":size, "attributed_union_bytes":count,
                              "unattributed_bytes":size-count,"unattributed_spans":uncovered_spans(addr,addr+size,covered[name])}
    if not any(row["sections"].get(".flash.text", row["sections"].get(".text")) for row in rows):
        raise ValueError("no retained text attribution")
    return {"scope":SCOPE,"retained_inputs":rows,"direct_object_evidence":direct,
            "allocated_sections":section_rows,"unresolved_map_rows":dict(ignored),
            "historical_name_ambiguous_or_missing_rows":historical_ambiguous,
            "resolved_duplicate_rows":resolved,"unresolved_member_rows":details,
            "compile_match_scope":"EXACT_OBJECT_BYTES_NOT_BASENAME_OR_LICENSE_CONCLUSION",
            "linked_code_attribution_complete":False,
            "coverage_scope":"ELF_ALLOC_SECTION_ADDRESS_UNIONS_NOT_FLASH_OR_RUNTIME_BYTES"}


def toolchain_license_evidence(toolchain):
    out = {}
    for p in sorted(toolchain.rglob("*")):
        if p.is_file() and LICENSE.fullmatch(p.name):
            name = normalized(p,[("toolchain",toolchain)])
            out[name] = evidence(p.resolve(strict=True))
    return out


def classify_provenance(row, inventory):
    match = row["compile_match"]["status"]
    if match == "UNIQUE_EXACT_COMPILE_OUTPUT_BYTES":
        return {"status":"EXACT_COMPILED_OBJECT_SOURCE", "archive_identity":None}
    if match == "AMBIGUOUS_IDENTICAL_COMPILE_OUTPUTS":
        return {"status":"AMBIGUOUS_COMPILE_OUTPUT_SOURCE", "archive_identity":None}
    name = row["input"]
    identity = inventory["link_archive_inputs"].get(name)
    if row["member"] is not None and identity:
        if name.startswith("toolchain/"):
            return {"status":"EXACT_TOOLCHAIN_DISTRIBUTION_ARCHIVE_MEMBER", "archive_identity":identity}
        if name.startswith("sdk/components/"):
            return {"status":"EXACT_SDK_DISTRIBUTION_ARCHIVE_MEMBER", "archive_identity":identity}
        if name.startswith("managed/"):
            return {"status":"EXACT_MANAGED_DISTRIBUTION_ARCHIVE_MEMBER", "archive_identity":identity}
    return {"status":"UNKNOWN_SOURCE_NO_EXACT_COMPILE_OUTPUT", "archive_identity":None}


SPDX_LINE = re.compile(r"^\s*(?://+|/\*+|\*|#|;)\s*SPDX-License-Identifier:\s*([^*\r\n]+?)(?:\s*\*/)?\s*$")


def observed_source_license_tags(source, identity, roots):
    # A source declaration is an observation, not an effective license
    # or a legal conclusion. Only exact compile-source bytes may be read.
    label, _, rel = source.partition("/")
    base = next((base for root, base in roots if root == label), None)
    if base is None or not rel:
        raise ValueError("unclassified observed source")
    path = (base / rel).resolve(strict=True)
    if not path.is_relative_to(base) or evidence(path) != identity:
        raise ValueError("source identity changed before observation")
    with path.open("rb") as handle:
        head = handle.read(16384).decode("utf-8", errors="replace")
    tags = sorted({m[1].strip() for line in head.splitlines()
                   if (m := SPDX_LINE.fullmatch(line)) and 0 < len(m[1].strip()) <= 256})
    return {"source":source,"source_sha256":identity["sha256"],
            "observed_spdx_identifiers":tags,
            "scope":"EXACT_SOURCE_HEADER_DECLARATION_OBSERVATION_ONLY"}


def component_license_observations(name, retained_rows, inventory, licenses, source_tags=None):
    families=set()
    # SDK archive directory alone is a component-location observation,
    # not proof of source identity or an effective license.
    parts=name.split("/")
    if len(parts)>3 and parts[:2]==["build","esp-idf"] and parts[2] in inventory.get("sdk_component_dispositions",{}):
        families.add("sdk/components/"+parts[2])
    if len(parts)>3 and parts[:2]==["sdk","components"]:
        families.add("/".join(parts[:3]))
    for row in retained_rows:
        match=row["compile_match"]
        if match["status"]!="UNIQUE_EXACT_COMPILE_OUTPUT_BYTES":
            continue
        source=match["candidates"][0]["source"].split("/")
        if source[:2]==["sdk","components"] and len(source)>3:
            families.add("/".join(source[:3]))
        elif source[0]=="managed":
            families.add("managed")
    if parts[0]=="toolchain":
        # Only explicit family locations / well-known compiler runtime
        # archive names. libc/libm without a family marker remain unknown.
        if "picolibc" in parts:
            families.add("toolchain/share/licenses/picolibc")
        elif "newlib" in parts:
            families.add("toolchain/share/licenses/newlib")
        elif "gcc" in parts or parts[-1] in ("libgcc.a","libstdc++.a","libsupc++.a"):
            families.add("toolchain/share/licenses/gcc")
    available={**inventory.get("license_file_evidence",{}),**licenses}
    paths=sorted(k for k in available if any(k.startswith(f+"/") for f in families) and available[k]["bytes"]>0)
    exact_sources=sorted({r["compile_match"]["candidates"][0]["source"] for r in retained_rows
                          if r["compile_match"]["status"]=="UNIQUE_EXACT_COMPILE_OUTPUT_BYTES"})
    tags=[source_tags[s] for s in exact_sources if source_tags and s in source_tags
          and source_tags[s]["observed_spdx_identifiers"]]
    # SDK-root license files are distribution context, NOT evidence that
    # the root license applies to any particular component/member.
    shared=sorted(k for k in available if k.startswith("sdk/") and k.count("/")==1
                  and available[k]["bytes"]>0 and any(f.startswith("sdk/components/") for f in families))
    return {"scope":"OBSERVED_COMPONENT_LOCATION_OR_MATCHED_SOURCE_NO_LICENSE_CONCLUSION",
            "component_families":sorted(families),"observed_license_paths":paths,
            "observed_source_license_tags":tags,"observed_sdk_distribution_license_paths":shared,
            "disposition":"OBSERVED_FILES_NO_CONCLUSION" if paths else "NO_COMPONENT_LICENSE_FILE_MATCHED"}


def sbom_evidence(link, inventory, licenses, source_tags=None):
    # This is a custom machine-readable inventory, not an SPDX-conformant
    # document, and NOASSERTION is deliberately not a license conclusion.
    retained = defaultdict(list)
    for row in link["retained_inputs"]:
        retained[row["input"]].append(row)
    components = []
    for name, identity in sorted(inventory["link_archive_inputs"].items()):
        components.append({"build_input":name,"kind":"archive","identity":identity,
            "retention":"MATCHED_ALLOCATED_MAP_MEMBER" if name in retained else "LOAD_INPUT_RETENTION_UNRESOLVED",
            "retained_members":[{"member":r["member"],"occurrence":r["archive_occurrence"]["occurrence"]} for r in retained[name]],
            "license_observations":component_license_observations(name,retained[name],inventory,licenses,source_tags),
            "license_concluded":"NOASSERTION"})
    for name, identity in sorted(link["direct_object_evidence"].items()):
        components.append({"build_input":name,"kind":"direct_object","identity":identity,
            "retention":"MATCHED_ALLOCATED_MAP_OBJECT","retained_members":[],
            "license_observations":component_license_observations(name,retained[name],inventory,licenses,source_tags),
            "license_concluded":"NOASSERTION"})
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
    compiled,unavailable=compile_object_index(build,roots,inventory)
    link = attribution(map_path.read_text(encoding="utf-8"),sections,build,roots,
                       inventory["link_archive_inputs"],lambda p:archive_occurrences(p,ar),
                       lambda p,o:allocated_member_sections(p,o,readelf),compiled,
                       lambda p,o:member_symbol_evidence(p,o,readelf),
                       symbol_evidence(subprocess.check_output(
                           [readelf,"-SW","-sW",str(elf)],text=True))["symbols"])
    link["compile_output_unavailable_count"]=unavailable
    if not any(row["input"].startswith("build/esp-idf/") for row in link["retained_inputs"]):
        raise ValueError("missing selected SDK retained attribution")
    if not any(row["input"].startswith("toolchain/") for row in link["retained_inputs"]):
        raise ValueError("missing selected toolchain retained attribution")
    licenses=toolchain_license_evidence(toolchain)
    source_tags={}
    for row in link["retained_inputs"]:
        row["source_provenance"]=classify_provenance(row,inventory)
        if row["compile_match"]["status"]=="UNIQUE_EXACT_COMPILE_OUTPUT_BYTES":
            source=row["compile_match"]["candidates"][0]["source"]
            if source not in source_tags:
                source_tags[source]=observed_source_license_tags(source,inventory["compile_input_files"][source],roots)
    link["source_provenance_scope"]="EXACT_ARCHIVE_DISTRIBUTION_OR_COMPILE_BYTES_NOT_BUILD_OR_LICENSE_CONCLUSION"
    link["elf_sha256"]=evidence(elf)["sha256"]
    link["link_map_sha256"]=inventory["link_map_sha256"]
    return link,sbom_evidence(link,inventory,licenses,source_tags)
