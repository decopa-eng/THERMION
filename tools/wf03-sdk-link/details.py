#!/usr/bin/env python3
"""Evidence-only inspection of already-linked SDK fixtures; never run target code."""
import hashlib
import json
import pathlib
import re
import subprocess
import sys

def require(ok, message):
    if not ok:
        raise ValueError(message)

def digest(path):
    return hashlib.sha256(pathlib.Path(path).read_bytes()).hexdigest()

def config_values(text):
    values = {}
    for line in text.splitlines():
        match = re.fullmatch(r"(CONFIG_[A-Z0-9_]+)=(.*)", line)
        disabled = re.fullmatch(r"# (CONFIG_[A-Z0-9_]+) is not set", line)
        if match:
            key, value = match.groups()
        elif disabled:
            key, value = disabled[1], "n"
        else:
            continue
        require(key not in values or values[key] == value, "conflicting config key " + key)
        values[key] = value
    return values

def config_differences(a, b):
    return [{"key": key, "picolibc": a.get(key), "newlib": b.get(key),
             "class": "LIBC_NAMED" if key.startswith(("CONFIG_LIBC_", "CONFIG_NEWLIB_", "CONFIG_PICOLIBC_")) else "OTHER_REVIEW_REQUIRED"}
            for key in sorted(a.keys() | b.keys()) if a.get(key) != b.get(key)]

def symbols(text):
    result = {name: [] for name in ("app_main", "wf03_probe", "strtoul", "strlen")}
    for line in text.splitlines():
        match = re.fullmatch(r"\s*([0-9A-Fa-f]+)\s+([A-Za-z?])\s+(\S+)\s*", line)
        if match and match[3] in result:
            result[match[3]].append({"address_hex": match[1], "nm_type": match[2]})
    return result

def alloc_sections(text):
    rows = []
    for line in text.splitlines():
        # readelf -SW: number, name, type, address, offset, size, entsize, flags, link, info, alignment
        match = re.match(r"^\s*\[\s*(\d+)\]\s+(\S+)\s+(\S+)\s+([0-9A-Fa-f]+)\s+([0-9A-Fa-f]+)\s+([0-9A-Fa-f]+)\s+[0-9A-Fa-f]+\s+([A-Z]+)\s+\d+\s+\d+\s+\d+\s*$", line)
        if match and "A" in match[7]:
            rows.append({"index": int(match[1]), "name": match[2], "type": match[3],
                         "address_hex": match[4], "file_offset_hex": match[5], "bytes": int(match[6], 16), "flags": match[7]})
    return rows

def symbol_map_context(text):
    result = {}
    for name in ("strtoul", "strlen"):
        pattern = re.compile(r"(?<![\w.])" + name + r"(?![\w.])")
        lines = text.splitlines()
        hits = [i for i, line in enumerate(lines) if pattern.search(line)]
        selected = sorted({j for i in hits[:12] for j in range(max(0, i-1), min(len(lines), i+2))})
        result[name] = {"matched_line_count": len(hits),
                        "context": [{"line": j+1, "text": lines[j].strip()[:320]} for j in selected]}
    return result

def archive_candidates(text, build):
    # A map mention is a path candidate, not necessarily the defining provider.
    candidates = sorted(set(re.findall(r"(?<![\w.])(?:[^\s()]+/)?(?:libc|libesp_libc)\.a(?=\s|\(|$)", text, re.M)))
    rows = []
    for name in candidates:
        p = pathlib.Path(name)
        if not p.is_absolute():
            p = build / p
        rows.append({"map_path": name, "sha256": digest(p) if p.is_file() else None})
    return rows

def execute(*args):
    return subprocess.check_output(args, text=True, stderr=subprocess.STDOUT)

def profile_details(profile):
    b = pathlib.Path("build_" + profile)
    elf = b / "thm_wf03_probe.elf"
    mp = b / "thm_wf03_probe.map"
    config = pathlib.Path("config_" + profile)
    original = json.loads((b / "receipt.json").read_text())
    require(digest(elf) == original["elf_sha256"] and digest(mp) == original["map_sha256"] and
            digest(config) == original["sdkconfig_sha256"], "profile artifact identity mismatch")
    values = config_values(config.read_text())
    require(values.get("CONFIG_IDF_TARGET") == '"esp32c3"', "unexpected target")
    require(values.get("CONFIG_COMPILER_OPTIMIZATION_SIZE") == "y", "unexpected size policy")
    require(values.get("CONFIG_LIBC_" + profile) == "y", "unexpected libc policy")
    other = "NEWLIB" if profile == "PICOLIBC" else "PICOLIBC"
    require(values.get("CONFIG_LIBC_" + other) != "y", "both libc profiles selected")
    text = mp.read_text(errors="replace")
    syms = symbols(execute("riscv32-esp-elf-nm", "-an", "--defined-only", str(elf)))
    require(syms["app_main"] and syms["wf03_probe"], "missing fixture symbols")
    sections = alloc_sections(execute("riscv32-esp-elf-readelf", "-SW", str(elf)))
    require(sections, "no allocated sections parsed")
    segs = [line.strip() for line in execute("riscv32-esp-elf-readelf", "-lW", str(elf)).splitlines() if re.match(r"\s*LOAD\s", line)]
    require(segs, "no LOAD program headers")
    disassembly = execute("riscv32-esp-elf-objdump", "-d", "--disassemble=wf03_probe", str(elf))
    require("<wf03_probe>:" in disassembly, "missing probe disassembly")
    cmd = execute("ninja", "-C", str(b), "-t", "commands", "thm_wf03_probe.elf")
    link_lines = [line for line in cmd.splitlines() if re.search(r'(?:^|\s)-o\s+["\']?(?:[^\s"\']*/)?thm_wf03_probe\.elf(?:["\']|\s|$)', line)]
    return values, {"profile": profile, "elf_sha256": original["elf_sha256"],
        "map_sha256": original["map_sha256"], "sdkconfig_sha256": original["sdkconfig_sha256"],
        "config_key_count": len(values), "defined_symbols": syms,
        "allocated_sections": sections, "load_program_headers": segs,
        "symbol_map_context": symbol_map_context(text), "map_archive_candidates": archive_candidates(text, b),
        "probe_disassembly": disassembly.splitlines()[-65:],
        "ninja_command_list_sha256": hashlib.sha256(cmd.encode()).hexdigest(),
        "link_command_candidate_count": len(link_lines),
        "link_command_candidate_sha256": hashlib.sha256(link_lines[-1].encode()).hexdigest() if link_lines else None}

def selftest():
    a = config_values('CONFIG_LIBC_PICOLIBC=y\n# CONFIG_LIBC_NEWLIB is not set\nCONFIG_X=3\n')
    b = config_values('# CONFIG_LIBC_PICOLIBC is not set\nCONFIG_LIBC_NEWLIB=y\nCONFIG_X=4\nCONFIG_Z=y\n')
    diff = config_differences(a,b)
    tests = {
      "config_disabled_vs_missing": any(x["key"]=="CONFIG_Z" and x["picolibc"] is None for x in diff),
      "non_libc_change_retained": any(x["key"]=="CONFIG_X" and x["class"]=="OTHER_REVIEW_REQUIRED" for x in diff),
      "libc_change_classified": sum(x["class"]=="LIBC_NAMED" for x in diff)==2,
      "symbol_exact_name": len(symbols("40000000 T strlen\n40000010 T strlen_extra\n")["strlen"])==1,
      "allocated_section_filter": [x["name"] for x in alloc_sections("  [ 1] .text PROGBITS 42000000 001000 000010 00 AX 0 0 4\n  [ 2] .debug PROGBITS 00000000 002000 000020 00 0 0 1")]==[".text"],
      "map_exact_token": symbol_map_context("foo_strlen\n  strtoul\n  strlen_extra\n")["strlen"]["matched_line_count"]==0
    }
    try:
        config_values("CONFIG_X=y\nCONFIG_X=n\n")
        tests["conflicting_config_rejected"] = False
    except ValueError:
        tests["conflicting_config_rejected"] = True
    require(all(tests.values()), str(tests))
    print("WF03_DETAIL_SELFTEST " + json.dumps(tests, sort_keys=True))

if __name__ == "__main__":
    selftest()
    if "--selftest" not in sys.argv:
        a, da = profile_details("PICOLIBC")
        b, db = profile_details("NEWLIB")
        diff = config_differences(a,b)
        result = {"picolibc": da, "newlib": db, "normalized_config_differences": diff,
                  "scope": "Observed SDK-only link details; configuration differences not automatically equivalent, symbol and archive candidates not exclusive provider attribution, allocated sections and LOAD segments not physical memory measurements. No target execution or product acceptance."}
        pathlib.Path("detail-receipt.json").write_text(json.dumps(result, indent=2, sort_keys=True)+"\n")
        print("WF03_LINK_DETAILS " + json.dumps(result, sort_keys=True))
