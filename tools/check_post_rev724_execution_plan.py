#!/usr/bin/env python3
"""Validate the post-Rev724 planning overlay, never certify product execution."""
import argparse
import copy
import hashlib
import json
import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PLAN = "spec/POST-REV724-EXECUTION-PLAN.json"
ROAD = "spec/PRODUCT-FIRMWARE-ROADMAP.json"
REVIEW = "spec/review/POST-REV724-EXECUTION-PLAN-REVIEW.json"
BASE = "4ee05e43d983c202032c5af4dc7bb3a1f6ad4227"
TREE = "516ae6f28d6841f149bb02afb6ff7d574edd05e1"
SOURCE = "2ddaf1e47bf49770b60e4da6041013fc611ddf94"
FALSE_FLAGS = {
    "physical_operation_authorized", "external_operation_authorized",
    "product_build_admitted", "product_acceptance", "independent_acceptance",
    "write_authorized", "release_authorized", "usb_flasher_in_scope",
    "firmware_revision_started", "routine_separate_owner_approval_required_for_in_scope_software",
}
COUNTS = {"tasks":342,"requirements":89,"modules":33,"features":18,
          "decisions":17,"safety":14,"ports":62,"workflow":24,
          "journeys":11,"optimization":8,"acceptance_domains":25}

def read(path):
    return json.loads((ROOT / path).read_text(encoding="utf-8"))
def hash_bytes(b):
    return hashlib.sha256(b).hexdigest()
def sha(path):
    return hash_bytes((ROOT / path).read_bytes())
def git(*args):
    return subprocess.check_output(["git","-C",str(ROOT),*args])
def unique(rows,key="id"):
    return {r[key]:r for r in rows}
def ancestors(dag, node, visiting=frozenset()):
    if node in visiting:
        raise ValueError("dependency cycle at "+node)
    result=set()
    for d in dag[node]["depends_on"]:
        result.add(d)
        result.update(ancestors(dag,d,visiting|{node}))
    return result

def validate(p, road, cross, stage=3):
    errors=[]
    def need(test,msg):
        if not test: errors.append(msg)
    try:
        b=p["baseline"]; a=p["authority"]; n=p["next"]
        need(p["schema_version"]==1 and p["plan_id"]=="THM-POST-REV724-EXECUTION-PLAN-01","plan identity")
        need(p["status"]=="PLANNED_NOT_STARTED_PAUSED_BY_OWNER","plan promoted")
        need(all(a.get(k) is False for k in FALSE_FLAGS),"authority bypass or routine approval restored")
        need(a["classification"]=="TECHNICAL_SELF_REVIEW_NOT_INDEPENDENT","false independent review")
        need(b["main_commit"]==BASE and b["main_tree"]==TREE and b["verified_revision"]==724 and b["verified_source"]==SOURCE,"baseline identity drift")
        need(b["original_plan"]==ROAD and b["original_plan_sha256"]==sha(ROAD) and b["original_counts"]==road["counts"],"immutable plan or counts drift")
        need(b["original_task_acceptance"]==0 and b["selected_link_only"]["runtime_executed"] is False,"fabricated task/target acceptance")
        need(n["status"]=="PAUSED_BY_OWNER" and n["no_automatic_revision"] is True and n["next_executable_planning_step"]=="S01","owner pause bypass")
        need(p["gate_register"]==road["gates"] and len(p["gate_register"])==13,"original gate drift/closure")
        steps=p["steps"]; d=unique(steps); packets=unique(road["work_packets"])
        need(len(d)==len(steps),"duplicate step ID")
        need({k for s in steps for k in [s["packet"]]+s["related_packets"]}==set(packets),"packet coverage")
        actual={}
        for x in steps:
            i=x["id"]; mode=x["mode"]; dep=x["depends_on"]; acc=x["acceptance"]
            need(x["status"]=="PLANNED_NOT_STARTED","fabricated completion "+i)
            need(mode in ("SOFTWARE","QUALIFIED","EXCLUDED"),"unknown lane "+i)
            need(bool(x["title"].strip()) and bool(x["work"].strip()) and len(acc["checks"])>=2 and all(isinstance(v,str) and len(v.strip())>=18 for v in acc["checks"]) and len(acc["evidence"].strip())>=12 and len(acc["stop_if"].strip())>=12,"missing actionable acceptance "+i)
            need(len(set(dep))==len(dep) and set(dep)<=set(d) and i not in dep,"invalid dependency "+i)
            need(x["packet"] in packets,"unknown packet "+i)
            if mode=="SOFTWARE":
                need(not x["required_gates"] and all(v in d and d[v]["mode"]=="SOFTWARE" for v in dep),"safe preparation blocked by qualified gate "+i)
            elif mode=="QUALIFIED":
                need(x["packet"] not in actual,"duplicate qualified checkpoint "+i)
                actual[x["packet"]]=i
                need(x["required_gates"]==packets[x["packet"]]["required_authorization_gates"],"qualified gate bypass "+i)
            else:
                need(i=="X01" and x["packet"]=="PF-17" and not x["required_gates"],"USB task executable "+i)
        for i in d:
            try:ancestors(d,i)
            except (KeyError,ValueError) as ex: errors.append(str(ex))
        need(set(actual)=={f"PF-{i:02d}" for i in range(8,16)},"qualified PF coverage")
        for packet,i in actual.items():
            if i not in d: continue
            try:
                a_set=ancestors(d,i)
                need({actual[q] for q in packets[packet]["depends_on"] if q in actual}<=a_set,"qualified dependency bypass "+i)
            except (KeyError,ValueError):pass
        need(d["Q06"]["required_gates"]==["G-PHYSICAL","G-INDEPENDENT","G-ACCEPTANCE-EXECUTION"] and "G-PRODUCT-ACCEPTANCE" in d["Q07"]["required_gates"] and "G-RELEASE" in d["Q08"]["required_gates"],"circular acceptance or release bypass")
        need(not any("G-WRITE" in s["required_gates"] for s in steps),"operation gate scheduled")
        tr=p["trace_register"]
        need(set(tr)==set(COUNTS),"trace register families")
        originals={"tasks":road["tasks"],"requirements":road["requirements"],"modules":road["modules"],"features":road["features"],"decisions":road["decisions"],"safety":road["safety_requirements"],"ports":road["port_trace"],"workflow":road["workflow_trace"],"journeys":road["user_journeys"],"optimization":cross["optimization"],"acceptance_domains":cross["acceptance"]}
        for name,count in COUNTS.items():
            key="record" if name=="ports" else "id"
            need(len(tr[name])==len(unique(tr[name],key))==count and set(unique(tr[name],key))==set(unique(originals[name],key)),name+" missing/duplicate IDs")
        def same_fields(row,src,fields,kind):
            need(all(row.get(k)==src.get(k) for k in fields),kind+" original evidence drift "+str(row.get("id",row.get("record"))))
        for row in tr["tasks"]:
            src=unique(road["tasks"]).get(row["id"],{})
            same_fields(row,src,("title","original_stage","original_execution_class","original_scope","requirement_candidates","safety_candidates","module_candidates","primary_packet","original_verification_id","original_acceptance_evidence","task_specific_completion","disposition","final_product_evidence_packet","product_gate_ids","separate_operation_gate_ids","acceptance_boundary"),"task")
            final=row["final_product_evidence_packet"]; dest="X01" if final=="PF-17" else "S21" if final=="PF-16" else actual.get(final)
            need(row["final_evidence_step"]==dest and dest in d,"task final evidence bypass "+row["id"])
            need(row["status"]==("OWNER_EXCLUDED_NOT_PASS" if final=="PF-17" else "NOT_ACCEPTED"),"false task acceptance "+row["id"])
            need(all(v in d and d[v]["mode"] in ("SOFTWARE","EXCLUDED") and (d[v]["mode"]!="EXCLUDED" or final=="PF-17") for v in row["preparation_steps"]),"invalid task prep route "+row["id"])
        for row in tr["requirements"]:
            src=unique(road["requirements"]).get(row["id"],{})
            same_fields(row,src,("title","original_acceptance","original_evidence","original_ac","original_decisions","related_task_candidates","mapped_module_candidates","primary_packet","remaining_requirement_evidence"),"requirement")
            need(row["status"]=="NOT_ACCEPTED" and row["preparation_step"] in d,"false requirement acceptance/route "+row["id"])
            if stage==3:
                packet=row["primary_packet"]; dest=actual.get(packet,"S21" if packet=="PF-16" else "Q06")
                need(row["final_product_evidence_step"]==dest,"requirement final evidence bypass "+row["id"])
        for row in tr["modules"]:
            same_fields(row,unique(road["modules"]).get(row["id"],{}),("role","primary_packet"),"module")
            need(row["actual_admitted"] is False and row["evidence_step"]=="S16","module falsely admitted "+row["id"])
        for row in tr["features"]:
            same_fields(row,unique(road["features"]).get(row["id"],{}),("primary_packet","condition","original_disposition","proposed_disposition"),"feature")
            need(row["actual_selected"] is None and row["actual_admitted"] is False,"feature silently selected "+row["id"])
            need(row["disposition_step"]==("S21" if row["primary_packet"]=="PF-16" else "S02"),"feature route "+row["id"])
        for row in tr["decisions"]:
            same_fields(row,unique(road["decisions"]).get(row["id"],{}),("question","original_closure","primary_packet"),"decision")
            need(row["status"]=="OPEN" and row["preparation_step"]=="S03" and row["independent_step"]=="Q01","decision falsely closed or route "+row["id"])
        for row in tr["safety"]:
            same_fields(row,unique(road["safety_requirements"]).get(row["id"],{}),("requirement",),"safety")
            need(row["status"]=="OPEN_QUALIFIED_INDEPENDENT_EVIDENCE_REQUIRED" and row["actual_acceptance"] is False and row["qualified_step"]=="Q04","safety promoted/route "+row["id"])
        for row in tr["ports"]:
            same_fields(row,unique(road["port_trace"],"record").get(row["record"],{}),("id","provider","consumers","profiles","original_verification"),"port")
            need(row["product_admitted"] is False and row["evidence_step"]=="S16","port promoted/route "+str(row["record"]))
        for row in tr["workflow"]:
            same_fields(row,unique(road["workflow_trace"]).get(row["id"],{}),("title","original_tasks"),"workflow")
            need(row["evidence_step"]=="S17","workflow trace route "+row["id"])
        for row in tr["journeys"]:
            src=unique(road["user_journeys"]).get(row["id"],{})
            same_fields(row,src,("title","required_packets","product_evidence_boundary"),"journey")
            need(row["original_criteria"]==src.get("positive_and_negative_criteria") and row["final_evidence_packet"]==src.get("final_product_evidence_packet") and row["final_evidence_step"]==actual.get(row["final_evidence_packet"]) and row["fixture_step"]=="S17" and row["status"]=="NOT_ACCEPTED","journey evidence/criteria drift "+row["id"])
        for row in tr["optimization"]:
            same_fields(row,unique(cross["optimization"]).get(row["id"],{}),("obligation","status"),"optimization")
            need(row["status"]=="OPEN" and row["preparation_step"]=="S18" and row["qualified_step"]=="Q06","optimization falsely completed "+row["id"])
        for row in tr["acceptance_domains"]:
            need(row["original"]==unique(cross["acceptance"]).get(row["id"]) and row["status"]=="NOT_ACCEPTED" and row["qualified_step"]=="Q06","acceptance domain drift "+row["id"])
        if stage>=2:
            need({"S22","S23"}<=set(d) and "S22" in d["Q01"]["depends_on"] and "S23" in d["Q05"]["depends_on"],"gate intake/readiness checkpoint missing")
            need(set(p["execution_rules"])>={"entry","software_lane","qualified_lane","acceptance_exit","evidence_invalidation","failure_route"},"execution rules incomplete")
        if stage==3:
            need(len(d)==33 and sum(x["mode"]=="SOFTWARE" for x in steps)==24 and sum(x["mode"]=="QUALIFIED" for x in steps)==8 and sum(x["mode"]=="EXCLUDED" for x in steps)==1,"step lane counts")
            order={x["id"]:i for i,x in enumerate(steps)}
            need(all(order[i]>order.get(j,10**6) for i,x in d.items() for j in x["depends_on"]),"not topological order")
            try:
                need({"S01","S02","S03","S04","S05","S24"}<=ancestors(d,"S06"),"first real revision prerequisites")
                need({x["id"] for x in steps if x["mode"]=="SOFTWARE" and x["id"]!="S23"}<=ancestors(d,"S23"),"software readiness gap")
            except (KeyError,ValueError):pass
            need("S06 / Rev725" in n["first_proposed_real_revision_after_explicit_resume"],"next revision route")
            e=p["execution_rules"]
            need(len(e["promotion_protocol"])==6 and len(set(e["work_item_receipt_fields"]))==len(e["work_item_receipt_fields"])>=18 and bool(e["resume_policy"]),"promotion/receipt/stop incomplete")
            need(p["review_policy"]["completed_review_cycles"]==3 and p["review_policy"]["classification"]=="TECHNICAL_SELF_REVIEW_NOT_INDEPENDENT" and p["review_policy"]["plan_only"] is True,"review cycle/classification")
    except (KeyError,TypeError,ValueError,AttributeError) as ex:
        errors.append("malformed plan: "+str(ex))
    return errors

def verify_baseline(p):
    b=p["baseline"]; errors=[]
    if git("rev-parse",BASE+"^{tree}").decode().strip()!=TREE:errors.append("baseline Git tree mismatch")
    if hash_bytes(git("show",BASE+":"+ROAD))!=b["original_plan_sha256"]:errors.append("baseline original plan hash")
    rp=b["verified_receipt"]; raw=git("show",BASE+":"+rp); receipt=json.loads(raw)
    if hash_bytes(raw)!=b["verified_receipt_sha256"] or receipt["tested_commit"]!=SOURCE or receipt["tested_tree"]!=b["verified_tree"] or receipt["status"]!="VERIFIED_SCOPED":errors.append("Rev724 receipt anchor mismatch")
    if receipt["target"]["runtime_executed"] is not False or receipt["target"]["selected_runtime"]["image_bytes"]!=b["selected_link_only"]["image_bytes"] or receipt["target"]["selected_runtime"]["generated_partition_fit"]["remaining_app_bytes"]!=b["selected_link_only"]["remaining_app_bytes"] or receipt["target"]["asset"]["raw_bytes"]!=b["selected_link_only"]["raw_asset_bytes"] or receipt["target"]["asset"]["gzip_bytes"]!=b["selected_link_only"]["gzip_asset_bytes"]:errors.append("Rev724 selected link anchor mismatch")
    return errors

def verify_human(p,text):
    """Human plan must carry the machine plan's full ordered acceptance sections."""
    errors=[]
    headings=list(re.finditer(r"^### ((?:S|Q|X)\d{2}) — (.+)$",text,re.M))
    if [m.group(1) for m in headings]!=[x["id"] for x in p["steps"]]:
        errors.append("human plan step order/coverage")
        return errors
    for i,(m,x) in enumerate(zip(headings,p["steps"])):
        block=text[m.start():headings[i+1].start() if i+1<len(headings) else text.index("## 4. Complete individual acceptance trace",m.end())]
        mandatory=[x["work"],"**Prerequisites:** "+(", ".join(x["depends_on"]) or "None (live baseline)."),"**Gate evidence required:** "+(", ".join(x["required_gates"]) if x["required_gates"] else "None for this in-scope software or trace preparation; no operation authority."),"**Required evidence:** "+x["acceptance"]["evidence"]+".","**Stop / correct if:** "+x["acceptance"]["stop_if"]]+["- "+c for c in x["acceptance"]["checks"]]
        if m.group(2)!=x["title"] or any(v not in block for v in mandatory):
            errors.append("human plan acceptance drift "+x["id"])
    return errors

def verify_live(p):
    m=read("CURRENT-PROJECT.json"); e=m["active_software_first"]["current_execution"]; r=read(REVIEW); pin=e["post_rev724_execution_plan"]; errors=[]
    if pin["path"]!=PLAN or pin["plan_sha256"]!=sha(PLAN) or pin["review_receipt"]!=REVIEW or pin["review_classification"]!="TECHNICAL_SELF_REVIEW_NOT_INDEPENDENT":errors.append("live plan pointer/hash")
    if pin["review_cycles"]!=3 or pin["step_count"]!=33 or pin["baseline_revision"]!=724 or pin["firmware_revision_started"] is not False:errors.append("live plan identity")
    if r["plan_sha256"]!=sha(PLAN) or r["baseline_main_commit"]!=BASE or r["classification"]!="TECHNICAL_SELF_REVIEW_NOT_INDEPENDENT" or r["product_acceptance"] is not False or r["firmware_revision_started"] is not False:errors.append("review receipt identity/scope")
    human=pin["human_plan"]
    if r["human_plan"]!=human or r["human_plan_sha256"]!=sha(human):errors.append("human plan hash")
    errors+=verify_human(p,(ROOT/human).read_text(encoding="utf-8"))
    final=r["final_validation"]
    if not final["passed"] or len(final["negative_cases"])!=26 or any(x["rejected"] is not True for x in final["negative_cases"]) or final["trace_counts"]!=COUNTS or final["steps"]!=33:errors.append("review validation results")
    rounds=r["rounds"]
    if len(rounds)!=3 or [x["round"] for x in rounds]!=[1,2,3] or rounds[-1]["output_sha256"]!=sha(PLAN) or any(rounds[i]["output_sha256"]!=rounds[i+1]["input_sha256"] for i in range(2)) or any(not x["findings"] or not x["corrective_changes"] or x["validation"]["passed"] is not True for x in rounds):errors.append("three-round evidence chain")
    if e["latest_verified_revision"]==724 and e["candidate_revision"]==724:
        if e["latest_verified_commit"]!=SOURCE or e["owner_pause_after_rev724"]["status"]!="PAUSED_BY_OWNER" or e["owner_pf08_pf15_software_authority"]["software_and_preparation_authorized"] is not True:errors.append("Rev724 pause/authority changed")
    return errors

def negative_cases(p,road,cross):
    def step(p,i):return next(x for x in p["steps"] if x["id"]==i)
    cases=[
     ("missing original task",lambda x:x["trace_register"]["tasks"].pop()),
     ("duplicate port record",lambda x:x["trace_register"]["ports"].append(copy.deepcopy(x["trace_register"]["ports"][0]))),
     ("task objective weakened",lambda x:x["trace_register"]["tasks"][0].update(task_specific_completion="PASS")),
     ("wrong task final evidence",lambda x:x["trace_register"]["tasks"][0].update(final_evidence_step="S01")),
     ("invented product acceptance",lambda x:x["trace_register"]["requirements"][0].update(status="PASS")),
     ("false independent approval",lambda x:x["authority"].update(independent_acceptance=True)),
     ("physical authorization",lambda x:x["authority"].update(physical_operation_authorized=True)),
     ("routine software approval reimposed",lambda x:x["authority"].update(routine_separate_owner_approval_required_for_in_scope_software=True)),
     ("lost acceptance criterion",lambda x:step(x,"S06")["acceptance"].update(checks=[])),
     ("known safe step blocked by gate",lambda x:step(x,"S06")["required_gates"].append("G-PHYSICAL")),
     ("safe step depends on qualified",lambda x:step(x,"S06")["depends_on"].append("Q04")),
     ("qualified gate removed",lambda x:step(x,"Q03")["required_gates"].remove("G-INDEPENDENT")),
     ("qualified prerequisite skipped",lambda x:step(x,"Q03").update(depends_on=["S06"])),
     ("circular acceptance entry",lambda x:step(x,"Q06")["required_gates"].append("G-PRODUCT-ACCEPTANCE")),
     ("dependency cycle",lambda x:step(x,"S01")["depends_on"].append("S06")),
     ("USB exclusion promoted",lambda x:step(x,"X01").update(mode="SOFTWARE")),
     ("conditional selected silently",lambda x:x["trace_register"]["features"][-1].update(actual_selected=True)),
     ("invented optimization PASS",lambda x:x["trace_register"]["optimization"][0].update(status="COMPLETE")),
     ("automatic next revision",lambda x:x["next"].update(no_automatic_revision=False)),
     ("first revision skips preparation",lambda x:step(x,"S06")["depends_on"].remove("S24")),
     ("fake completed work item",lambda x:step(x,"S06").update(status="VERIFIED_SCOPED")),
     ("write gate scheduled",lambda x:step(x,"Q07")["required_gates"].append("G-WRITE")),
     ("release predecessor bypass",lambda x:step(x,"Q08").update(depends_on=["S01"])),
     ("original gate falsely closed",lambda x:x["gate_register"][0].update(status="CLOSED")),
     ("missing safety row",lambda x:x["trace_register"]["safety"].pop()),
     ("incomplete real revision receipt",lambda x:x["execution_rules"].update(work_item_receipt_fields=["step_id"])),
    ]
    rows=[]
    for name,mutate in cases:
        q=copy.deepcopy(p);mutate(q);err=validate(q,road,cross)
        rows.append({"name":name,"rejected":bool(err),"first_error":err[0] if err else None})
    return rows

def main():
    pa=argparse.ArgumentParser();pa.add_argument("--negative",action="store_true");pa.add_argument("--draft",type=Path);pa.add_argument("--stage",type=int,choices=(1,2,3),default=3);pa.add_argument("--skip-live",action="store_true"); args=pa.parse_args()
    p=json.loads(args.draft.read_text()) if args.draft else read(PLAN);road=read(ROAD);cross=read("spec/MODULAR-RESEARCH-CROSSWALK.json")
    errors=validate(p,road,cross,args.stage)+verify_baseline(p)
    if not args.draft and not args.skip_live:errors+=verify_live(p)
    negatives=negative_cases(p,road,cross) if args.negative else []
    if any(not r["rejected"] for r in negatives):errors.append("undetected negative mutation")
    result={"passed":not errors,"stage":args.stage,"errors":errors,"steps":len(p["steps"]),"trace_counts":{k:len(v) for k,v in p["trace_register"].items()},"negative_cases":negatives,"classification":"TECHNICAL_SELF_REVIEW_NOT_INDEPENDENT","scope":"Planning validation only; no firmware execution or acceptance."}
    print("THERMION_POST_REV724_PLAN "+json.dumps(result,ensure_ascii=False))
    raise SystemExit(bool(errors))
if __name__=="__main__":main()
