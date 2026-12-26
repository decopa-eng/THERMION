"""Bounded ELF32 RISC-V relocatable section-byte observations, not relocation proof."""
import hashlib
import struct


def require(ok, message):
    if not ok:
        raise ValueError(message)


def observe(raw):
    require(len(raw) >= 52 and raw[:7] == b"\x7fELF\x01\x01\x01",
            "member ELF identification")
    header = struct.unpack_from("<HHIIIIIHHHHHH", raw, 16)
    typ, machine, version, _, _, offset, flags, ehsize, _, phnum, entsize, count, strings = header
    require((typ, machine, version, ehsize, phnum, entsize) == (1, 243, 1, 52, 0, 40)
            and 0 < strings < count and 0 < count < 0xff00
            and offset >= 52 and offset + count * entsize <= len(raw),
            "member section table")
    rows = [struct.unpack_from("<10I", raw, offset + i * entsize) for i in range(count)]
    require(rows[0] == (0,) * 10, "member null section")
    for name, kind, _, _, start, size, link, _, align, _ in rows[1:]:
        require((kind == 8 or start + size <= len(raw)) and link < count and
                (align == 0 or align & (align - 1) == 0), "member section bounds")
    st = rows[strings]
    require(st[1] == 3 and st[5] > 0, "member string table")
    names = raw[st[4]:st[4] + st[5]]
    require(names.startswith(b"\0") and names.endswith(b"\0"), "member string table terminators")
    records = []
    for i, (name, kind, bits, address, start, size, link, info, align, entry_size) in enumerate(rows[1:], 1):
        require(name < len(names), "member section name offset")
        end = names.find(b"\0", name)
        require(end >= name, "member section name terminator")
        label = names[name:end].decode("ascii")
        group = ("ALLOCATED" if bits & 2 else "RELOCATION" if kind in (4, 9) else
                 "DEBUG" if label.startswith((".debug", ".zdebug")) else "OTHER")
        records.append({"index": i, "name": label, "type": kind, "flags": bits,
                        "address": address, "bytes": size, "alignment": align,
                        "link": link, "info": info, "entry_size": entry_size,
                        "group": group, "sha256": None if kind == 8 else
                        hashlib.sha256(raw[start:start + size]).hexdigest()})
    return {"scope": "RELOCATABLE_SECTION_BYTES_ONLY", "elf_flags": flags,
            "sections": records, "relocations_resolved": False,
            "runtime_equivalence_verified": False}
