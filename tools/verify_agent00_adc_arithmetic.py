#!/usr/bin/env python3
"""Independent host-side static anchors and raw integer envelope checks."""
import argparse
import hashlib
import json
import struct
from pathlib import Path
from verify_agent00_adc_tables import segments

ROOT = Path(__file__).resolve().parents[1]

def main():
    p = argparse.ArgumentParser()
    p.add_argument("official_root", type=Path)
    args = p.parse_args()
    m = json.loads((ROOT / "research/manifest.json").read_text())
    e = json.loads((ROOT / "research/adc-calibration-arithmetic-evidence.json").read_text())
    row = next(x for x in m["images"] if x["version"] == e["version"])
    data = (args.official_root / row["path"]).read_bytes()
    assert hashlib.sha256(data).hexdigest() == row["sha256"]
    assert row["git_blob"] == e["blob"] and m["source_commit"] == e["source_commit"]
    segs = list(segments(data))
    def read(addr, width):
        a = int(addr, 16) if isinstance(addr, str) else addr
        code, off = next((code, a-base) for base, code in segs if base <= a and a+width <= base+len(code))
        return int.from_bytes(code[off:off+width], "little")
    def signed(v, bits):
        return v - (1 << bits) if v & (1 << (bits-1)) else v
    def call(site):
        a = int(site, 16)
        h = read(a, 2)
        if h & 3 != 3:
            assert h & 3 == 1 and h >> 13 in (1,5)
            j = ((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5)
            return hex((a+signed(j,12)) & 0xffffffff)
        w = read(a, 4)
        if w & 127 == 0x6f:
            j = ((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1)
            return hex((a+signed(j,21)) & 0xffffffff)
        prev = read(a-4, 4)
        assert w & 127 == 0x67 and prev & 127 == 0x17
        assert (prev>>7&31) == (w>>15&31)
        return hex((a-4+(prev&0xfffff000)+signed(w>>20,12)) & 0xfffffffe)
    c, t, b = e["constructor"], e["terms"], e["callback"]
    checks = {
        "constructors": all(call(a)==c["entry"] for a in c["callers"]),
        "encoding": call(c["encoding_call"])==c["encoding_target"],
        "allocations": all(call(a)==c["alloc_target"] for a in (c["scheme_alloc"],c["context_alloc"])),
        "cleanup": call(c["context_fail_free"])==c["free_target"],
        "reference": call(c["reference_call"])==c["reference_target"],
        "second_step": call(c["second_step_call"])==c["second_step_target"],
        "callback_pointer": hex(((read(0x4206dab8,4)&0xfffff000)+signed(read(c["callback_address_load"],4)>>20,12))&0xffffffff)==b["entry"],
        "division": all(call(a)==b["division_target"] for a in (b["first_divide"],b["loop_divide"])),
        "scheme_size": signed((read(0x4206da6c,2)>>2&31)|((read(0x4206da6c,2)>>12&1)<<5),6)==c["scheme_bytes"],
        "context_size": signed(read(0x4206da96,4)>>20,12)==c["context_bytes"],
        "term_count": signed((read(0x4206db3e,2)>>2&31)|((read(0x4206db3e,2)>>12&1)<<5),6)==t["term_count_atten3"],
        "derived_cost": c["requests_two_channels"]==2*(c["scheme_bytes"]+c["context_bytes"]) and b["selected_dynamic_array_bytes"]==2*((t["term_count_atten3"]*8+15)//16*16) and b["selected_local_frame_bytes"]==b["fixed_frame_bytes"]+b["selected_dynamic_array_bytes"] and b["selected_batch_divisions"]==t["term_count_atten3"]*b["selected_batch_calibration_calls"],
    }
    for name, ok in checks.items():
        assert ok, name
        print("PASS",name)
    print(f"PASS {len(checks)}/{len(checks)} static calibration anchor checks")
    # Independent arithmetic only: enumerate all 12-bit scalar values and
    # compare exact sum of five synthetic raw counts with incremental sums.
    # Not a model of proprietary calibration or temperature conversion.
    cfg = e["synthetic"]
    maximum, n = cfg["raw_max"], cfg["window"]
    assert maximum*n==cfg["max_sum"] and (maximum*n).bit_length()==cfg["minimum_unsigned_sum_bits"]
    for x in range(maximum+1):
        samples = [x]*n
        total = sum(samples)
        assert 0 <= total <= cfg["max_sum"]
        for index in range(n):
            replacement = maximum-x
            total += replacement-samples[index]
            samples[index] = replacement
            assert total == sum(samples) and 0 <= total <= cfg["max_sum"]
    print(f"PASS {maximum+1}/{maximum+1} synthetic raw-count envelope cases; not temperature equivalence")

if __name__ == "__main__":
    main()
