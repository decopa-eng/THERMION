"""Static ELF32/RISC-V accounting, no image generation or execution.

File-backed sections are NOT a flashed image size. Allocated sections and
load-segment memory spans are NOT peak runtime RAM. Address classes below
use section names only; all remaining sections are explicitly unclassified.
"""
import hashlib
import json
import pathlib
import struct
import sys

def require(condition, label):
    if not condition:
        raise ValueError(label)

def parse(data):
    require(len(data) >= 52, "short header")
    require(data[:7] == b"\x7fELF\x01\x01\x01", "not ELF32 little-endian v1")
    typ, machine, version, entry, phoff, shoff, flags, ehsize, phsize, phnum, shsize, shnum, shstr = struct.unpack_from("<HHIIIIIHHHHHH", data, 16)
    require(typ == 2 and machine == 243 and version == 1, "not RISC-V executable")
    require(ehsize == 52 and phsize == 32 and shsize == 40, "header sizes")
    require(0 < phnum < 65535 and 0 < shnum < 65535 and 0 < shstr < shnum, "unsupported extended or absent tables")
    require(phoff >= 52 and phoff + phsize * phnum <= len(data), "program table bounds")
    require(shoff >= 52 and shoff + shsize * shnum <= len(data), "section table bounds")
    sections = [struct.unpack_from("<IIIIIIIIII", data, shoff + i * shsize) for i in range(shnum)]
    require(sections[0] == (0,) * 10, "section zero")
    names = sections[shstr]
    require(names[1] == 3 and names[4] + names[5] <= len(data), "string table bounds")
    strings = data[names[4]:names[4]+names[5]]
    require(strings[:1] == b"\0" and strings[-1:] == b"\0", "string table terminators")
    rows = []
    seen = set()
    for nameidx, kind, sf, addr, offset, size, link, info, align, entsize in sections[1:]:
        require(nameidx < len(strings), "section name offset")
        end = strings.find(b"\0", nameidx)
        require(end >= 0, "section name terminator")
        name = strings[nameidx:end].decode("ascii")
        require(name and name not in seen, "empty or duplicate section name")
        seen.add(name)
        if kind != 8:
            require(offset <= len(data) and size <= len(data)-offset, "section file bounds")
        if sf & 2:
            require(addr+size <= 2**32, "allocated address wrap")
        rows.append({"name": name, "address": f"0x{addr:08x}", "bytes": size,
                     "allocated": bool(sf & 2), "writable": bool(sf & 1),
                     "executable": bool(sf & 4), "nobits": kind == 8})
    loads = []
    for i in range(phnum):
        kind, off, va, pa, filesz, memsz, pf, alignment = struct.unpack_from("<IIIIIIII", data, phoff+i*phsize)
        if kind != 1:
            continue
        require(filesz <= memsz and off <= len(data) and filesz <= len(data)-off, "load segment file bounds")
        require(va+memsz <= 2**32 and pa+memsz <= 2**32, "load address wrap")
        loads.append({"offset": off, "virtual_address": f"0x{va:08x}", "physical_address": f"0x{pa:08x}",
                      "file_bytes": filesz, "memory_bytes": memsz, "flags": pf})
    require(loads, "missing PT_LOAD")
    return rows, loads

def union_bytes(intervals):
    total, end = 0, 0
    for lo, hi in sorted(intervals):
        require(0 <= lo <= hi, "invalid interval")
        total += max(0, hi-max(lo,end))
        end = max(end,hi)
    return total

def summarize(data):
    rows, loads = parse(data)
    alloc = [r for r in rows if r["allocated"]]
    buckets = {"flash_named": 0, "iram_named": 0, "dram_named": 0, "rtc_named": 0, "other_allocated": 0}
    for r in alloc:
        name = r["name"]
        key = next((k for prefix,k in ((".flash","flash_named"),(".iram","iram_named"),(".dram","dram_named"),(".rtc","rtc_named")) if name.startswith(prefix)), "other_allocated")
        buckets[key] += r["bytes"]
    sum_bytes = lambda items: sum(r["bytes"] for r in items)
    return {"scope": "STATIC_LINKED_MOCK_ELF_ONLY", "elf_sha256": hashlib.sha256(data).hexdigest(),
            "elf_file_bytes": len(data), "sections": rows, "load_segments": loads,
            "allocated_section_bytes": sum_bytes(alloc),
            "allocated_file_backed_section_bytes": sum_bytes(r for r in alloc if not r["nobits"]),
            "allocated_nobits_section_bytes": sum_bytes(r for r in alloc if r["nobits"]),
            "nonallocated_file_backed_section_bytes": sum_bytes(r for r in rows if not r["allocated"] and not r["nobits"]),
            "debug_named_section_bytes": sum_bytes(r for r in rows if r["name"].startswith((".debug", ".zdebug")) and not r["nobits"]),
            "load_file_bytes_sum": sum(r["file_bytes"] for r in loads),
            "load_file_bytes_unique": union_bytes((r["offset"],r["offset"]+r["file_bytes"]) for r in loads),
            "load_memory_bytes_sum": sum(r["memory_bytes"] for r in loads),
            "allocated_name_buckets": buckets,
            "actual_flash_image_measured": False, "peak_runtime_ram_measured": False,
            "cpu_measured": False, "wifi_measured": False}

def fixture():
    names = b"\0.shstrtab\0.flash.text\0.dram0.bss\0.debug_info\0"
    data = bytearray(512)
    data[:16] = b"\x7fELF\x01\x01\x01"+b"\0"*9
    struct.pack_into("<HHIIIIIHHHHHH",data,16,2,243,1,0,52,128,0,52,32,1,40,5,1)
    struct.pack_into("<IIIIIIII",data,52,1,400,0x42000000,0x42000000,16,16,5,4)
    data[360:360+len(names)] = names
    for i,(name,kind,flags,addr,offset,size) in enumerate([
        (".shstrtab",3,0,0,360,len(names)),
        (".flash.text",1,6,0x42000000,400,16),
        (".dram0.bss",8,3,0x3fc80000,416,12),
        (".debug_info",1,0,0,420,20)],1):
        struct.pack_into("<IIIIIIIIII",data,128+i*40,names.index(name.encode()),kind,flags,addr,offset,size,0,0,4,0)
    return data

def selftest():
    data=fixture()
    r=summarize(data)
    require(r["allocated_section_bytes"]==28 and r["allocated_file_backed_section_bytes"]==16 and r["allocated_nobits_section_bytes"]==12,"fixture accounting")
    require(r["debug_named_section_bytes"]==20 and r["load_file_bytes_unique"]==16,"fixture file accounting")
    require(union_bytes([(0,10),(2,4),(8,15),(20,24)])==19,"overlap accounting")
    negatives=[bytes(data[:20])]
    for off,fmt,value in [(18,"<H",62),(32,"<I",500),(44,"<H",0),(50,"<H",5),
                           (52+16,"<I",17),(128+2*40+16,"<I",510),
                           (128+2*40,"<I",999),(128+3*40+12,"<I",0xffffffff)]:
        bad=bytearray(data);struct.pack_into(fmt,bad,off,value);negatives.append(bad)
    for bad in negatives:
        try: summarize(bad)
        except ValueError: continue
        raise AssertionError("negative ELF fixture accepted")
    print("THERMION_ELF_ACCOUNTING_PARSER "+str(len(negatives))+"/"+str(len(negatives))+" negative cases rejected")

if __name__ == "__main__":
    if sys.argv[1] == "--selftest":
        selftest()
    else:
        print("THERMION_TARGET_MOCK_RESOURCES "+json.dumps(summarize(pathlib.Path(sys.argv[1]).read_bytes()),sort_keys=True))
