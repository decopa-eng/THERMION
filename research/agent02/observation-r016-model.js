// THERMION R016 independent research-only synthetic observation ledger.
function run(){
  // Independent synthetic observation ledger. No control, networking, SDK or device I/O.
  // Units and ages are arbitrary test ticks, not product requirements.
  function ledger(mutation="none"){
    let epoch=1, clock=0, heartbeat=-1, slots=[null,null], seq=[-1,-1];
    return {
      apply(e){
        if(e.kind==="tick"){clock=e.at;return;}
        if(e.kind==="heartbeat"){heartbeat=clock;return;}
        if(e.kind==="reset"||e.kind==="remap"){
          epoch++;seq=[-1,-1];
          if(mutation!=="retain_epoch")slots=[null,null];
          return;
        }
        if(e.kind!=="sample"||!(e.ch===0||e.ch===1))return;
        const i=e.ch;
        if(mutation!=="retain_epoch"&&e.epoch!==epoch)return;
        if(mutation!=="ignore_sequence"&&e.seq<=seq[i])return;
        if(e.at>clock&&mutation!=="allow_future")return;
        seq[i]=e.seq;
        if(e.ok!==true||e.cal!==true||!Number.isFinite(e.value)){
          if(mutation!=="retain_failed")slots[i]=null;
          return;
        }
        slots[i]={at:e.at,epoch:e.epoch,value:e.value};
      },
      read(){
        if(mutation==="heartbeat_fresh"&&heartbeat>=0&&clock-heartbeat<=3)return "complete";
        if(slots.some(s=>s===null))return "incomplete";
        if(mutation!=="retain_epoch"&&slots.some(s=>s.epoch!==epoch))return "incomplete";
        if(mutation!=="allow_future"&&slots.some(s=>s.at>clock))return "incomplete";
        if(mutation!=="ignore_age"&&slots.some(s=>clock-s.at>3))return "stale";
        if(mutation!=="ignore_skew"&&Math.abs(slots[0].at-slots[1].at)>1)return "incoherent";
        return "complete";
      }
    }
  }
  const t=at=>({kind:"tick",at}), h={kind:"heartbeat"}, reset={kind:"reset"}, remap={kind:"remap"};
  const s=(ch,at=0,seq=0,extra={})=>({kind:"sample",ch,at,seq,epoch:1,ok:true,cal:true,value:1,...extra});
  const pair=[s(0),s(1)];
  const cases=[
    ["empty",[],"incomplete"],
    ["heartbeat_only",[h],"incomplete"],
    ["one_channel",[s(0)],"incomplete"],
    ["valid_pair",pair,"complete"],
    ["age_boundary",[...pair,t(3)],"complete"],
    ["age_expired",[...pair,t(4)],"stale"],
    ["heartbeat_after_expiry",[...pair,t(4),h],"stale"],
    ["failed_adc",[...pair,s(0,0,1,{ok:false})],"incomplete"],
    ["failed_calibration",[...pair,s(1,0,1,{cal:false})],"incomplete"],
    ["nonfinite",[...pair,s(0,0,1,{value:Infinity})],"incomplete"],
    ["nan",[...pair,s(1,0,1,{value:NaN})],"incomplete"],
    ["future_sample",[s(0),s(1,1)],"incomplete"],
    ["skew_boundary",[s(0),t(1),s(1,1)],"complete"],
    ["skew_exceeded",[s(0),t(2),s(1,2)],"incoherent"],
    ["reset",[...pair,reset],"incomplete"],
    ["remap",[...pair,remap],"incomplete"],
    ["old_epoch_after_reset",[...pair,reset,s(0,0,2),s(1,0,2)],"incomplete"],
    ["new_epoch_pair",[...pair,remap,s(0,0,0,{epoch:2}),s(1,0,0,{epoch:2})],"complete"],
    ["duplicate_cannot_restore",[...pair,s(0,0,1,{ok:false}),s(0,0,1)],"incomplete"],
    ["older_cannot_restore",[...pair,s(1,0,2,{ok:false}),s(1,0,1)],"incomplete"],
    ["new_success_restores",[...pair,s(1,0,1,{ok:false}),s(1,0,2)],"complete"],
    ["refresh_one_only",[...pair,t(4),s(0,4,1)],"stale"],
    ["invalid_channel",[s(0),s(2)],"incomplete"]
  ];
  const execute=m=>cases.map(([name,events,expected])=>{const x=ledger(m);for(const e of events)x.apply(e);return {name,expected,actual:x.read()};});
  const base=execute("none");
  const mutants=["heartbeat_fresh","retain_failed","retain_epoch","ignore_sequence","allow_future","ignore_age","ignore_skew"].map(m=>({name:m,killedBy:execute(m).filter(x=>x.actual!==x.expected).map(x=>x.name)}));
  if(base.some(x=>x.actual!==x.expected)||mutants.some(x=>!x.killedBy.length))throw Error("fixture or mutation failure");
  return {result:"PASS",baseline_cases:base.length,baseline_pass:base.length,mutants:mutants.length,mutants_detected:mutants.length,fixture_runs:base.length*(mutants.length+1),base,mutation_results:mutants,scope:"Original executable abstract observation ledger and explicit fixture oracles; mutation detection is not implementation coverage, product safety, measured timing or firmware testing"};
}
console.log(JSON.stringify(run(),null,2));
