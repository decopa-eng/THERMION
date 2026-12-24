#!/usr/bin/env python3
"""Read-only SDK archive dependency inventory; no link or runtime."""
import collections,hashlib,json,os,pathlib,re,subprocess
P=pathlib.Path
root=P(os.environ["IDF_PATH"])/"components/esp_wifi/lib/esp32c3"
names=["core","espnow","mesh","net80211","pp","smartconfig","wapi"]
def call(*args):return subprocess.check_output([str(x) for x in args],text=True)
records={}
for name in names:
    p=root/("lib"+name+".a")
    members=call("riscv32-esp-elf-ar","t",p).splitlines()
    dump=call("riscv32-esp-elf-readelf","-Ws",p)
    defined=collections.defaultdict(set); imports=collections.defaultdict(set)
    seen=0
    for line in dump.splitlines():
        if line.startswith("File: "):seen+=1
        m=re.match(r"^\s*\d+:\s+[0-9a-fA-F]+\s+\d+\s+(\S+)\s+(GLOBAL|WEAK|UNIQUE)\s+(\S+)\s+(\S+)\s+(\S+)",line)
        if not m:continue
        typ,bind,vis,ndx,sym=m.groups()
        if ndx=="UND":imports[sym].add(bind)
        else:defined[sym].add(bind)
    assert seen==len(members) and len(members)>0,(name,seen,len(members))
    records[name]={"sha256":hashlib.sha256(p.read_bytes()).hexdigest(),"file_bytes":p.stat().st_size,"members":len(members),"defined":{s:sorted(v) for s,v in defined.items()},"imports":{s:sorted(v) for s,v in imports.items()}}
    print("ARCHIVE_COMPLETE="+name,flush=True)
providers=collections.defaultdict(set)
for name,r in records.items():
    for s in r["defined"]:providers[s].add(name)
rows=[];edges=[]
for name,r in records.items():
    counts=collections.Counter()
    for sym,binds in r["imports"].items():
        # Weak-only requirements do not establish a required archive extraction.
        if set(binds)=={"WEAK"}:
            counts["weak_only"]+=1;continue
        ps=providers[sym]
        if name in ps:counts["same_archive_possible"]+=1
        elif not ps:counts["outside_inventory"]+=1
        elif len(ps)==1:counts["unique_other_archive"]+=1
        else:counts["multiple_other_archives"]+=1
    assert sum(counts.values())==len(r["imports"])
    rows.append(dict(archive=name,members=r["members"],sha256=r["sha256"],file_bytes=r["file_bytes"],definitions=len(r["defined"]),imports=len(r["imports"]),classes={k:counts[k] for k in ("weak_only","same_archive_possible","outside_inventory","unique_other_archive","multiple_other_archives")}))
    for other in names:
        if other==name:continue
        unique=sum(1 for s,b in r["imports"].items() if set(b)!={"WEAK"} and providers[s]=={other})
        possible=sum(1 for s,b in r["imports"].items() if set(b)!={"WEAK"} and name not in providers[s] and other in providers[s])
        assert unique<=possible
        edges.append(dict(source=name,target=other,unique=unique,possible=possible))
    assert sum(x["unique"] for x in edges if x["source"]==name)==counts["unique_other_archive"]
assert len(edges)==42
print("BEGIN_R040_JSON")
print(json.dumps({"rows":rows,"edges":edges},separators=(",",":")))
print("END_R040_JSON")
print("R040_DEPENDENCY_INVENTORY_PASS")
