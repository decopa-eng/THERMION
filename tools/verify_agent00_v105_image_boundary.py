#!/usr/bin/env python3
"""Agent 00 Stage 142: validate the official Panda Breath V1.0.5 ESP app image and packaging boundary."""
import argparse, hashlib, struct
from pathlib import Path

EXPECTED_SIZE=1176464
EXPECTED_GIT_BLOB="80483ad1f35841b8c7c95ceea85f2ceb532d6612"
EXPECTED_ENTRY=0x40380438
EXPECTED_SEGMENTS=[
 (0x3c0e0020,222632),
 (0x3fc8da00,11204),
 (0x40380000,28284),
 (0x42000020,886748),
 (0x40386e7c,27472),
 (0x50000010,4),
]

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("repo_root",type=Path)
    root=ap.parse_args().repo_root
    d=root/"Firmware/1.0.5"
    image=d/"panda_breath_v1.0.5.bin"
    note=d/"readme.txt"
    data=image.read_bytes()
    assert len(data)==EXPECTED_SIZE,len(data)
    blob=hashlib.sha1(b"blob "+str(len(data)).encode()+b"\\0"+data).hexdigest()
    assert blob==EXPECTED_GIT_BLOB,blob
    assert data[0]==0xE9
    assert data[1]==6
    assert data[2]==2
    assert struct.unpack_from("<I",data,4)[0]==EXPECTED_ENTRY
    assert struct.unpack_from("<H",data,12)[0]==5
    p=24
    segments=[]
    for _ in range(data[1]):
        addr,n=struct.unpack_from("<II",data,p)
        segments.append((addr,n,p+8))
        p+=8+n
    assert [(a,n) for a,n,_ in segments]==EXPECTED_SEGMENTS
    assert p==0x11F360
    assert len(data)-p==48
    text=note.read_text(encoding="utf-8")
    assert "1.0.5" in text and "P3C" in text
    entries=sorted(x.name for x in d.iterdir())
    assert entries==["panda_breath_v1.0.5.bin","readme.txt"],entries
    print("PASS official V1.0.5 BIN Git blob identity and exact byte size")
    print("PASS ESP image magic, six segments, DIO header, entry point and chip-id field")
    print("PASS six image segment load addresses, lengths and file offsets")
    print("PASS official V1.0.5 directory contains only the application BIN and version note")
    print("LIMIT: standalone app image does not establish its absolute flash partition offset.")
    print("LIMIT: no bootloader/partition-table/factory bundle or USB flash manifest is present.")

if __name__=="__main__": main()
