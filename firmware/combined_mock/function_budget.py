"""Compare individual compiler frames as well as TU maxima."""
import copy
import json
import pathlib
import re

REFERENCE=pathlib.Path(__file__).with_name("function-baseline-rev104.json")
SCOPE="MATCHED_STATIC_COMPILER_FUNCTION_FRAMES_NOT_CALL_CHAIN_PEAK"
PROFILES=("0","5","6","7","8","9","10","11","12")

def require(ok,msg):
    if not ok: raise ValueError(msg)

def rows_for(frame):
    rows={}
    for row in frame["rows"]:
        match=re.fullmatch(r"(.+?):[0-9]+:[0-9]+:(.+)",row["function"])
        require(match is not None,"unrecognized compiler frame identity")
        key=match[1]+":"+match[2]
        require(key not in rows,"ambiguous compiler frame identity: "+key)
        size=row["bytes"]
        require(type(size) is int and size>=0,"invalid compiler frame size")
        require(row["kind"] in ("static","dynamic,bounded"),"unbounded or unknown frame kind")
        rows[key]=[row["kind"],size]
    maximum=frame["maximum_frame_bytes"]
    require(type(maximum) is int and maximum>=0 and bool(rows) and
            max(r[1] for r in rows.values())==maximum,"frame maximum mismatch")
    return rows

def expand(reference):
    require(type(reference["schema"]) is int and reference["schema"]==1 and
            reference["scope"]==SCOPE and
            reference["profiles"]==list(PROFILES),"function reference context")
    require(len(reference["units"])==41,"function reference TU inventory")
    result={p:{} for p in PROFILES}
    for unit,variants in reference["units"].items():
        for variant in variants:
            require(type(variant["profiles"]) is list and bool(variant["profiles"]),
                    "empty or invalid reference profile variant")
            rows=variant["rows"]
            require(type(rows) is dict and bool(rows),"empty or invalid reference function rows")
            for name,row in rows.items():
                require(type(name) is str and bool(name) and type(row) is list and
                        len(row)==2 and row[0] in ("static","dynamic,bounded") and
                        type(row[1]) is int and row[1]>=0,"invalid reference function row")
            for profile in variant["profiles"]:
                require(profile in result and unit not in result[profile],
                        "duplicate or unknown reference profile/TU")
                # Profiles may share compressed reference variants, but
                # expanded snapshots must not alias across profiles.
                result[profile][unit]=copy.deepcopy(variant["rows"])
    require(all(set(units)==set(reference["units"]) for units in result.values()),
            "incomplete function reference")
    return result

def snapshot(profiles):
    out={}
    for p in profiles:
        key=str(p["profile"])
        require(key not in out,"duplicate function profile")
        out[key]={unit:rows_for(frame) for unit,frame in p["all_first_party_frames"].items()}
        require(len(out[key])==p["first_party_units"],"function TU count mismatch")
    return out

def compare(reference,observed):
    baseline=expand(reference)
    require(set(baseline)==set(observed),"function profile inventory drift")
    changes=[]
    checked=0
    for profile in PROFILES:
        a,b=baseline[profile],observed[profile]
        require(set(a)==set(b),"function TU inventory drift: "+profile)
        for unit in sorted(a):
            old,new=a[unit],b[unit]
            require(set(old)==set(new),"function inventory drift: "+profile+"/"+unit+
                    " missing="+repr(sorted(set(old)-set(new)))+
                    " extra="+repr(sorted(set(new)-set(old))))
            for name in sorted(old):
                before,after=old[name],new[name]
                require(len(before)==len(after)==2 and before[0]==after[0] and
                        before[0] in ("static","dynamic,bounded"),
                        "function frame kind drift: "+name)
                require(all(type(x) is int and x>=0 for x in (before[1],after[1])),
                        "invalid function frame size")
                checked+=1
                if before[1]!=after[1]:
                    changes.append({"profile":profile,"unit":unit,"function":name,
                                    "baseline":before[1],"observed":after[1],
                                    "delta":after[1]-before[1]})
    return {"scope":SCOPE,"reference_commit":reference["tested_commit"],
            "checked_functions":checked,
            "regressions":[x for x in changes if x["delta"]>0],
            "improvements":[x for x in changes if x["delta"]<0],
            "runtime_measured":False}

def verify(profiles):
    report=compare(json.loads(REFERENCE.read_text()),snapshot(profiles))
    print("THERMION_COMBINED_FUNCTION_BUDGET "+json.dumps(report,sort_keys=True),flush=True)
    require(not report["regressions"],"individual compiler frame regression")
    return report

def selftest():
    reference=json.loads(REFERENCE.read_text())
    base=expand(reference)
    report=compare(reference,base)
    require(report["checked_functions"]==2103 and not report["regressions"] and
            not report["improvements"],"function reference identity")
    # Verify independence for every compressed reference variant, including
    # nested mutable rows, and reject malformed reference variants themselves.
    shared=0
    for unit,variants in reference["units"].items():
        for variant in variants:
            rows=variant["rows"]
            copies=[base[p][unit] for p in variant["profiles"]]
            require(len({id(x) for x in [rows,*copies]})==len(copies)+1,
                    "reference profile map alias")
            for name in rows:
                require(len({id(x[name]) for x in [rows,*copies]})==len(copies)+1,
                        "reference profile row alias")
            if len(copies)>1: shared+=1
    require(shared>0,"no shared reference variant fixture")
    malformed=[]
    x=copy.deepcopy(reference);x["schema"]=True;malformed.append(x)
    first_unit=next(iter(reference["units"]))
    x=copy.deepcopy(reference);x["units"][first_unit][0]["profiles"]=[];malformed.append(x)
    x=copy.deepcopy(reference);x["units"][first_unit][0]["rows"]={};malformed.append(x)
    first_name=next(iter(reference["units"][first_unit][0]["rows"]))
    for value in (["static",True],["static",-1],["dynamic",8],["static"],"static"):
        x=copy.deepcopy(reference);x["units"][first_unit][0]["rows"][first_name]=value
        malformed.append(x)
    for x in malformed:
        try:expand(x)
        except ValueError:continue
        raise ValueError("invalid function reference accepted")
    # Explicitly exercise growth hidden by an unchanged TU maximum.
    selected=None
    for unit,rows in base["12"].items():
        maximum=max(x[1] for x in rows.values())
        for name,row in rows.items():
            if row[1]<maximum:
                selected=(unit,name,maximum)
                break
        if selected: break
    require(selected is not None,"no nonmax function fixture")
    unit,name,maximum=selected
    grown=copy.deepcopy(base)
    grown["12"][unit][name][1]+=1
    require(max(x[1] for x in grown["12"][unit].values())==maximum,
            "fixture changed TU maximum")
    require(len(compare(reference,grown)["regressions"])==1,"hidden growth missed")
    invalid=[]
    x=copy.deepcopy(base);del x["12"][unit][name];invalid.append(x)
    x=copy.deepcopy(base);x["12"][unit]["new function"]=["static",0];invalid.append(x)
    x=copy.deepcopy(base);x["12"][unit][name][0]="dynamic,bounded";invalid.append(x)
    x=copy.deepcopy(base);x["12"][unit][name][1]=-1;invalid.append(x)
    x=copy.deepcopy(base);x["12"][unit][name][1]=True;invalid.append(x)
    x=copy.deepcopy(base);del x["12"][unit];invalid.append(x)
    for x in invalid:
        try:compare(reference,x)
        except ValueError:continue
        raise ValueError("invalid function inventory accepted")
    one={"function":"src.cpp:1:2:void test()","bytes":8,"kind":"static"}
    moved={**one,"function":"src.cpp:100:200:void test()"}
    require(rows_for({"rows":[one],"maximum_frame_bytes":8})==
            rows_for({"rows":[moved],"maximum_frame_bytes":8}),"source line drift")
    for sample in (
        {"rows":[one,moved],"maximum_frame_bytes":8},
        {"rows":[{**one,"kind":"dynamic"}],"maximum_frame_bytes":8},
        {"rows":[one],"maximum_frame_bytes":9},
        {"rows":[{**one,"bytes":1}],"maximum_frame_bytes":True},
        {"rows":[one],"maximum_frame_bytes":8.0},
        {"rows":[{**one,"function":"bad"}],"maximum_frame_bytes":8}):
        try:rows_for(sample)
        except ValueError:continue
        raise ValueError("invalid compiler row accepted")
    print("THERMION_COMBINED_FUNCTION_SELFTEST "+json.dumps(
        {"negative_cases":1+len(invalid)+6+len(malformed),
         "shared_variants_checked":shared,"checked_functions":report["checked_functions"]}),flush=True)
