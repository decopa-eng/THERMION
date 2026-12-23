#!/usr/bin/env python3
"""Ajan 01 independent host-only differential tests; no network or hardware."""
import json
import random
import subprocess
import sys
exe = sys.argv[1]
rng = random.Random(0x54484D)
names = ["IDLE","RUNNING","PAUSE","PREPARE","FINISH","FAILED","SLICING","FUTURE"]
count = 0
def run(raw, expected):
    global count
    p = subprocess.run([exe], input=raw, capture_output=True, check=True)
    out = p.stdout.decode().strip().split()
    if expected is None:
        assert out == ["reject"], (raw[:100], out)
    else:
        assert out[0] == "ok", (raw[:100], out)
        actual = (int(out[1]), float(out[2]), int(out[3]), int(out[4]), int(out[5]), int(out[6]))
        assert actual == expected, (actual, expected)
    count += 1
for i in range(256):
    f = {"command":"push_status"}
    if i & 1: f["chamber_temper"] = rng.randrange(-100, 100)/4
    if i & 2: f["gcode_state"] = names[i % len(names)]
    if i & 4: f["msg"] = i % 2
    f["extra"] = {"a":[None,True,False,1.25,"x"*rng.randrange(0,1000)]}
    raw = json.dumps({"print":f}, separators=(",",":"), ensure_ascii=True).encode()
    # Python DOM reference on same bytes (semantic comparison, not performance).
    d = json.loads(raw)["print"]
    st = d.get("gcode_state")
    run(raw,(int("chamber_temper" in d), d.get("chamber_temper",0), int(st is not None), names.index(st)+1 if st in names[:-1] else 0, int("msg" in d),d.get("msg",0)))
base = b'{"print":{"command":"push_status"}}'
bad = [
 b'',b'{}',b'[]',b'{"print":null}',base+b'x',base[:-1],
 b'{"print":{"command":"other"}}',
 b'{"print":{"command":"push_status","command":"push_status"}}',
 b'{"print":{"command":"push_status","msg":2}}',
 b'{"print":{"command":"push_status","msg":1.0}}',
 b'{"print":{"command":"push_status","chamber_temper":null}}',
 b'{"print":{"command":"push_status","chamber_temper":"25"}}',
 b'{"print":{"command":"push_status","chamber_temper":1e999}}',
 b'{"print":{"command":"push_status","chamber_temper":01}}',
 b'{"print":{"command":"push_status","chamber_temper":1.}}',
 b'{"print":{"command":"push_status","chamber_temper":1e}}',
 b'{"print":{"command":"push_status","chamber_temper":25,"chamber_temper":26}}',
 b'{"print":{"command":"push_status","gcode_state":""}}',
 b'{"print":{"command":"push_status","gcode_state":null}}',
 b'{"print":{"command":"push_status","x":[1,]}}',
 b'{"print":{"command":"push_status","x":truefalse}}',
 b'{"print":{"command":"push_status","x":{"a":1,}}}',
 b'{"print":{"command":"push_status","x":"\\q"}}',
 b'{"print":{"command":"push_status","x":"\x01"}}',
 b'{"print":{"command":"push_status","x":"\xc4\xb0"}}',
 b'{"print":{"command":"push_status","x":"\\u0130"}}',
 b'{"pr\\u0069nt":{"command":"push_status"}}',
 b'{"print":{"command":"push_status"},"print":{"command":"push_status"}}',
 b'{"print":{"command":"push_status","x":'+b'['*20+b'0'+b']'*20+b'}}',
 base+b' '*(32769-len(base)),
]
for raw in bad: run(raw,None)
run(base+b' '*(32768-len(base)),(0,0,0,0,0,0))
run(b'{"print":{"command":"push_status","x":"a\\nb","chamber_temper":-1.25e1}}',(1,-12.5,0,0,0,0))
print(f"AGENT01 differential: {count}/{count} PASS")
