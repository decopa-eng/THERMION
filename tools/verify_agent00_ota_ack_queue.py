#!/usr/bin/env python3
"""Stage 131: trace OTA status into the bounded application outbound-message staging path."""
import argparse, hashlib, json, struct
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
FW_COMMIT="2b9596864c24d57048f6ae2f8554dceb617c3241"
FW_SHA="a524637e011de75435c409fc6f7afb5cc63970c1bcd03ed983c854103fb57207"
IDF_COMMIT="6db3dc25df7325c1c81b7cd7d4e42babff7a818e"

def sx(v,b): return v-(1<<b) if v&(1<<(b-1)) else v

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("firmware_root",type=Path)
    ap.add_argument("idf_root",type=Path)
    a=ap.parse_args()
    manifest=json.loads((ROOT/"research/manifest.json").read_text())
    row=next(x for x in manifest["images"] if x["version"]=="04.00.00.02")
    blob=(a.firmware_root/row["path"]).read_bytes()
    assert hashlib.sha256(blob).hexdigest()==row["sha256"]==FW_SHA
    p=24;segments=[]
    for _ in range(blob[1]):
        base,n=struct.unpack_from("<II",blob,p);p+=8
        segments.append((base,blob[p:p+n]));p+=n
    def raw(addr,n):
        for base,data in segments:
            if base<=addr and addr+n<=base+len(data):return data[addr-base:addr-base+n]
        raise AssertionError(f"unmapped {addr:#x}")
    def u16(addr):return int.from_bytes(raw(addr,2),"little")
    def u32(addr):return int.from_bytes(raw(addr,4),"little")
    def jal(addr):
        x=u32(addr);assert x&127==0x6f,(hex(addr),hex(x))
        imm=((x>>31)<<20)|(((x>>12)&255)<<12)|(((x>>20)&1)<<11)|(((x>>21)&1023)<<1)
        return (addr+sx(imm,21))&0xffffffff
    def auipc_jalr(pc):
        x=u32(pc);y=u32(pc+4)
        assert x&127==0x17,(hex(pc),hex(x))
        assert y&127==0x67 and ((y>>15)&31)==((x>>7)&31),(hex(pc+4),hex(y))
        return ((pc+(x&0xfffff000)+sx(y>>20,12))&0xfffffffe)
    def lui_addi(pc,base_rd,expected,out_rd=None):
        x=u32(pc);y=u32(pc+4)
        if out_rd is None:out_rd=base_rd
        assert x&127==0x37 and ((x>>7)&31)==base_rd,(hex(pc),hex(x))
        assert y&127==0x13 and ((y>>7)&31)==out_rd and ((y>>15)&31)==base_rd and ((y>>12)&7)==0,(hex(pc+4),hex(y))
        value=((x&0xfffff000)+sx(y>>20,12))&0xffffffff
        assert value==expected,(hex(pc),hex(value),hex(expected))
    def c_mv(pc,rd,rs):
        x=u16(pc)
        return x&3==2 and ((x>>13)&7)==4 and ((x>>12)&1)==0 and ((x>>7)&31)==rd and ((x>>2)&31)==rs and rs!=0
    def c_li(pc,rd,imm):
        x=u16(pc)
        value=sx((((x>>12)&1)<<5)|((x>>2)&31),6)
        return x&3==1 and ((x>>13)&7)==2 and ((x>>7)&31)==rd and value==imm
    def c_addi(pc,rd,imm):
        x=u16(pc)
        value=sx((((x>>12)&1)<<5)|((x>>2)&31),6)
        return x&3==1 and ((x>>13)&7)==0 and ((x>>7)&31)==rd and value==imm
    def c_lui(pc,rd,imm):
        x=u16(pc)
        value=sx((((x>>12)&1)<<5)|((x>>2)&31),6)<<12
        return x&3==1 and ((x>>13)&7)==3 and ((x>>7)&31)==rd and value==imm
    def addi(pc,rd,rs,imm):
        x=u32(pc)
        return x&127==0x13 and ((x>>7)&31)==rd and ((x>>15)&31)==rs and ((x>>12)&7)==0 and sx(x>>20,12)==imm
    def branch(pc,funct3,rs1,rs2,target):
        x=u32(pc);assert x&127==0x63
        off=((x>>31)<<12)|(((x>>7)&1)<<11)|(((x>>25)&63)<<5)|(((x>>8)&15)<<1)
        return ((x>>12)&7)==funct3 and ((x>>15)&31)==rs1 and ((x>>20)&31)==rs2 and ((pc+sx(off,13))&0xffffffff)==target
    def store(pc,funct3,rs2,rs1,offset):
        x=u32(pc)
        imm=((x>>25)<<5)|((x>>7)&31)
        return x&127==0x23 and ((x>>12)&7)==funct3 and ((x>>20)&31)==rs2 and ((x>>15)&31)==rs1 and sx(imm,12)==offset
    def c_swsp(pc,rs2,offset):
        x=u16(pc)
        imm=(((x>>9)&15)<<2)|(((x>>7)&3)<<6)
        return x&3==2 and ((x>>13)&7)==6 and ((x>>2)&31)==rs2 and imm==offset
    # OTA worker passes the seventh configured topic-slot address as route key to the queue function.
    lui_addi(0x4200ccc0,14,0x3fc96000+1453,10)
    x=u32(0x4200ccc4)
    assert x&127==0x13 and ((x>>7)&31)==10 and ((x>>15)&31)==14 and sx(x>>20,12)==1453
    assert c_mv(0x4200ccc8,13,18)       # a3 <- s2
    assert c_li(0x4200ccca,12,0)        # a2 <- 0
    assert c_mv(0x4200cccc,11,9)        # a1 <- s1 payload
    assert jal(0x4200ccce)==0x4200c67c  # direct call into message staging
    # Topic table: seven destination slots are laid out in ascending 8-byte descriptor order.
    # The topic formatter's seven calls are independently fixed by Stage 130.
    slots=[
      (0x4200ddb6,0x4200dda4,877,32),
      (0x4200dd7c,0x4200dd74,973,40),
      (0x4200dd86,0x4200dd7e,1069,48),
      (0x4200dd90,0x4200dd88,1165,56),
      (0x4200dd9a,0x4200dd92,1261,64),
      (0x4200ddac,0x4200dd9c,1357,72),
      (0x4200ddce,0x4200ddae,1453,80),
    ]
    for store_pc,lui_pc,offset,stack_off in slots:
        x=u32(lui_pc);rd=(x>>7)&31
        lui_addi(lui_pc,rd,0x3fc96000+offset)
        assert c_swsp(store_pc,rd,stack_off),(hex(store_pc),rd,stack_off)
    # Channel constructor order: down/cmd, down/config, down/reply, up/state,
    # up/telemetry, up/event, up/ack. Therefore slot 6 / offset 1453 is up/ack.
    assert jal(0x4200ddd2)==0x42045530
    # The queue dispatcher captures route, payload, length/context arguments.
    assert c_mv(0x4200c6b6,19,10)  # s3 <- a0 route key
    assert c_mv(0x4200c6b8,22,11)  # s6 <- a1 payload
    assert c_mv(0x4200c6ba,23,12)  # s7 <- a2 optional context
    assert c_mv(0x4200c6bc,20,13)  # s4 <- a3 metadata/context
    # Four outbound channel slots are compared exactly; last slot maps to route index 3.
    channels=[
      (0x4200c6f0,0x4200c6f4,0x4200c6f8,0x4200c73e,1165,0),
      (0x4200c6fc,0x4200c700,0x4200c704,0x4200c7d0,1261,1),
      (0x4200c708,0x4200c70c,0x4200c710,0x4200c7d4,1357,2),
      (0x4200c714,0x4200c718,0x4200c71e,0x4200c740,1453,3),
    ]
    for hi,lo,br,target,off,index in channels:
        lui_addi(hi,(u32(hi)>>7)&31,0x3fc96000+off)
        assert branch(br,0,19,(u32(lo)>>7)&31,target)
    assert c_li(0x4200c71c,21,3)  # route slot 1453 selects outbound channel index 3
    # Payload size: strlen(payload)+1; reject if strictly greater than 2048.
    assert auipc_jalr(0x4200c6da)==0x40000374  # ESP32-C3 ROM strlen
    assert c_mv(0x4200c6d8,10,22)
    assert (u32(0x4200c6e4)&127)==0x13 and ((u32(0x4200c6e4)>>7)&31)==8 and ((u32(0x4200c6e4)>>15)&31)==10 and sx(u32(0x4200c6e4)>>20,12)==1
    assert c_lui(0x4200c6e2,15,0x1000) and addi(0x4200c6e8,15,15,-2048)
    assert branch(0x4200c6ec,6,15,8,0x4200c722)  # BLTU size check
    # Bounded staging buffer: max 0x1800 (6144); append copies into fixed buffer.
    assert c_lui(0x4200c744,23,0x2000) and addi(0x4200c748,23,23,-2048)
    assert c_li(0x4200c746,25,4)  # no more than four pending staging records
    assert branch(0x4200c76e,7,15,25,0x4200c7c4)  # reject once four records are pending
    assert branch(0x4200c77a,6,23,15,0x4200c7c4)  # reject if aggregate buffer extent exceeds 0x1800
    lui_addi(0x4200c77e,15,0x3fc96000+1552)
    assert c_mv(0x4200c784,12,8)   # a2 <- payload length including NUL
    # c.add a0,a5
    h=u16(0x4200c788)
    assert h&3==2 and ((h>>13)&7)==4 and ((h>>12)&1)==1 and ((h>>7)&31)==10 and ((h>>2)&31)==15
    assert c_mv(0x4200c78a,11,22)
    assert auipc_jalr(0x4200c78c)==0x40000358  # ROM memcpy
    # Queue slot records: payload length, channel index, aux field; head/count metadata updated.
    assert store(0x4200c7ac,1,8,9,816)
    assert store(0x4200c7b6,0,21,9,818)
    assert store(0x4200c7ba,2,20,9,820)
    assert store(0x4200c7b0,0,14,18,866)
    assert store(0x4200c7be,1,8,18,864)
    # SDK ROM symbol check.
    rom=(a.idf_root/"components/esp_rom/esp32c3/ld/esp32c3.rom.newlib.ld").read_text()
    assert "strlen = 0x40000374;" in rom and "memcpy = 0x40000358;" in rom
    print("PASS 4/4 OTA caller route/payload/context ABI to shared staging function")
    print("PASS 7/7 topic-slot address assignments and seven-entry descriptor order")
    print("PASS 4/4 outbound route-slot comparisons and channel-index selection")
    print("PASS 4/4 payload strlen, NUL accounting, 2048-byte maximum and reject branch")
    print("PASS 7/7 bounded staging buffer, four-record limit, 6144-byte extent, memcpy and metadata fields")
    print("PASS 2/2 ESP32-C3 ROM strlen/memcpy symbol bindings")
    print("RESULT: OTA status is staged on the final configured outbound topic slot (up/ack by Stage 130 topic order); broker publish is not proven.")
if __name__=="__main__":main()
