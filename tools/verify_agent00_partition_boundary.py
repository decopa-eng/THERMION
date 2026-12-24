#!/usr/bin/env python3
"""Verify distributed image metadata, not physical flash configuration."""
import argparse
import hashlib
import json
import struct
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def main():
    p=argparse.ArgumentParser()
    p.add_argument("official_root",type=Path)
    args=p.parse_args()
    m=json.loads((ROOT/"research/manifest.json").read_text())
    e=json.loads((ROOT/"research/hardware-protection-partition-boundary-evidence.json").read_text())
    assert m["source_commit"]==e["source_commit"]
    assert len(m["images"])==len(e["images"])==6
    for row,x in zip(m["images"],e["images"]):
        data=(args.official_root/row["path"]).read_bytes()
        assert row["version"]==x["version"] and row["git_blob"]==x["blob"]
        assert len(data)==row["size"]==x["bytes"] and hashlib.sha256(data).hexdigest()==row["sha256"]
        p=24
        for _ in range(data[1]):
            _,size=struct.unpack_from("<II",data,p)
            p+=8+size
        end=(p+16)&~15
        h=e["header"]
        assert data[0]==h["magic"] and data[1]==h["segments"] and data[2]==h["flash_mode"]
        assert data[3]>>4==h["flash_size_code"] and data[3]&15==h["flash_speed_code"]
        assert struct.unpack_from("<H",data,12)[0]==h["chip"] and struct.unpack_from("<I",data,32)[0]==int(h["app_descriptor"],16)
        assert struct.unpack_from("<I",data,36)[0]==h["secure_version"] and data[23]==h["hash_appended"]
        assert len(data)-end==h["tail_bytes"] and hashlib.sha256(data[:end]).digest()==data[end:]
        raw=valid=pairs=md5=0
        i=data.find(b"\xaa\x50")
        while i!=-1:
            if i+32<=len(data):
                raw+=1
                typ=data[i+2]
                off,size=struct.unpack_from("<II",data,i+4)
                if typ in (0,1) and off and size and off%4096==0 and size%4096==0 and off+size<=16777216 and (typ!=0 or off%65536==0):
                    valid+=1
                    if i+64<=len(data) and data[i+32:i+34]==b"\xaa\x50":
                        pairs+=1
            i=data.find(b"\xaa\x50",i+1)
        marker=b"\xeb\xeb"+b"\xff"*14
        i=data.find(marker)
        while i!=-1:
            if i+32<=len(data):
                md5+=1
            i=data.find(marker,i+1)
        assert (raw,valid,pairs,md5)==(x["partition_magic_hits"],x["plausible_standard_entries"],x["adjacent_candidates"],x["md5_marker_hits"])
        print("PASS",x["version"],"header, appended digest and full-file partition screen")
    print("PASS 6/6 application partition boundary groups")
if __name__=="__main__":
    main()
