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
