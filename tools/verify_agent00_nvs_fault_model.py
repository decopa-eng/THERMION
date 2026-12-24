#!/usr/bin/env python3
"""Independent requirements-level model; no real NVS or firmware execution."""
import json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def main():
    basis=json.loads((ROOT/"research/nvs-cross-version-migration-evidence.json").read_text())
    e=json.loads((ROOT/"research/nvs-migration-fault-model-evidence.json").read_text())
    assert e["source_commit"]==basis["source_commit"]
    versions=basis["legacy"]+[basis["new_04"]]
    schemas={x["version"]:{r["key"]:r["bytes"] for r in x["records"]} for x in versions}
    assert len(schemas)==6
    length_counts=dict(same_size=0,short_source=0,long_source=0,missing_source=0)
    prefix_counts=dict(pre_marker=0,marker_matches_but_incomplete_destination=0,complete_destination=0)
    publication_counts=dict(valid_new_selected=0,invalid_published_candidate_rejected=0,prior_retained_for_recovery_only=0,automatic_actuation_permitted=0)
    pairs=0
    for src,old in schemas.items():
        for dst,new in schemas.items():
            if src==dst:
                continue
            pairs+=1
            for key,n in new.items():
                # Synthetic bytes, not a stored value or vendor structure.
                target=bytearray([0xA5])*n
                old_n=old.get(key)
                if old_n is None:
                    length_counts["missing_source"]+=1
                    assert target==bytes([0xA5])*n
                elif old_n>n:
                    length_counts["long_source"]+=1
                    assert target==bytes([0xA5])*n
                else:
                    target[:old_n]=bytes([0x5A])*old_n
                    if old_n<n:
                        length_counts["short_source"]+=1
                        assert target[old_n:]==bytes([0xA5])*(n-old_n)
                    else:
                        length_counts["same_size"]+=1
                    assert target[:old_n]==bytes([0x5A])*old_n
                # No semantic converter has been validated for any pair.
            order=["sign"]+[k for k in new if k!="sign"]
            for cut in range(len(order)+1):
                durable={k:src for k in old}
                for key in order[:cut]:
                    durable[key]=dst
                marker_matches=durable.get("sign")==dst
                complete=all(durable.get(k)==dst for k in new)
                assert complete==(cut==len(order))
                if not marker_matches:
                    prefix_counts["pre_marker"]+=1
                    assert cut==0
                elif complete:
                    prefix_counts["complete_destination"]+=1
                else:
                    prefix_counts["marker_matches_but_incomplete_destination"]+=1
                    assert 0<cut<len(order)
                # Independent staged candidate, separate from old recovery state.
                staged={k:dst for k in order[:cut]}
                for published in (False,True):
                    valid=set(staged)==set(new) and all(v==dst for v in staged.values())
                    selected="new" if published and valid else "rejected" if published else "old-recovery-only"
                    assert (selected=="new")== (published and cut==len(order))
                    if selected=="new":
                        publication_counts["valid_new_selected"]+=1
                    elif selected=="rejected":
                        publication_counts["invalid_published_candidate_rejected"]+=1
                    else:
                        publication_counts["prior_retained_for_recovery_only"]+=1
                    # This model contains no fresh sensor or user re-arm evidence.
                    fresh_sensor=False
                    explicit_rearm=False
                    actuation=(selected=="new" and fresh_sensor and explicit_rearm)
                    assert not actuation
                    publication_counts["automatic_actuation_permitted"]+=int(actuation)
    l,p,u=e["length_model"],e["prefix_model"],e["independent_publication_model"]
    assert pairs==l["ordered_distinct_version_pairs"]==30
    assert length_counts=={k:l[k] for k in length_counts}
    assert sum(length_counts.values())==l["destination_key_cases"]==255
    assert prefix_counts=={k:p[k] for k in prefix_counts}
    assert sum(prefix_counts.values())==p["cases"]==285
    assert publication_counts=={k:u[k] for k in publication_counts}
    assert sum(publication_counts.values())==u["cases"]==570
    a=e["entry_estimate"]
    entries=[sum(2+(n+31)//32 for n in schemas[v].values()) for v in a["versions"]]
    assert entries==a["entries"] and [n*32 for n in entries]==a["bytes"]
    print("PASS 255/255 synthetic directional length cases")
    print("PASS 285/285 abstract migration prefix cases")
    print("PASS 570/570 abstract publication gate cases")
    print("PASS 6/6 nominal NVS entry arithmetic groups")
if __name__=="__main__":
    main()
