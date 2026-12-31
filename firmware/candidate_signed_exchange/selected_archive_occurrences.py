"""Read-only GNU archive occurrence and compile-output identity evidence."""
from collections import defaultdict
import hashlib
import json
from pathlib import Path
import re
import shlex
import subprocess
import tempfile

from selected_dependency_inventory import evidence, normalized

OFFSET = re.compile(r"(.+?)\s+0x([0-9a-fA-F]+)")
ALLOC = re.compile(r"^\s*\[\s*\d+\]\s+(\S+)\s+\S+\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+([0-9a-fA-F]+)\s+[0-9a-fA-F]+\s+([A-Za-z]+)\s+\d+\s+\d+\s+\d+\s*$")


def archive_occurrences(path, ar):
    """Use pinned GNU ar's actual payload offsets; check regular ar headers."""
    names = subprocess.check_output([ar,"t",str(path)],text=True).splitlines()
    offsets = subprocess.check_output([ar,"tO",str(path)],text=True).splitlines()
    if len(names)!=len(offsets):
        raise ValueError("archive offset table length mismatch")
    rows=defaultdict(list)
    with path.open("rb") as f:
        if f.read(8)!=b"!<arch>\n":
            raise ValueError("unsupported nonregular archive")
        end=8
        for name,line in zip(names,offsets):
            match=OFFSET.fullmatch(line)
            if not match or match[1]!=name:
                raise ValueError("archive offset table name mismatch")
            offset=int(match[2],16)
            if offset-60<end:
                raise ValueError("overlapping archive member offsets")
            f.seek(offset-60)
            header=f.read(60)
            if len(header)!=60 or header[-2:]!=b"`\n" or not header[48:58].strip().isdigit():
                raise ValueError("invalid regular archive member header")
            size=int(header[48:58])
            if offset+size>path.stat().st_size:
                raise ValueError("archive member extends beyond input")
            payload=f.read(size)
            if len(payload)!=size:
                raise ValueError("short archive member")
            rows[name].append({"occurrence":len(rows[name])+1,"payload_offset":offset,
                               "bytes":size,"sha256":hashlib.sha256(payload).hexdigest()})
            end=offset+size
    return dict(rows)


def allocated_member_sections(path, occurrence, readelf):
    # Only called for duplicate names and only from the already validated
    # archive occurrence. No archive extraction by filename or execution.
    with path.open("rb") as f:
        f.seek(occurrence["payload_offset"])
        payload=f.read(occurrence["bytes"])
    if hashlib.sha256(payload).hexdigest()!=occurrence["sha256"]:
        raise ValueError("archive occurrence identity changed")
    if not payload.startswith(b"\x7fELF"):
        return None
    with tempfile.TemporaryDirectory(prefix="thm-member-") as tmp:
        obj=Path(tmp)/"member.o"
        obj.write_bytes(payload)
        text=subprocess.check_output([readelf,"-SW",str(obj)],text=True)
    return {m[1] for line in text.splitlines() if (m:=ALLOC.fullmatch(line))
            and "A" in m[3] and int(m[2],16)>0}


def compile_object_index(build, roots, inventory):
    """Match exact compiled output bytes, not a basename or a path guess."""
    commands=json.loads((build/"compile_commands.json").read_text(encoding="utf-8"))
    out=defaultdict(list)
    unavailable=0
    for c in commands:
        args=c.get("arguments") or shlex.split(c["command"])
        outputs=[args[i+1] for i,arg in enumerate(args[:-1]) if arg=="-o"]
        if len(outputs)!=1:
            unavailable+=1
            continue
        base=Path(c["directory"])
        obj=(base/outputs[0]).resolve()
        if not obj.is_relative_to(build) or not obj.is_file():
            unavailable+=1
            continue
        src=normalized(base/Path(c["file"]),roots)
        if src not in inventory["compile_input_files"]:
            raise ValueError("compile object source outside inventory")
        ident=evidence(obj)
        rec={"object":normalized(obj,roots),"source":src,
             "source_sha256":inventory["compile_input_files"][src]["sha256"]}
        key=(ident["sha256"],ident["bytes"])
        if rec not in out[key]:
            out[key].append(rec)
    return out,unavailable


def compile_match(occurrence, compiled):
    rows=compiled.get((occurrence["sha256"],occurrence["bytes"]),[])
    return {"status":"UNIQUE_EXACT_COMPILE_OUTPUT_BYTES" if len(rows)==1 else
            "AMBIGUOUS_IDENTICAL_COMPILE_OUTPUTS" if rows else "NO_EXACT_COMPILE_OUTPUT",
            "candidates":rows}


# Only exact defined, positive function/object symbols in an allocated
# section are candidates. A section size or archive order is never a proof.
SECTION_ID = re.compile(r"^\s*\[\s*(\d+)\]\s+(\S+)\s+\S+\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+([0-9a-fA-F]+)\s+[0-9a-fA-F]+\s+([A-Za-z]+)\s+\d+\s+\d+\s+\d+\s*$")
SYMBOL = re.compile(r"^\s*\d+:\s+([0-9a-fA-F]+)\s+(\d+)\s+(FUNC|OBJECT)\s+(GLOBAL|WEAK|LOCAL)\s+\S+\s+(\d+)\s+(\S+)\s*$")
RELOCATION = re.compile(r"^Relocation section '(\.rela?\S+)' at offset .* contains (\d+) entr(?:y|ies):$")


def symbol_evidence(text):
    sections = {}
    symbols = []
    relocations = {}
    for line in text.splitlines():
        if m := SECTION_ID.fullmatch(line):
            if "A" in m[4] and int(m[3], 16):
                sections[int(m[1])] = m[2]
        elif m := RELOCATION.fullmatch(line):
            key = m[1][5:] if m[1].startswith(".rela") else m[1][4:]
            relocations[key] = relocations.get(key, 0) + int(m[2])
    for line in text.splitlines():
        if m := SYMBOL.fullmatch(line):
            section = sections.get(int(m[5]))
            if section and int(m[2]):
                record = {"name": m[6], "section": section, "section_index": int(m[5]),
                          "value": int(m[1], 16), "bytes": int(m[2]),
                          "type": m[3], "binding": m[4]}
                if record not in symbols:
                    symbols.append(record)
    return {"symbols": symbols, "relocations_by_target_section": relocations}


def member_symbol_evidence(path, occurrence, readelf):
    with path.open("rb") as f:
        f.seek(occurrence["payload_offset"])
        payload = f.read(occurrence["bytes"])
    if hashlib.sha256(payload).hexdigest() != occurrence["sha256"]:
        raise ValueError("archive occurrence identity changed")
    if not payload.startswith(b"\x7fELF"):
        return None
    with tempfile.TemporaryDirectory(prefix="thm-symbol-") as tmp:
        obj = Path(tmp) / "member.o"
        obj.write_bytes(payload)
        return symbol_evidence(subprocess.check_output(
            [readelf, "-SW", "-sW", "-rW", str(obj)], text=True))


def corroborate_duplicate(section, output, address, size, map_names, final_symbols, occurrences):
    # Require a zero-offset member symbol, its named map symbol at the
    # row start AND the same defined symbol at that address/output section
    # in the final ELF. A local symbol is only accepted when the map
    # explicitly names it. Relocation counts are observations, not proof.
    by_name = defaultdict(list)
    for row in final_symbols:
        if row["section"] == output and row["value"] == address and 0 < row["bytes"] <= size:
            by_name[row["name"]].append(row)
    witnesses = []
    inspectable = all(meta is not None for _, meta in occurrences)
    for occurrence, meta in occurrences:
        matches = []
        if meta is not None:
            for sym in meta["symbols"]:
                if sym["section"] != section or sym["value"] != 0 or sym["name"] not in map_names:
                    continue
                final = by_name.get(sym["name"], [])
                if len(final) == 1 and final[0]["type"] == sym["type"] and final[0]["binding"] == sym["binding"]:
                    matches.append({"object_symbol": sym, "final_symbol": final[0]})
        witnesses.append({"occurrence": occurrence["occurrence"], "matches": matches,
                          "inspectable": meta is not None,
                          "target_section_relocations": None if meta is None else
                              meta["relocations_by_target_section"].get(section, 0)})
    matched = [x["occurrence"] for x in witnesses if x["matches"]]
    return (matched[0] if inspectable and len(matched) == 1 else None,
            {"map_symbols_at_start": sorted(map_names), "candidates": witnesses,
             "scope": "OBJECT_ZERO_OFFSET_MAP_AND_FINAL_ELF_SYMBOL_CORROBORATION"})
