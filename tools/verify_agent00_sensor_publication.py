#!/usr/bin/env python3
"""Static publication anchors plus an independent generation-tag model."""
import argparse
import hashlib
import itertools
import json
from pathlib import Path
from verify_agent00_adc_tables import segments

ROOT = Path(__file__).resolve().parents[1]

def main():
    p = argparse.ArgumentParser()
    p.add_argument("official_root", type=Path)
    args = p.parse_args()
    m = json.loads((ROOT / "research/manifest.json").read_text())
    e = json.loads((ROOT / "research/sensor-publication-coherency-evidence.json").read_text())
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
    def branch(site):
        a = int(site,16)
        h = read(a,2)
        if h & 3 != 3:
            assert h & 3 == 1 and h >> 13 in (6,7)
            j = ((h>>12&1)<<8)|((h>>10&3)<<3)|((h>>5&3)<<6)|((h>>3&3)<<1)|((h>>2&1)<<5)
            return hex(a+signed(j,9))
        w = read(a,4)
        assert w & 127 == 0x63
        j = ((w>>31)<<12)|((w>>7&1)<<11)|((w>>25&63)<<5)|((w>>8&15)<<1)
        return hex(a+signed(j,13))
    def transfer(site):
        a = int(site,16)
        h = read(a,2)
        if h & 3 != 3:
            assert h & 3 == 1 and h>>13 in (1,5)
            j = ((h>>12&1)<<11)|((h>>11&1)<<4)|((h>>9&3)<<8)|((h>>8&1)<<10)|((h>>7&1)<<6)|((h>>6&1)<<7)|((h>>3&7)<<1)|((h>>2&1)<<5)
            return hex((a+signed(j,12))&0xffffffff)
        w = read(a,4)
        if w&127 == 0x6f:
            j = ((w>>31)<<20)|((w>>12&255)<<12)|((w>>20&1)<<11)|((w>>21&1023)<<1)
            return hex((a+signed(j,21))&0xffffffff)
        prev=read(a-4,4)
        assert w&127==0x67 and prev&127==0x17 and (prev>>7&31)==(w>>15&31)
        return hex((a-4+(prev&0xfffff000)+signed(w>>20,12))&0xfffffffe)
    def store(site, kind):
        w = read(site,4)
        assert w&127==0x23 and (w>>12&7)==kind
        return signed((w>>25<<5)|(w>>7&31),12)
    f, pub, con = e["failure"], e["publication"], e["consumer"]
    checks = {
        "success_branches": all(branch(x["success_branch"])==x["success_target"] for x in f["checks"]),
        "failure_edges": all(transfer(x["error_transfer"])==x["error_target"] for x in f["checks"]),
        "abort_edge": transfer(f["abort_call"])==f["abort_target"],
        "print_edge": transfer(f["print_call"])==f["print_target"],
        "gate_skip_edges": all(branch(x["branch"])==x["skip_target"] for x in pub["gates"]),
        "getter_edges": all(transfer(x)==pub["getter"] for x in pub["getter_direct_callers"]),
        "temperature_byte_stores": all(store(x["temperature_store"],0)==(-836 if x["temperature_store"] in ("0x4200876a","0x42008866") else x["offsets"][0]) for x in pub["paths"]),
        "status_byte_stores": all(store(x["status_store"],0)==x["offsets"][1] for x in pub["paths"]),
        "timestamp_word_store": store(pub["timestamp_store"],2)==-852,
        "timestamp_fences": all(read(x,4)==0x0ff0000f for x in pub["fences"]),
        "consumer_getter": transfer(con["getter_call"])==pub["getter"],
        "consumer_byte_reads": all((read(x,4)&127)==3 and (read(x,4)>>12&7)==4 and signed(read(x,4)>>20,12)==off for x,off in zip(con["status_loads"],con["status_offsets"])),
    }
    for name, ok in checks.items():
        assert ok,name
        print("PASS",name)
    print(f"PASS {len(checks)}/{len(checks)} static publication anchors")
    # Generation-tag model, not vendor emulation. Each role begins stale.
    # A completed new logical pair requires both fields and the right channel.
    scenarios=cuts=incomplete=complete=0
    mixed=False
    for selector0,selector1,g0,g1 in itertools.product((0,1),repeat=4):
        fields=[[(0,0),(0,0)],[(0,1),(0,1)]]
        stamp=0
        scenarios+=1
        cuts+=1
        for ch,sel,gate in ((0,selector0,g0),(1,selector1,g1)):
            if gate:
                role=ch^sel
                fields[role][0]=(1,ch)
                cuts+=1
                mixed |= fields[role][0]!=fields[role][1]
                fields[role][1]=(1,ch)
                cuts+=1
        stamp=1
        cuts+=1
        valid=all(pair[0]==pair[1] and pair[0][0]==stamp for pair in fields) and {pair[0][1] for pair in fields}=={0,1}
        if valid:
            complete+=1
        else:
            incomplete+=1
    cfg=e["abstract_model"]
    assert (scenarios,cuts,incomplete,complete,mixed)==(cfg["total_scenarios"],cfg["cut_points"],cfg["final_incomplete_despite_fresh_loop_stamp"],cfg["final_complete"],True)
    print(f"PASS {scenarios}/{scenarios} abstract publication scenarios, {cuts} cut points; {incomplete} incomplete final snapshots under model assumptions")

if __name__=="__main__":
    main()
