"""Source-backed section accounting for the pinned ESP32-C3 flash layout.

Keep exact ELF totals. Do not treat mapped padding or shared aliases as
independent RAM allocations, or infer packed BIN size from ELF spans.
"""
import json

DUMMY=".flash_rodata_dummy"
PAGE=65536
PINNED_LAYOUT={
    "sdk_commit":"051e4c4eb20346e043cdd47bc388fde75ff8af63",
    "components/esp_system/ld/ld.flash.sections":"22cc9e2ae47a55f5ff3d9c13da6c72fc88ae752b",
    "components/esp_system/ld/ld.dram.sections":"1a14460deda076eb129237c6b43a26b09f32bb26",
    "components/esp_system/ld/ld.iram.sections":"42f1b50d7525678e2a8d90aec3da9ee37d92bb02",
    "components/esp_system/ld/ld.common":"a4a19c54fe174790c75d0762ece80aab35aeccdd"
}

def require(ok,msg):
    if not ok: raise ValueError(msg)

def classify(resources,page):
    require(page==PAGE,"unqualified MMU page size")
    rows=[r for r in resources["sections"] if r["allocated"]]
    by={r["name"]:r for r in rows}
    require(len(by)==len(rows),"duplicate allocated name")
    for r in rows:
        require(type(r["bytes"]) is int and r["bytes"]>=0,"invalid size")
    require(sum(r["bytes"] for r in rows if not r["nobits"])==
            resources["allocated_file_backed_section_bytes"],"file-backed total mismatch")
    require(sum(r["bytes"] for r in rows if r["nobits"])==
            resources["allocated_nobits_section_bytes"],"NOBITS total mismatch")
    require(all(n in by for n in (DUMMY,".flash.text",".flash.appdesc",
                                  ".dram0.dummy",".iram0.text",".iram0.text_end")),"layout inventory")
    d,t,desc=(by[n] for n in (DUMMY,".flash.text",".flash.appdesc"))
    da,ta,ra=(int(r["address"],16) for r in (d,t,desc))
    require(d["nobits"] and not t["nobits"] and not desc["nobits"],"flash section kind")
    # Specific observed pinned layout: matching 0x20 mapping header offset,
    # and contiguous descriptor after the reserved virtual code-page span.
    require(da%page==ta%page==ra%page==0x20,"mapping header offset")
    end=da+d["bytes"]
    expected=((da+t["bytes"]+page-1)//page)*page+0x20
    require(end==ra==expected,"dummy page geometry mismatch")
    alias=by[".dram0.dummy"]
    iram,tail=by[".iram0.text"],by[".iram0.text_end"]
    require(alias["nobits"] and tail["nobits"] and not iram["nobits"] and
            alias["bytes"]==iram["bytes"]+tail["bytes"],"shared D/IRAM alias geometry")
    # Preserve all other sections, including unknown ones, verbatim.
    ram_named=[r for r in rows if r["name"].startswith((".dram",".iram",".rtc"))]
    return {"mapping_page_bytes":page,"flash_virtual_dummy_bytes":d["bytes"],
            "flash_text_bytes":t["bytes"],"flash_rodata_bytes":by.get(".flash.rodata",{"bytes":0})["bytes"],
            "flash_text_page_count":d["bytes"]//page,
            "text_growth_before_next_mapping_page":d["bytes"]-0x20-t["bytes"],
            "shared_dram_alias_bytes":alias["bytes"],
            "ram_named_nonalias_sections":{r["name"]:r["bytes"] for r in ram_named if r["name"]!=".dram0.dummy"},
            "nobits_excluding_flash_dummy":resources["allocated_nobits_section_bytes"]-d["bytes"],
            "actual_flash_image_measured":False,"peak_runtime_ram_measured":False}

def compare(a,b,page):
    x,y=classify(a,page),classify(b,page)
    aa={r["name"]:r for r in a["sections"] if r["allocated"]}
    bb={r["name"]:r for r in b["sections"] if r["allocated"]}
    names=sorted(aa.keys()|bb.keys())
    changes=[]
    for n in names:
        p,q=aa.get(n),bb.get(n)
        if p and q: require(p["nobits"]==q["nobits"],"section kind drift: "+n)
        old,new=(p["bytes"] if p else 0),(q["bytes"] if q else 0)
        changes.append({"name":n,"baseline":old,"combined":new,"delta":new-old,
                        "nobits":(p or q)["nobits"]})
    for flag,key in ((False,"allocated_file_backed_section_bytes"),(True,"allocated_nobits_section_bytes")):
        require(sum(r["delta"] for r in changes if r["nobits"]==flag)==b[key]-a[key],"delta mismatch")
    return {"scope":"PINNED_STATIC_SECTION_ATTRIBUTION_NOT_BIN_OR_RUNTIME",
            "layout_source":PINNED_LAYOUT,"baseline":x,"combined":y,"section_deltas":changes,
            "flash_virtual_dummy_delta":y["flash_virtual_dummy_bytes"]-x["flash_virtual_dummy_bytes"],
            "other_nobits_delta":y["nobits_excluding_flash_dummy"]-x["nobits_excluding_flash_dummy"],
            "ram_named_nonalias_unchanged":x["ram_named_nonalias_sections"]==y["ram_named_nonalias_sections"],
            "actual_flash_image_measured":False,"peak_runtime_ram_measured":False}

def selftest():
    import copy
    def fixture(text):
        def r(n,size,addr,nobits):
            return {"name":n,"bytes":size,"address":hex(addr),"allocated":True,"nobits":nobits}
        pages=(0x20+text+PAGE-1)//PAGE
        rows=[r(".flash.text",text,0x42000020,False),
              r(DUMMY,pages*PAGE,0x3c000020,True),
              r(".flash.appdesc",256,0x3c000020+pages*PAGE,False),
              r(".iram0.text",100,0x40380000,False),
              r(".iram0.text_end",28,0x40380064,True),
              r(".dram0.dummy",128,0x3fc80000,True),
              r(".dram0.bss",20,0x3fc80080,True)]
        return {"sections":rows,"allocated_file_backed_section_bytes":sum(x["bytes"] for x in rows if not x["nobits"]),
                "allocated_nobits_section_bytes":sum(x["bytes"] for x in rows if x["nobits"])}
    a,b=fixture(65096),fixture(69938)
    e=compare(a,b,PAGE)
    require(e["flash_virtual_dummy_delta"]==PAGE and e["other_nobits_delta"]==0 and
            e["ram_named_nonalias_unchanged"],"page crossing")
    require(classify(fixture(PAGE-32),PAGE)["flash_text_page_count"]==1 and
            classify(fixture(PAGE-31),PAGE)["flash_text_page_count"]==2,"page boundary")
    bad=[]
    for i,key,val in ((1,"nobits",False),(1,"bytes",0),(2,"address","0x3c010024"),
                      (5,"bytes",127),(0,"bytes",-1),(6,"name",".iram0.text")):
        x=copy.deepcopy(b);x["sections"][i][key]=val
        # Recompute totals so geometry checks are tested independently.
        x["allocated_file_backed_section_bytes"]=sum(r["bytes"] for r in x["sections"] if not r["nobits"])
        x["allocated_nobits_section_bytes"]=sum(r["bytes"] for r in x["sections"] if r["nobits"])
        bad.append((x,PAGE))
    bad.append((b,32768))
    x=copy.deepcopy(b);x["allocated_nobits_section_bytes"]+=1;bad.append((x,PAGE))
    for x,p in bad:
        try: compare(a,x,p)
        except ValueError: continue
        raise ValueError("invalid layout accepted")
    print("THERMION_COMBINED_LAYOUT_SELFTEST "+json.dumps({"negative_cases":len(bad)}),flush=True)
