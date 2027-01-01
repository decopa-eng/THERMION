#!/usr/bin/env python3
"""Read-only plan guard: immutable baseline, three distinct technical reviews.
No development, device, network, acceptance or release operation is executed.
"""
import argparse
import copy
import hashlib
import json
from pathlib import Path
import subprocess
import sys

ROOT=Path(__file__).resolve().parents[1]
PLAN=ROOT/'spec/PRODUCT-FIRMWARE-ROADMAP.json'
SAFE='SOFTWARE_ONLY_NO_DEVICE_OR_EXTERNAL_OPERATION'
SPECIAL='SEPARATELY_QUALIFIED_SPECIALIST_AND_OWNER_GATE'
INDEP='SEPARATE_INDEPENDENT_REVIEW_AND_OWNER_GATE'
EXCLUDED='EXCLUDED_BY_OWNER'
GATE_FLAGS=('physical_operation_authorized','external_operation_authorized','write_authorized','ota_admitted','product_build_authorized','product_acceptance','independent_acceptance','release_authorized','usb_flasher_in_scope','firmware_revision_started')
EXPECTED_COUNTS={'original_requirements':89,'original_tasks':342,'original_modules':33,'original_features':18,'original_safety_requirements':14,'original_decisions':17,'original_ports':62,'original_workflow_phases':24,'original_product_tasks_accepted':0,'independent_dispositions_pending':249,'physical_p0_open':5,'optimization_completed':8,'optimization_total':16,'scoped_offline_completed':25,'scoped_offline_total':25}

def digest(data):return hashlib.sha256(data).hexdigest()
def git(*args):return subprocess.check_output(['git','-C',str(ROOT),*args],stderr=subprocess.PIPE)
def require(ok,msg,errors):
    if not ok:errors.append(msg)
def by_id(rows):return {r['id']:r for r in rows}

def inputs(p):
    b=p['baseline']; commit=b['main_commit']
    # Exact baseline may differ from current checkout after implementation.
    # Full history in plan CI permits verifying the pinned immutable source.
    raw={name:git('show',f'{commit}:{name}') for name in b['source_pins']}
    for name in b['compiled_source_sha256']:raw[name]=git('show',f'{commit}:{name}')
    return raw

def coverage(p,raw):
    e=[];b=p['baseline'];auth=p['authority']
    req=lambda ok,msg:require(ok,msg,e)
    req(p['counts']==EXPECTED_COUNTS,'original counts changed')
    req(p['status']=='PLANNED_OWNER_DIRECTED_NOT_PRODUCT_ADMISSION','plan promoted')
    req(all(auth.get(k) is False for k in GATE_FLAGS),'unauthorized authority or firmware revision')
    req(auth['review_classification']=='TECHNICAL_SELF_REVIEW_NOT_INDEPENDENT','false independent review')
    req(all(digest(raw[n])==h for n,h in b['source_pins'].items()),'source pin mismatch')
    req(git('rev-parse',b['main_commit']+'^{tree}').decode().strip()==b['main_tree'],'baseline tree mismatch')
    S=json.loads(raw['spec/neutral/BEHAVIORAL-SPECIFICATION.json']);V=json.loads(raw['spec/neutral/VERIFICATION-PLAN.json']);G=json.loads(raw['spec/MODULE-GRAPH.json']);P=json.loads(raw['spec/MODULE-PORTS.json']);W=json.loads(raw['DEVELOPMENT-WORKFLOW.json'])
    rc=json.loads(raw[b['verified_receipt']]);t=rc['target']['selected_runtime']
    expected_comp={'firmware/'+k:v for k,v in t['first_party'].items()}
    req(b['verified_revision']==rc['revision']==715 and b['verified_source']==rc['tested_commit'] and b['receipt_sha256']==digest(raw[b['verified_receipt']]),'receipt identity mismatch')
    req(b['profile']=='non_actuating_unconfigured' and b['actual_target_executed'] is False and t['runtime_executed'] is False,'target runtime falsely promoted')
    req(b['compiled_source_sha256']==expected_comp and b['selected_compiled_first_party_units']==len(expected_comp)==93 and all(digest(raw[n])==h for n,h in expected_comp.items()),'exact 93 compiled source evidence mismatch')
    req(b['selected_image_bytes']==t['image_bytes'] and b['remaining_slot_bytes']==t['generated_partition_fit']['remaining_app_bytes'],'selected image/slot mismatch')
    req(b['asset_raw_bytes']==rc['target']['asset']['raw_bytes'] and b['asset_gzip_bytes']==rc['target']['asset']['gzip_bytes'] and digest(raw['firmware/web_ui/assets/index.html'])==rc['target']['asset']['raw_sha256'],'actual asset identity mismatch')
    req(b['logo_bytes']==len(raw['assets/branding/thermion-logo.webp']) and digest(raw['assets/branding/thermion-logo.webp'])==json.loads(raw['assets/branding/source-identity.json'])['sha256'],'logo source identity mismatch')
    req(b['selected_bridge_registered'] is False and b['selected_status_probe_registered'] is False,'selected listener/probe falsely promoted')
    for key,rows,num in [('requirements',S['requirements'],89),('tasks',V['tasks'],342),('modules',G['modules'],33),('features',S['features'],18),('decisions',S['decisions'],17),('safety_requirements',S['safety_requirements'],14),('workflow_trace',W['phases'],24)]:
        got=p[key];req(len(got)==len(by_id(got))==num and set(by_id(got))==set(by_id(rows)),key+' IDs missing/duplicate')
    tasks=by_id(p['tasks']);requirements=by_id(p['requirements']);mods=by_id(p['modules'])
    for x in V['tasks']:
        y=tasks.get(x['id'],{})
        req(all(y.get(k)==x[v] for k,v in [('title','title'),('original_stage','stage'),('original_execution_class','execution_class'),('original_scope','scope'),('original_verification_id','test_objective'),('original_acceptance_evidence','evidence_objective'),('requirement_candidates','requirement_candidates'),('safety_candidates','safety_candidates'),('module_candidates','modules')]),'original task drift '+x['id'])
        req(y.get('product_acceptance')=='NOT_ACCEPTED','task falsely accepted '+x['id'])
    for x in S['requirements']:
        y=requirements.get(x['id'],{})
        req(all(y.get(k)==x[v] for k,v in [('title','title'),('original_acceptance','acceptance'),('original_evidence','evidence'),('original_decisions','decisions'),('original_ac','ac')]),'original requirement drift '+x['id'])
        req(y.get('related_task_candidates')==[t['id'] for t in p['tasks'] if x['id'] in t['requirement_candidates']],'reverse task trace mismatch '+x['id'])
        req(y.get('mapped_module_candidates')==[m['id'] for m in p['modules'] if x['id'] in m['requirement_candidates']],'reverse module trace mismatch '+x['id'])
        req(y.get('product_acceptance')=='NOT_ACCEPTED','requirement falsely accepted '+x['id'])
    baseline_paths=set(git('ls-tree','-r','--name-only',b['main_commit']).decode().splitlines())
    for x in V['module_contracts']:
        y=mods.get(x['id'],{});req(y.get('requirement_candidates')==x['requirement_candidates'],'module requirements drift '+x['id'])
        req(y.get('existing_product_admitted') is False and y.get('actual_device_verified') is False,'module promoted '+x['id'])
        req(set(y.get('compiled_source_paths',[]))<=set(y.get('source_files',[]))<=baseline_paths,'module source paths invalid '+x['id'])
    req({s for y in p['modules'] for s in y['compiled_source_paths']}==set(expected_comp),'unmapped or fabricated compiled source')
    for x in S['features']:
        y=by_id(p['features']).get(x['id'],{});req(y.get('original_disposition')==x['disposition'] and y.get('condition')==x['condition'] and y.get('capability')==x['capability'] and y.get('actual_product_selected') is None and y.get('actual_product_admitted') is False,'feature drift/promotion '+x['id'])
    for x in S['decisions']:
        y=by_id(p['decisions']).get(x['id'],{});req(y.get('question')==x['question'] and y.get('original_closure')==x['closure'] and y.get('original_status')==x['status'] and y.get('actual_status')=='OPEN' and y.get('actual_closure_evidence') is None,'decision drift/promotion '+x['id'])
    for x in S['safety_requirements']:
        y=by_id(p['safety_requirements']).get(x['id'],{});req(y.get('requirement')==x['requirement'] and y.get('actual_acceptance') is False,'safety drift/promotion '+x['id'])
    # Five logical port labels repeat across different profiles/providers.
    # Use the original 62 stable verification record numbers, not labels.
    ports={x.get('record'):x for x in p['port_trace']}
    req(len(p['port_trace'])==len(ports)==62 and set(ports)=={x['record'] for x in V['port_contracts']},'port record missing/duplicate')
    for x,vp in zip(P['bindings'],V['port_contracts']):
        y=ports.get(vp['record'],{})
        req(all(y.get(k)==x[k] for k in ('id','provider','consumers','profiles','kind','contract')) and y.get('original_verification')==vp['verification'] and y.get('original_status')==vp['status'] and y.get('product_admitted') is False,'port contract/evidence drift '+str(vp['record']))
    for x in W['phases']:
        y=by_id(p['workflow_trace']).get(x['id'],{});req(y.get('original_tasks')==x['tasks'] and y.get('title')==x['title'],'workflow trace drift '+x['id'])
    return e

def dependencies(p):
    e=[];req=lambda ok,msg:require(ok,msg,e);pack=by_id(p['work_packets']);gates=by_id(p['gates'])
    req(len(pack)==len(p['work_packets'])==18 and set(pack)=={f'PF-{i:02d}' for i in range(18)},'work packet IDs invalid')
    req(len(gates)==len(p['gates']) and all(x['status']=='OPEN_NOT_AUTHORIZED' for x in gates.values()),'gate closed or duplicate')
    req({f'G-P0-0{i}' for i in range(1,6)}<=set(gates),'P0 missing')
    def ancestors(i,vis=None):
        vis=set() if vis is None else vis
        if i in vis:raise ValueError('cycle at '+i)
        result=set()
        for j in pack[i]['depends_on']:
            result.add(j);result|=ancestors(j,vis|{i})
        return result
    for i,x in pack.items():
        req(x['status']=='PLANNED_NOT_STARTED' and x['lane'] in (SAFE,SPECIAL,INDEP,EXCLUDED),'invalid lane/start '+i)
        req(len(x['acceptance'])>=1 and bool(x['deliverables']) and bool(x['prohibited_claim_or_operation']),'missing packet deliverable/acceptance '+i)
        req(set(x['depends_on'])<=set(pack) and len(set(x['depends_on']))==len(x['depends_on']),'invalid dependency '+i)
        req(set(x['required_authorization_gates'])<=set(gates),'unknown gate '+i)
        if x['lane']==SAFE:
            req(not x['required_authorization_gates'],'safe packet gated '+i)
            try:req(all(pack[a]['lane']==SAFE for a in ancestors(i)),'safe work blocked by physical/review dependency '+i)
            except (ValueError,KeyError) as ex:e.append(str(ex))
        if x['lane']==SPECIAL:req('G-INDEPENDENT' in x['required_authorization_gates'],'specialist review missing '+i)
        if x['lane']==INDEP:req('G-INDEPENDENT' in x['required_authorization_gates'],'independent gate missing '+i)
        try:ancestors(i)
        except (ValueError,KeyError) as ex:e.append(str(ex))
    # Review actual functional prerequisites rather than order labels alone.
    if set(pack)=={f'PF-{i:02d}' for i in range(18)}:
        req('PF-09' in ancestors('PF-08'),'actual external/radio qualification missing board context')
        req('PF-15' in ancestors('PF-08') and 'PF-15' in ancestors('PF-09'),'independent applicability and provider decision route missing')
        req({'PF-08','PF-09','PF-10','PF-15'}<=ancestors('PF-11'),'actual product composition bypasses qualification')
        req({'G-PRODUCT-BUILD','G-PHYSICAL','G-INDEPENDENT',*[f'G-P0-0{i}' for i in range(1,6)]}<=set(pack['PF-11']['required_authorization_gates']),'product composition bypasses authorization')
        req('G-PRODUCT-ACCEPTANCE' not in pack['PF-12']['required_authorization_gates'] and 'G-ACCEPTANCE-EXECUTION' in pack['PF-12']['required_authorization_gates'] and 'G-PRODUCT-ACCEPTANCE' in pack['PF-12'].get('exit_gate_evidence',[]),'acceptance prerequisite circular/missing explicit exit')
        req('G-RELEASE' not in pack['PF-13']['required_authorization_gates'] and 'G-RELEASE' in pack['PF-14']['required_authorization_gates'],'quarantine freeze/release gate confused')
        req('G-PRODUCT-ACCEPTANCE' in pack['PF-14']['required_authorization_gates'],'release bypasses actual acceptance')
        req(pack['PF-17']['lane']==EXCLUDED,'USB Flasher admitted')
    for key in ('requirements','tasks','modules','features','decisions','safety_requirements'):
        req(all(x['primary_packet'] in pack for x in p[key]),'unrouted '+key)
    for x in p['tasks']:
        if x['id'].startswith('THM-WP-USB-') or x['id']=='THM-WP-REL-08':req(x['primary_packet']=='PF-17' and x['disposition']=='OWNER_EXCLUDED','excluded USB task admitted '+x['id'])
        if x['original_execution_class']=='QUALIFIED_EVIDENCE_ONLY':req(pack[x['primary_packet']]['lane']==SPECIAL,'qualified evidence task misrouted '+x['id'])
    req(p['next_action']['first_implementation_revision']==716 and p['next_action']['packet']=='PF-01' and p['next_action']['no_auto_start'] is True,'next action bypasses owner pause')
    return e

def journeys(p):
    e=[];req=lambda ok,msg:require(ok,msg,e);pack=by_id(p['work_packets']);js=by_id(p['user_journeys']);tasks=by_id(p['tasks'])
    req(len(js)==len(p['user_journeys'])==11 and set(js)=={f'UJ-{i:02d}' for i in range(1,12)},'missing user journey')
    def ancestors(i):
        result=set(pack[i]['depends_on'])
        for j in tuple(result):result|=ancestors(j)
        return result
    for i,x in js.items():
        route=set(x['required_packets']);final=x['final_product_evidence_packet']
        req(x['first_packet'] in route and final in pack and route<=set(pack),'invalid journey route '+i)
        if final in pack:
            req(route<=ancestors(final)|{final},'final journey evidence precedes required integration '+i)
            req(pack[final]['lane'] in (SPECIAL,INDEP),'fixture promoted as actual product '+i)
        req(x['status']=='PLANNED_NOT_EXECUTED' and len(x['positive_and_negative_criteria'])>=2 and bool(x.get('fixture_acceptance_boundary')) and bool(x.get('product_evidence_boundary')),'missing realistic positive/negative or tier boundary '+i)
    for i in ('THM-WP-UI-05','THM-WP-UI-06','THM-WP-UI-07','THM-WP-UI-08','THM-WP-UI-11'):
        x=tasks[i];req(x['disposition']=='UI_PRESENTATION_THEN_CONTROL_GATE' and {'G-PHYSICAL','G-INDEPENDENT'}<=set(x.get('product_gate_ids',[])) and 'PF-12'==x.get('final_product_evidence_packet'),'unsafe product UX claim '+i)
    gate_ids=set(by_id(p['gates']))
    for x in p['tasks']:
        final=x.get('final_product_evidence_packet')
        req(bool(x.get('task_specific_completion')) and final in pack and isinstance(x.get('product_gate_ids'),list),'missing task-specific criterion/evidence tier '+x['id'])
        req(set(x.get('product_gate_ids',[]))<=gate_ids and set(x.get('separate_operation_gate_ids',[]))<=gate_ids,'unknown task gate '+x['id'])
        if final in pack:
            req(x['primary_packet'] in ancestors(final)|{final},'task evidence precedes work '+x['id'])
        if x['disposition']=='OWNER_EXCLUDED':
            req(final=='PF-17' and not x['product_gate_ids'] and not x['separate_operation_gate_ids'],'excluded task route changed '+x['id'])
        if x['id'].startswith('THM-WP-OTA-'):
            req('G-WRITE' in x.get('separate_operation_gate_ids',[]),'actual update write boundary omitted '+x['id'])

    for x in p['requirements']:req(bool(x.get('remaining_requirement_evidence')),'missing requirement-specific remaining evidence '+x['id'])
    req('PF-01' in js['UJ-01']['required_packets'] and 'PF-02' in js['UJ-04']['required_packets'],'brand/preferences journey gap')
    return e

def run(p,mode,raw=None):
    return {'coverage':coverage,'dependencies':dependencies,'journeys':journeys}[mode](p,raw) if mode=='coverage' else {'dependencies':dependencies,'journeys':journeys}[mode](p)
def negatives(p,raw):
    cases=[
      ('missing task','coverage',lambda x:x['tasks'].pop()),
      ('duplicate port record','coverage',lambda x:x['port_trace'][1].update(record=x['port_trace'][0]['record'])),
      ('forged compiled identity','coverage',lambda x:x['baseline']['compiled_source_sha256'].update({next(iter(x['baseline']['compiled_source_sha256'])):'0'*64})),
      ('false actual target execution','coverage',lambda x:x['baseline'].update(actual_target_executed=True)),
      ('false product acceptance','coverage',lambda x:x['tasks'][0].update(product_acceptance='ACCEPTED')),
      ('scope bypass','dependencies',lambda x:by_id(x['work_packets'])['PF-11']['required_authorization_gates'].remove('G-P0-02')),
      ('safe work blocked by physical gate','dependencies',lambda x:by_id(x['work_packets'])['PF-01']['depends_on'].append('PF-09')),
      ('premature product acceptance prerequisite','dependencies',lambda x:by_id(x['work_packets'])['PF-12']['required_authorization_gates'].append('G-PRODUCT-ACCEPTANCE')),
      ('USB task promoted','dependencies',lambda x:by_id(x['tasks'])['THM-WP-USB-01'].update(primary_packet='PF-00')),
      ('early actual printer acceptance','journeys',lambda x:by_id(x['user_journeys'])['UJ-07'].update(final_product_evidence_packet='PF-08')),
      ('control UX qualification dropped','journeys',lambda x:by_id(x['tasks'])['THM-WP-UI-06'].update(product_gate_ids=[])),
      ('actual update write boundary dropped','journeys',lambda x:by_id(x['tasks'])['THM-WP-OTA-02'].update(separate_operation_gate_ids=[])),
    ]
    out=[]
    for name,mode,alter in cases:
        changed=copy.deepcopy(p);alter(changed)
        try:rejected=bool(run(changed,mode,raw))
        except (KeyError,ValueError,TypeError,RecursionError,subprocess.SubprocessError):rejected=True
        out.append({'name':name,'review':mode,'rejected':rejected})
    return out

def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('mode',choices=['coverage','dependencies','journeys','all']);ap.add_argument('--negative',action='store_true');args=ap.parse_args()
    p=json.loads(PLAN.read_text())
    modes=['coverage','dependencies','journeys'] if args.mode=='all' else [args.mode]
    raw=inputs(p) if 'coverage' in modes or args.negative else None
    results={}
    for m in modes:
        errors=run(p,m,raw);results[m]={'passed':not errors,'error_count':len(errors),'errors':errors[:20]}
    negative=negatives(p,raw) if args.negative else []
    passed=all(r['passed'] for r in results.values()) and all(x['rejected'] for x in negative)
    print('THERMION_PRODUCT_FIRMWARE_ROADMAP '+json.dumps({'passed':passed,'reviews':results,'negative_cases':negative,'classification':'SAME_AGENT_TECHNICAL_PLAN_REVIEW_NOT_INDEPENDENT'},ensure_ascii=False))
    return 0 if passed else 1
if __name__=='__main__':sys.exit(main())
