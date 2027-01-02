"""Create and verify a local, non-installable selected app evidence archive.

Use the exact source checkout, pinned esptool, and firmware/update_mock on
PYTHONPATH for the shared read-only partition inspector (as in target CI).
The public assembly command is POSIX/local-only and requires externally
trusted expected source and digest, and exact same-build inputs:
    selected_quarantine_package.py assemble --app APP --manifest MANIFEST
        --inventory INVENTORY --output ZIP --expected-source COMMIT
        --expected-sha256 SHA256
Use a trusted local directory; no cross-build byte reproducibility claim.
The existing read-only verification CLI remains: ZIP --expected-source
COMMIT --expected-sha256 SHA256. Neither command installs or uploads.
"""
import hashlib
import io
import json
import os
import stat
from contextlib import contextmanager
import secrets
from pathlib import Path
import re
import zipfile
from selected_spdx import PATH as SPDX_PATH, MAX_SBOM, build_spdx, validate_spdx

MAX_MANIFEST = 2 * 1024 * 1024
MAX_INVENTORY = 4 * 1024 * 1024
MAX_APP = 1024 * 1024  # current verified factory slot policy
NAMES = ("README.txt", "selected-app.bin", "selected-quarantine-manifest.json",
         "selected-dependency-inventory.json", SPDX_PATH, "SHA256SUMS")
README = (
    "THERMION — QUARANTINED OFFLINE EVIDENCE ONLY\n"
    "Not a released firmware, installer, flash package, or OTA package.\n"
    "Selected unconfigured non-actuating profile; no field or device compatibility evidence.\n"
    "Do not install, flash, upload, energize, or apply as an update. The binary is app-only.\n"
    "No bootloader, partition-table binary, external credentials, or USB flasher is included.\n"
    "Ordered partition metadata and app header flash declarations are checked; fit and declarations are build evidence only. Device geometry, secure boot, OTA, recovery,\n"
    "license review, independent acceptance, and physical/product qualification remain open.\n"
    "The dependency inventory and SPDX 2.3 metadata export describe partial build inputs; no complete SBOM or license conclusion.\n"
    "The SPDX file is generated from the exact inventory and app, not a release or distribution license grant.\n"
    "If already installed unexpectedly, do not operate the device; follow an authorized\n"
    "hardware-specific recovery procedure with an approved artifact and operator.\n"
).encode("utf-8")
FALSE_FLAGS = ("artifact_uploaded", "authenticated", "device_compatibility_verified",
               "write_authorized", "ota_admitted", "runtime_executed", "release_authorized",
               "product_acceptance")


def sha(data):
    return hashlib.sha256(data).hexdigest()


@contextmanager
def strict_parent(path):
    """Open each directory component without following symlinks (POSIX).

    The assembly command requires a trusted local directory and refuses
    unsupported filesystem primitives instead of falling back to an unsafe
    path walk. Directory descriptors also prevent ancestor path replacement
    from redirecting the subsequent input open or output publication.
    """
    path=Path(path)
    if not path.name or ".." in path.parts:
        raise ValueError("refused artifact path")
    required={os.open,os.link,os.unlink}
    if (not hasattr(os,"O_NOFOLLOW") or not hasattr(os,"O_DIRECTORY")
            or not required.issubset(os.supports_dir_fd)
            or os.link not in os.supports_follow_symlinks):
        raise ValueError("safe local assembly filesystem primitives unavailable")
    flags=os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW
    fd=os.open(path.anchor or ".",flags)
    try:
        for component in path.parent.parts:
            if component==path.anchor:
                continue
            child=os.open(component,flags,dir_fd=fd)
            os.close(fd)
            fd=child
        yield fd,path.name
    finally:
        os.close(fd)


def read_snapshot(fd,limit):
    # Reject nonregular descriptors before fdopen: fdopen may itself fail
    # on a directory without transferring/closing the incoming descriptor.
    try:
        before=os.fstat(fd)
        if not stat.S_ISREG(before.st_mode) or before.st_size>limit:
            raise ValueError("refused artifact input")
        source=os.fdopen(fd,"rb")
    except BaseException:
        os.close(fd)
        raise
    with source:
        data=source.read(limit+1)
        after=os.fstat(source.fileno())
        if (len(data)>limit or len(data)!=before.st_size or
            (before.st_size,before.st_mtime_ns,before.st_ctime_ns)!=(after.st_size,after.st_mtime_ns,after.st_ctime_ns)):
            raise ValueError("artifact input changed during read")
        return data


def bounded_read(path, limit, *, strict=False):
    path=Path(path)
    flags=os.O_RDONLY | getattr(os,"O_BINARY",0) | getattr(os,"O_NOFOLLOW",0) | getattr(os,"O_NONBLOCK",0)
    if strict:
        with strict_parent(path) as (parent,name):
            return read_snapshot(os.open(name,flags,dir_fd=parent),limit)
    if path.is_symlink():
        raise ValueError("refused artifact input")
    return read_snapshot(os.open(path,flags),limit)


def strict_json(raw):
    def pairs(items):
        result={}
        for key,value in items:
            if key in result:
                raise ValueError("duplicate JSON key")
            result[key]=value
        return result
    def invalid_constant(value):
        raise ValueError("nonfinite JSON value")
    return json.loads(raw,object_pairs_hook=pairs,parse_constant=invalid_constant)


def validate_retained_semantics(inv, summary):
    """Cross-check structure, not the authenticity of supplied hashes."""
    from collections import Counter, defaultdict
    from selected_retained_inputs import (component_license_observations, union_bytes, uncovered_spans,
                                          recompute_linker_gap, UNRESOLVED_INPUT_REASONS, validate_source_license_observations)
    def integer(value, minimum=0):
        return type(value) is int and value >= minimum
    def identity(value):
        return isinstance(value, dict) and integer(value.get("bytes"),1) and isinstance(value.get("sha256"),str) and re.fullmatch(r"[0-9a-f]{64}",value["sha256"])
    link=inv["retained_link_evidence"]
    sbom=inv["sbom_evidence"]
    archives=inv["link_archive_inputs"]
    direct=link.get("direct_object_evidence",{})
    sections=link["allocated_sections"]
    if not sections or set(archives)&set(direct) or any(not identity(x) for x in [*archives.values(),*direct.values()]):
        raise ValueError("invalid retained input identity")
    source_files=inv.get("compile_input_files",{})
    rows=defaultdict(list); identities=set(); offsets=set(); coverage=defaultdict(list); occurrence_spans={}
    for section in sections.values():
        if (not integer(section.get("address")) or not integer(section.get("elf_bytes"),1)
            or section["address"]+section["elf_bytes"]>(1 << 32)
            or not integer(section.get("attributed_union_bytes")) or not integer(section.get("unattributed_bytes"))
            or section["attributed_union_bytes"]+section["unattributed_bytes"]!=section["elf_bytes"]):
            raise ValueError("invalid allocated section coverage")
    for row in link["retained_inputs"]:
        name=row["input"];member=row["member"];occ=row.get("archive_occurrence")
        if member is not None:
            if (not isinstance(member,str) or not member or name not in archives or not identity(occ)
                or not integer(occ.get("occurrence"),1) or not integer(occ.get("payload_offset"),68)
                or occ["payload_offset"]+occ["bytes"]>archives[name]["bytes"]):
                raise ValueError("invalid retained archive occurrence")
            key=(name,member,occ["occurrence"])
            at=(name,occ["payload_offset"])
            if at in offsets:
                raise ValueError("duplicate retained archive payload offset")
            offsets.add(at)
        else:
            if name not in direct or occ is not None:
                raise ValueError("invalid retained direct object")
            key=(name,None,0)
        if key in identities:
            raise ValueError("duplicate retained occurrence identity")
        identities.add(key)
        match=row["compile_match"];candidates=match["candidates"]
        status="UNIQUE_EXACT_COMPILE_OUTPUT_BYTES" if len(candidates)==1 else (
               "AMBIGUOUS_IDENTICAL_COMPILE_OUTPUTS" if candidates else "NO_EXACT_COMPILE_OUTPUT")
        if match["status"]!=status:
            raise ValueError("compile match cardinality mismatch")
        seen=set()
        for candidate in candidates:
            src=candidate["source"];obj=candidate["object"]
            if (src not in source_files or candidate["source_sha256"]!=source_files[src]["sha256"]
                or not obj.startswith("build/") or (src,obj) in seen):
                raise ValueError("unbound compile match source")
            seen.add((src,obj))
        if not row.get("sections"):
            raise ValueError("missing retained allocated spans")
        for name_section,v in row["sections"].items():
            if (name_section not in sections or not integer(v.get("map_rows"),1)
                or not integer(v.get("map_row_bytes"),1) or not integer(v.get("union_bytes"),1)
                or v["union_bytes"]>v["map_row_bytes"] or v["union_bytes"]>sections[name_section]["attributed_union_bytes"]):
                raise ValueError("invalid retained span accounting")
            sec=sections[name_section]; spans=v.get("map_spans")
            if (not isinstance(spans,list) or len(spans)!=v["map_rows"]
                or any(not isinstance(span,list) or len(span)!=2
                       or not all(integer(x) for x in span)
                       or not sec["address"]<=span[0]<span[1]<=sec["address"]+sec["elf_bytes"] for span in spans)
                or spans!=sorted(spans)
                or sum(b-a for a,b in spans)!=v["map_row_bytes"]
                or union_bytes(spans)!=v["union_bytes"]):
                raise ValueError("invalid exact retained map spans")
            coverage[name_section].extend(spans)
            occurrence_spans[(key,name_section)]={tuple(x) for x in spans}
        rows[name].append(row)
    if not rows:
        raise ValueError("retained span coverage incomplete")
    gap_lines=set(); unresolved_counts=Counter()
    for k,v in sections.items():
        spans=coverage[k]
        missing=uncovered_spans(v["address"],v["address"]+v["elf_bytes"],spans)
        if (v["attributed_union_bytes"]!=union_bytes(spans)
            or v.get("unattributed_spans")!=missing
            or v["unattributed_bytes"]!=sum(b-a for a,b in missing)):
            raise ValueError("allocated section union or gap mismatch")
        gap=v.get("linker_gap_evidence")
        if not isinstance(gap,dict) or not isinstance(gap.get("elf_section_row"),str):
            raise ValueError("missing exact ELF linker gap evidence")
        actual=recompute_linker_gap(k,v["address"],v["address"]+v["elf_bytes"],
                                   gap["elf_section_row"],spans,gap.get("fill_rows"),gap.get("unresolved_input_rows"))
        if (json.dumps(gap,sort_keys=True,separators=(",",":"))!=json.dumps(actual,sort_keys=True,separators=(",",":"))
            or actual["explicit_fill_bytes"]+actual["unexplained_bytes"]!=v["unattributed_bytes"]):
            raise ValueError("linker gap disposition mismatch")
        for row in [*actual["fill_rows"],*actual["unresolved_input_rows"]]:
            if row["line"] in gap_lines:
                raise ValueError("duplicate linker map evidence line")
            gap_lines.add(row["line"])
        unresolved_counts.update(row["reason"] for row in actual["unresolved_input_rows"])
    for reason in UNRESOLVED_INPUT_REASONS:
        counted=link["unresolved_map_rows"].get(reason,0)
        if not integer(counted) or (unresolved_counts[reason]>counted if reason=="outside_elf_section" else unresolved_counts[reason]!=counted):
            raise ValueError("unresolved linker input accounting mismatch")
    # Every previously ambiguous row claimed resolved must be present
    # in the exact occurrence and section, not just in an aggregate count.
    resolved_keys=set()
    for detail in link["resolved_duplicate_rows"]:
        occ=detail["occurrence"]
        key=(detail["input"],detail["member"],occ["occurrence"])
        address=detail["address"]; length=detail["bytes"]; section=detail["output_section"]
        distinct=(key,section,address,length,detail.get("input_section"))
        if (not integer(address) or not integer(length,1) or distinct in resolved_keys
            or detail.get("reason") not in ("UNIQUE_POSITIVE_ALLOCATED_INPUT_SECTION","UNIQUE_OBJECT_MAP_FINAL_ELF_SYMBOL")
            or (address,address+length) not in occurrence_spans.get((key,section),set())):
            raise ValueError("resolved occurrence span mismatch")
        actual=next((r["archive_occurrence"] for r in rows[detail["input"]] if r["member"]==detail["member"] and r["archive_occurrence"]["occurrence"]==occ["occurrence"]),None)
        if actual!=occ:
            raise ValueError("resolved occurrence identity mismatch")
        resolved_keys.add(distinct)
    if set(direct)!=set(n for n in rows if n in direct):
        raise ValueError("direct object retention mismatch")
    if summary.get("matched_archive_count")!=len(set(rows)&set(archives)) or summary.get("retained_direct_objects")!=len(direct):
        raise ValueError("retained input count mismatch")
    source_tags=sbom["source_license_observations"]
    validate_source_license_observations(source_tags,link["retained_inputs"],inv)
    components=sbom["components"]
    if len(components)!=len(archives)+len(direct):
        raise ValueError("component input count mismatch")
    seen=set()
    for component in components:
        name=component["build_input"]
        if name in seen or name not in archives and name not in direct:
            raise ValueError("duplicate or unknown component input")
        seen.add(name)
        is_archive=name in archives
        expected_retention=("MATCHED_ALLOCATED_MAP_MEMBER" if rows[name] else "LOAD_INPUT_RETENTION_UNRESOLVED") if is_archive else "MATCHED_ALLOCATED_MAP_OBJECT"
        members=[{"member":r["member"],"occurrence":r["archive_occurrence"]["occurrence"]} for r in rows[name]] if is_archive else []
        if (component["kind"]!=("archive" if is_archive else "direct_object")
            or component["identity"]!=(archives[name] if is_archive else direct[name])
            or component["retention"]!=expected_retention or component["retained_members"]!=members):
            raise ValueError("component retained occurrence mismatch")
        obs=component["license_observations"]
        actual=component_license_observations(name,rows[name],inv,sbom["toolchain_license_file_evidence"],source_tags)
        if actual!=obs:
            raise ValueError("component-specific license routing mismatch")
    if seen!=set(archives)|set(direct):
        raise ValueError("component inventory incomplete")


def validate_build_manifest(m,inv,app):
    """Bind independently observable manifest fields to the inventory.
    The archive is not proof that the claimed build actually occurred."""
    from collections import Counter
    def digest(value):
        return isinstance(value,str) and re.fullmatch(r"[0-9a-f]{64}",value) is not None
    def integer(value, minimum=1):
        return type(value) is int and value>=minimum
    def identity(value):
        return isinstance(value,dict) and integer(value.get("bytes")) and digest(value.get("sha256"))
    def relative(name):
        return isinstance(name,str) and "\\" not in name and all(x not in ("",".","..") for x in name.split("/"))
    if type(m.get("schema_version")) is not int or m["schema_version"]!=7 or m.get("profile")!="SELECTED_NON_ACTUATING_RUNTIME":
        raise ValueError("selected manifest profile")
    # These are the reviewed workflow pins, not a device compatibility claim.
    if m.get("sdk")!={"commit":"051e4c4eb20346e043cdd47bc388fde75ff8af63",
                      "container":"espressif/idf@sha256:2b4f966c37eaedc19542b0637a5f850b2eff9478d8e858192aa0073d92c2dc91",
                      "compiler_version":"15.2.0","target":"esp32c3","language":"gnu++23",
                      "libc":"picolibc","optimization":"size"}:
        raise ValueError("selected SDK profile mismatch")
    for artifact,path in ((m["app_payload"],"thm_selected_runtime.bin"),
                          (m["companion_evidence"]["linked_elf"],"thm_selected_runtime.elf"),
                          (m["companion_evidence"]["partition_table"],"partition_table/partition-table.bin")):
        if not identity(artifact) or artifact.get("path")!=path:
            raise ValueError("companion artifact identity mismatch")
    inputs=m["inputs"]; bindings=m["dependency_inventory"]
    for key in ("sdkconfig_sha256","compile_commands_sha256","dependency_lock_sha256"):
        if not digest(inputs.get(key)):
            raise ValueError("build input digest malformed")
    if inputs["compile_commands_sha256"]!=inv.get("compile_commands_sha256"):
        raise ValueError("compile command digest mismatch")
    sources=inv["compile_input_files"]; groups=inv["compile_groups"]
    if not sources:
        raise ValueError("missing compile source inventory")
    for k,v in sources.items():
        if (not relative(k) or not isinstance(v,dict) or not integer(v.get("bytes"),0)
            or not digest(v.get("sha256")) or (v["bytes"]==0 and v["sha256"]!=sha(b""))
            or k.split("/")[0] not in ("build","sdk","managed","first_party","toolchain")):
            raise ValueError("invalid compile source inventory: "+str(k)[:200])
    empty=sorted(k for k,v in sources.items() if v["bytes"]==0)
    if bindings.get("empty_compile_input_files")!=empty:
        raise ValueError("empty compile source summary mismatch")
    distinct=Counter()
    for source in sources:
        parts=source.split("/")
        if parts[:2]==["sdk","components"] and len(parts)<4:
            raise ValueError("invalid SDK component source")
        group="/".join(parts[:3]) if parts[:2]==["sdk","components"] else parts[0]
        distinct[group]+=1
    if (set(groups)!=set(distinct) or any(not integer(n,distinct[k]) for k,n in groups.items())
        or not integer(inv.get("compile_command_count")) or sum(groups.values())!=inv["compile_command_count"]):
        raise ValueError("compile group accounting mismatch")
    first_party={k.removeprefix("first_party/firmware/"):v["sha256"] for k,v in sources.items()
                 if k.startswith("first_party/firmware/")}
    if (sum(k.startswith("first_party/") for k in sources)!=len(first_party)
        or "candidate_signed_exchange/main/selected_runtime.cpp" not in first_party
        or inputs.get("first_party_source_sha256")!=first_party):
        raise ValueError("first-party compile source binding mismatch")
    licenses=inv["license_file_evidence"]
    from selected_dependency_inventory import validate_license_observations
    components=inv["sdk_component_dispositions"]
    validate_license_observations(licenses,"build_distribution",components)
    component_groups={k.split("/")[2]:n for k,n in groups.items() if k.startswith("sdk/components/")}
    if not component_groups or set(components)!=set(component_groups):
        raise ValueError("SDK component accounting mismatch")
    for k,n in component_groups.items():
        c=components[k]
        if (c.get("compile_units")!=n or type(c.get("compile_units")) is not int
            or type(c.get("component_license_files")) is not int or c["component_license_files"]!=sum(name.startswith("sdk/components/"+k+"/") for name in licenses)
            or c.get("license_review_complete") is not False):
            raise ValueError("SDK component disposition mismatch")
    counts={"compile_commands":inv["compile_command_count"],"unique_compile_sources":len(sources),
            "sdk_component_count":len(components),"archive_input_count":len(inv["link_archive_inputs"]),
            "license_file_count":len(licenses)}
    if (bindings.get("scope")!=inv.get("scope") or bindings.get("link_map_sha256")!=inv.get("link_map_sha256")
        or any(type(bindings.get(k)) is not int or bindings[k]!=v for k,v in counts.items())
        or any(bindings.get(k) is not False for k in ("complete_sbom","license_review_complete","linked_code_attribution_complete","artifact_uploaded"))
        or any(inv.get(k) is not False for k in ("toolchain_license_review_complete","linked_code_attribution_complete","runtime_executed"))):
        raise ValueError("build inventory summary mismatch")
    dep=m["dependency_evidence"]
    if (dep.get("name")!="espressif/libsodium" or dep.get("version")!="1.0.22~1"
        or not digest(dep.get("component_hash")) or not digest(dep.get("tree_sha256"))
        or not integer(dep.get("file_count")) or dep.get("scope")!="RESOLVED_COMPONENT_TREE_AND_LICENSE_FILE_OBSERVATIONS_ONLY"
        or any(dep.get(k) is not False for k in ("complete_sbom","license_review_complete"))
        or not dep.get("license_file_sha256")
        or any(not relative(k) or not digest(v) or licenses.get("managed/"+k,{}).get("sha256")!=v
               for k,v in dep["license_file_sha256"].items())):
        raise ValueError("managed dependency observation mismatch")
    preview=inputs["static_web_preview"]
    if (preview.get("scope")!="STATIC_PREVIEW_ASSET_IN_SELECTED_APP_DROM_ONLY"
        or any(preview.get(k) is not False for k in ("runtime_executed","network_transport_admitted"))
        or preview.get("generated_header_path")!="generated/thermion_web/web_asset_data.hpp"
        or any(not digest(preview.get(k)) for k in ("asset_build_sha256","generated_header_sha256","gzip_sha256","packer_sha256","raw_sha256"))
        or not integer(preview.get("gzip_bytes")) or not integer(preview.get("raw_bytes")) or preview["gzip_bytes"]>len(app)
        or set(preview.get("header_sha256",{}))!={"web_asset.hpp","web_response.hpp"}
        or not all(digest(v) for v in preview["header_sha256"].values())):
        raise ValueError("selected static preview disposition mismatch")

    witness=preview.get("payload_witness")
    if not isinstance(witness,dict):
        raise ValueError("missing selected static preview payload witness")
    from selected_image_identity import audit_static_web_payload
    actual=audit_static_web_payload(app,witness["segment_index"],witness["segment_offset"],preview["gzip_bytes"],preview["raw_bytes"])
    if (witness!=actual or any(preview[k]!=actual[k] for k in ("gzip_bytes","raw_bytes","gzip_sha256","raw_sha256"))):
        raise ValueError("selected static preview app payload mismatch")


def validate_inputs(app, manifest_raw, inventory_raw):
    from selected_image_identity import audit_image_identity, recompute_elf_image_sections
    m=strict_json(manifest_raw)
    inv=strict_json(inventory_raw)
    if m.get("scope")!="QUARANTINED_SELECTED_APP_BUILD_MANIFEST_ONLY" or m.get("archive_created") is not False:
        raise ValueError("wrong manifest scope")
    if any(m.get(k) is not False for k in FALSE_FLAGS):
        raise ValueError("authorization or acceptance mismatch")
    commit=m.get("source_commit")
    if not isinstance(commit,str) or not re.fullmatch(r"[0-9a-f]{40}",commit) or commit=="0"*40 or inv.get("source_commit")!=commit:
        raise ValueError("source identity mismatch")
    p=m["app_payload"]; fit=m["generated_partition_fit"]
    elf=m["companion_evidence"]["linked_elf"]
    table=m["companion_evidence"]["partition_table"]
    if type(p["bytes"]) is not int or p["sha256"]!=sha(app) or p["bytes"]!=len(app):
        raise ValueError("app identity mismatch")
    # Recompute the same non-authentication witness used by the exact C3
    # build audit, rather than trusting self-consistent manifest claims.
    identity=audit_image_identity(app,elf["sha256"])
    if json.dumps(m["image_identity"],sort_keys=True,separators=(",",":"))!=json.dumps(identity,sort_keys=True,separators=(",",":")):
        raise ValueError("recomputed image identity mismatch")
    # The exact generated companion table is not packaged. Recompute its
    # canonical identity and every entry's geometry from ordered metadata,
    # not merely the claimed factory slot and a pair of matching hashes.
    from selected_image_fit import recompute_partition_fit, recompute_flash_parameters
    try:
        actual_fit=recompute_partition_fit(fit["configured_flash_bytes"],
                                            fit["configured_table_offset"],
                                            fit.get("partition_records"),len(app))
    except (ValueError, TypeError, KeyError) as exc:
        raise ValueError("not a fitting factory app: " + str(exc)) from exc
    if (json.dumps(fit,sort_keys=True,separators=(",",":"))!=json.dumps(actual_fit,sort_keys=True,separators=(",",":"))
        or not 0<len(app)<=MAX_APP or actual_fit["app_slot"]["size"]>MAX_APP
        or type(table["bytes"]) is not int or table["bytes"]!=actual_fit["table_bytes"]
        or table["sha256"]!=actual_fit["table_sha256"]):
        raise ValueError("not a fitting factory app: partition evidence mismatch")
    flash=m.get("generated_flash_parameters")
    if not isinstance(flash,dict):
        raise ValueError("missing selected app flash declaration")
    actual_flash=recompute_flash_parameters(app,flash.get("sdkconfig_observation"),actual_fit)
    if json.dumps(flash,sort_keys=True,separators=(",",":"))!=json.dumps(actual_flash,sort_keys=True,separators=(",",":")):
        raise ValueError("recomputed selected app flash declaration mismatch")
    binding=m["dependency_inventory"]
    if binding["sha256"]!=sha(inventory_raw) or binding["bytes"]!=len(inventory_raw):
        raise ValueError("dependency inventory identity mismatch")
    if inv.get("scope")!="SELECTED_BUILD_INPUT_INVENTORY_NOT_LINKED_CODE_OR_LICENSE_ACCEPTANCE" or any(inv.get(k) is not False for k in ("complete_sbom","license_review_complete","release_authorized","write_authorized","artifact_uploaded")):
        raise ValueError("dependency inventory scope mismatch")
    validate_build_manifest(m,inv,app)
    # Exact retained-span inventory schema: bind map, ELF and occurrence identities as well as the
    # archive bytes. Do not accept a legacy or promoted SBOM disposition.
    link=inv.get("retained_link_evidence",{})
    sbom=inv.get("sbom_evidence",{})
    summary=binding.get("retained_link_evidence",{})
    if type(inv.get("schema_version")) is not int or inv["schema_version"] not in (6,7) or link.get("scope")!="SELECTED_ELF_ALLOCATED_MAP_INPUT_ATTRIBUTION_PARTIAL" or sbom.get("scope")!="MACHINE_READABLE_PARTIAL_BUILD_SBOM_EVIDENCE":
        raise ValueError("retained input evidence scope")
    if link.get("elf_sha256")!=m["image_identity"]["embedded_elf_sha256"] or link.get("elf_sha256")!=m["companion_evidence"]["linked_elf"]["sha256"] or link.get("elf_sha256")!=summary.get("elf_sha256") or link.get("link_map_sha256")!=inv.get("link_map_sha256") or link.get("link_map_sha256")!=summary.get("link_map_sha256"):
        raise ValueError("retained input evidence identity")
    if any(sbom.get(k) is not False for k in ("complete_sbom","license_review_complete","toolchain_license_review_complete","linked_code_attribution_complete")) or link.get("linked_code_attribution_complete") is not False:
        raise ValueError("retained input acceptance mismatch")
    if not sbom.get("components") or any(x.get("license_concluded")!="NOASSERTION" for x in sbom["components"]):
        raise ValueError("unreviewed license conclusion")
    if len(sbom["components"])!=summary.get("sbom_components") or len(sbom.get("toolchain_license_file_evidence",{}))!=summary.get("toolchain_license_file_count") or sum(x.get("member") is not None for x in link.get("retained_inputs",[]))!=summary.get("retained_archive_members"):
        raise ValueError("retained input summary mismatch")
    if any(summary.get(k)!=link.get(k) for k in ("allocated_sections","unresolved_map_rows")) or summary.get("toolchain_license_file_evidence")!=sbom.get("toolchain_license_file_evidence"):
        raise ValueError("retained input detail summary mismatch")
    if any(summary.get(k) is not False for k in ("complete_sbom","license_review_complete","linked_code_attribution_complete")) or summary.get("license_conclusion")!="NOASSERTION":
        raise ValueError("retained input summary acceptance mismatch")
    from collections import Counter
    rows=link.get("retained_inputs",[])
    components=sbom["components"]
    def canonical_sha(value):
        return sha(json.dumps(value,sort_keys=True,separators=(",",":")).encode("utf-8"))
    source_tags=sbom["source_license_observations"]
    from selected_retained_inputs import validate_source_license_observations
    validate_source_license_observations(source_tags,rows,inv)
    if (type(summary.get("source_license_observation_count")) is not int
        or type(summary.get("source_license_declaration_count")) is not int
        or summary["source_license_observation_count"]!=len(source_tags)
        or summary["source_license_declaration_count"]!=sum(bool(row["observed_spdx_identifiers"]) for row in source_tags.values())
        or summary.get("source_license_observations_sha256")!=canonical_sha(source_tags)):
        raise ValueError("source license observation summary mismatch")
    for key,value in (("retained_rows_sha256",canonical_sha(rows)),("sbom_components_sha256",canonical_sha(components)),
                      ("compile_match_counts",dict(Counter(r["compile_match"]["status"] for r in rows)))):
        if summary.get(key)!=value:
            raise ValueError("retained occurrence or component digest mismatch")
    for key in ("historical_name_ambiguous_or_missing_rows","resolved_duplicate_rows","unresolved_member_rows","compile_output_unavailable_count"):
        if key not in link or summary.get(key)!=link[key]:
            raise ValueError("retained occurrence disposition mismatch")
    if link["historical_name_ambiguous_or_missing_rows"]!=len(link["resolved_duplicate_rows"])+len(link["unresolved_member_rows"]):
        raise ValueError("incomplete previous ambiguity accounting")
    from selected_dependency_inventory import validate_license_observations
    toolchain_licenses=sbom["toolchain_license_file_evidence"]
    validate_license_observations(toolchain_licenses,"toolchain")
    expected_disposition="OBSERVED_FILES_NO_LICENSE_CONCLUSION" if toolchain_licenses else "NO_LICENSE_FILES_OBSERVED"
    if sbom.get("toolchain_license_disposition")!=expected_disposition or summary.get("toolchain_license_disposition")!=expected_disposition:
        raise ValueError("toolchain license observation disposition mismatch")
    available={**inv.get("license_file_evidence",{}),**sbom.get("toolchain_license_file_evidence",{})}
    if link.get("source_provenance_scope")!="EXACT_ARCHIVE_DISTRIBUTION_OR_COMPILE_BYTES_NOT_BUILD_OR_LICENSE_CONCLUSION" or summary.get("source_provenance_scope")!=link.get("source_provenance_scope"):
        raise ValueError("retained provenance scope mismatch")
    from selected_retained_inputs import classify_provenance
    for row in rows:
        if row.get("source_provenance")!=classify_provenance(row,inv):
            raise ValueError("retained provenance mismatch")
    if summary.get("source_provenance_counts")!=dict(Counter(r["source_provenance"]["status"] for r in rows)):
        raise ValueError("retained provenance summary mismatch")
    retained_components=[r for r in components if r["retention"]!="LOAD_INPUT_RETENTION_UNRESOLVED"]
    for c in components:
        obs=c["license_observations"]
        if obs["scope"]!="OBSERVED_COMPONENT_LOCATION_OR_MATCHED_SOURCE_NO_LICENSE_CONCLUSION" or any(k not in available or not available[k]["bytes"] for k in obs["observed_license_paths"]):
            raise ValueError("unbound component license observation")
        shared=obs.get("observed_sdk_distribution_license_paths",[])
        if any(k not in available or not available[k]["bytes"] or not k.startswith("sdk/") or k.count("/")!=1 for k in shared):
            raise ValueError("unbound SDK distribution license observation")
        for tag in obs.get("observed_source_license_tags",[]):
            if tag.get("scope")!="EXACT_SOURCE_HEADER_DECLARATION_OBSERVATION_ONLY" or tag.get("source_sha256")!=inv.get("compile_input_files",{}).get(tag.get("source"),{}).get("sha256") or not tag.get("observed_spdx_identifiers"):
                raise ValueError("unbound source license declaration")
    if summary.get("retained_components_with_source_license_tags")!=sum(bool(r["license_observations"].get("observed_source_license_tags")) for r in retained_components) or summary.get("retained_components_with_sdk_distribution_license_paths")!=sum(bool(r["license_observations"].get("observed_sdk_distribution_license_paths")) for r in retained_components):
        raise ValueError("source or distribution observation summary mismatch")
    if summary.get("retained_components_with_license_observations")!=sum(bool(r["license_observations"]["observed_license_paths"]) for r in retained_components) or summary.get("retained_components_without_license_observations")!=sum(not r["license_observations"]["observed_license_paths"] for r in retained_components):
        raise ValueError("component license summary mismatch")
    validate_retained_semantics(inv,summary)
    from selected_load_preamble import validate_preamble_binding
    validate_preamble_binding(inv,summary)
    section_binding=recompute_elf_image_sections(app,identity["app_segment_layout"],link["allocated_sections"],elf["bytes"],elf["sha256"])
    if json.dumps(m.get("elf_image_section_binding"),sort_keys=True,separators=(",",":"))!=json.dumps(section_binding,sort_keys=True,separators=(",",":")):
        raise ValueError("recomputed ELF app section binding mismatch")
    return commit


def sums(entries):
    return "".join(sha(entries[name])+"  "+name+"\n" for name in NAMES[:-1]).encode("ascii")


def encode_archive(entries):
    sink=io.BytesIO()
    with zipfile.ZipFile(sink,"w",compression=zipfile.ZIP_STORED) as archive:
        for name in NAMES:
            info=zipfile.ZipInfo(name,(1980,1,1,0,0,0))
            info.compress_type=zipfile.ZIP_STORED
            info.create_system=3
            info.external_attr=0o100644<<16
            archive.writestr(info,entries[name])
    return sink.getvalue()


def encoded_inputs(app_path, manifest_path, inventory_path, *, strict=False):
    app=bounded_read(app_path,MAX_APP,strict=strict)
    manifest=bounded_read(manifest_path,MAX_MANIFEST,strict=strict)
    inventory=bounded_read(inventory_path,MAX_INVENTORY,strict=strict)
    # Preserve all existing semantic checks before projecting the inventory.
    # Public assembly still requires only the original three exact inputs;
    # the SPDX member is generated, never accepted from an arbitrary path.
    validate_inputs(app,manifest,inventory)
    spdx,_=build_spdx(app,strict_json(inventory),inventory)
    entries=dict(zip(NAMES[:-1],(README,app,manifest,inventory,spdx)))
    entries[NAMES[-1]]=sums(entries)
    return encode_archive(entries)


def expected_identities(expected_source,expected_sha256,*,required=False):
    # An anchor supplied by the same untrusted archive is not authentication.
    if (expected_source is None)!=(expected_sha256 is None) or (required and expected_source is None):
        raise ValueError("both expected identities required")
    if expected_source is not None and (not isinstance(expected_source,str) or not re.fullmatch(r"[0-9a-f]{40}",expected_source) or expected_source=="0"*40 or not isinstance(expected_sha256,str) or not re.fullmatch(r"[0-9a-f]{64}",expected_sha256)):
        raise ValueError("invalid expected identity")


def publish_local_archive(output,raw,*,internal_build=False):
    # No final name exists until the complete verified bytes have been
    # written and fsynced. Hard-link publication is exclusive and atomic on
    # the supported local filesystem; never replace an existing file/link.
    # The caller must control the directory (not a hostile shared directory).
    # A killed process may leave a private temporary file; never reuse it.
    # This guarantees process-interruption safety, not power-loss durability.
    with strict_parent(output) as (parent,name):
        temporary=".thermion-evidence-"+secrets.token_hex(16)
        flags=os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW
        fd=os.open(temporary,flags,0o600,dir_fd=parent)
        try:
            with os.fdopen(fd,"wb") as sink:
                if sink.write(raw)!=len(raw):
                    raise OSError("incomplete archive write")
                sink.flush()
                # The selected build runs in the pinned SDK container;
                # preserve read access for the host comparison driver.
                # Public assembly/recovery stays private (0600).
                if internal_build:
                    os.fchmod(sink.fileno(),0o644)
                os.fsync(sink.fileno())
            os.link(temporary,name,src_dir_fd=parent,dst_dir_fd=parent,follow_symlinks=False)
        finally:
            os.unlink(temporary,dir_fd=parent)


def build_archive(app_path, manifest_path, inventory_path, output):
    # Existing internal same-build producer. Preserve its unanchored API;
    # the public assembly command below has mandatory trusted identities.
    raw=encoded_inputs(app_path,manifest_path,inventory_path)
    verify_archive_bytes(raw)
    # The internal producer must use the same exclusive publication as
    # anchored recovery; interrupted writes must never look like evidence.
    publish_local_archive(output,raw,internal_build=True)
    return verify_archive(output)


def assemble_archive(app_path,manifest_path,inventory_path,output,*,expected_source,expected_sha256):
    expected_identities(expected_source,expected_sha256,required=True)
    raw=encoded_inputs(app_path,manifest_path,inventory_path,strict=True)
    result=verify_archive_bytes(raw,expected_source,expected_sha256)
    publish_local_archive(output,raw)
    return result


def verify_archive(path, expected_source=None, expected_sha256=None):
    expected_identities(expected_source,expected_sha256)
    limit=len(README)+MAX_APP+MAX_MANIFEST+MAX_INVENTORY+MAX_SBOM+16384
    return verify_archive_bytes(bounded_read(path,limit),expected_source,expected_sha256)


def verify_archive_bytes(raw,expected_source=None,expected_sha256=None):
    expected_identities(expected_source,expected_sha256)
    limit=len(README)+MAX_APP+MAX_MANIFEST+MAX_INVENTORY+MAX_SBOM+16384
    if type(raw) is not bytes or len(raw)>limit:
        raise ValueError("archive outside policy")
    # Inspect the same byte sequence whose SHA-256 is reported; do not
    # reopen a path that could have changed between digest and validation.
    with zipfile.ZipFile(io.BytesIO(raw),"r") as archive:
        members=archive.infolist()
        if tuple(i.filename for i in members)!=NAMES:
            raise ValueError("unexpected, missing, reordered or duplicate archive entries")
        bounds=(len(README),MAX_APP,MAX_MANIFEST,MAX_INVENTORY,MAX_SBOM,1024)
        for info,bound in zip(members,bounds):
            if info.file_size>bound or info.compress_type!=zipfile.ZIP_STORED or info.flag_bits&1 or info.compress_size!=info.file_size or info.external_attr>>16!=0o100644:
                raise ValueError("archive member outside policy")
        entries={name:archive.read(name) for name in NAMES}
    if entries[NAMES[0]]!=README or entries[NAMES[-1]]!=sums(entries):
        raise ValueError("package instructions or digest list mismatch")
    if encode_archive(entries)!=raw:
        raise ValueError("noncanonical archive encoding")
    commit=validate_inputs(entries[NAMES[1]],entries[NAMES[2]],entries[NAMES[3]])
    # A changed document cannot pass by updating its claimed digest,
    # manifest and SHA256SUMS together. Rebuild from the validated raw
    # inventory/app and compare canonical bytes plus the complete binding.
    spdx=validate_spdx(entries[SPDX_PATH],entries[NAMES[1]],strict_json(entries[NAMES[3]]),
                       entries[NAMES[3]],strict_json(entries[NAMES[2]]).get("spdx_export"))
    if expected_source is not None and (commit!=expected_source or sha(raw)!=expected_sha256):
        raise ValueError("expected source or archive digest mismatch")
    return {"scope":"QUARANTINED_LOCAL_APP_EVIDENCE_ARCHIVE_ONLY",
            "source_commit":commit,"archive_bytes":len(raw),"archive_sha256":sha(raw),
            "member_sha256":{name:sha(entries[name]) for name in NAMES},
            "app_bytes":len(entries[NAMES[1]]),"archive_created":True,
            "actual_app_integrity_recomputed":True,"app_virtual_segment_layout_recomputed":True,"elf_app_section_correlation_recomputed":True,"generated_slot_metadata_checked":True,
            "generated_partition_table_recomputed":True,"app_flash_declarations_recomputed":True,
            "build_manifest_inventory_binding_checked":True,"allocated_span_union_recomputed":True,
            "linker_gap_disposition_recomputed":True,
            "static_web_payload_recomputed":True,
            "spdx_projection_recomputed":True,"spdx_export":spdx,
            "artifact_uploaded":False,"flash_authorized":False,"ota_admitted":False,
            "device_compatibility_verified":False,"release_authorized":False,
            "product_acceptance":False,"runtime_executed":False}



def main(argv=None):
    import argparse
    import sys
    argv=list(sys.argv[1:] if argv is None else argv)
    assembly=bool(argv and argv[0]=="assemble")
    if assembly:
        argv=argv[1:]
        parser=argparse.ArgumentParser(prog="selected_quarantine_package.py assemble",
            description="Assemble anchored local quarantine evidence only; never installs or releases firmware.",
            epilog="Use exact same-build inputs and trusted externally supplied identities in a trusted POSIX local directory.")
        parser.add_argument("--app",type=Path,required=True)
        parser.add_argument("--manifest",type=Path,required=True)
        parser.add_argument("--inventory",type=Path,required=True)
        parser.add_argument("--output",type=Path,required=True)
    else:
        parser=argparse.ArgumentParser(description="Read-only verification of quarantined evidence; never installs or releases firmware.")
        parser.add_argument("archive",type=Path)
    parser.add_argument("--expected-source",required=True,help="Exact source commit from a trusted verification receipt")
    parser.add_argument("--expected-sha256",required=True,help="Exact archive digest from a trusted verification receipt")
    args=parser.parse_args(argv)
    try:
        if assembly:
            result=assemble_archive(args.app,args.manifest,args.inventory,args.output,
                expected_source=args.expected_source,expected_sha256=args.expected_sha256)
        else:
            result=verify_archive(args.archive,args.expected_source,args.expected_sha256)
    except (OSError,ValueError,KeyError,TypeError,AttributeError,zipfile.BadZipFile) as exc:
        print("REFUSED:",str(exc),file=sys.stderr)
        return 1
    print(json.dumps(result,sort_keys=True))
    return 0


if __name__=="__main__":
    raise SystemExit(main())
