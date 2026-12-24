// Independent research-only diagnostic queue fixture.
function run(){
 // Original diagnostic queue accounting only. No actual MQTT or command processing.
 const add=(id,n,fail="none")=>({op:"add",id,n,fail}),del=id=>({op:"del",id}),clear={op:"clear"},tick={op:"tick"};
 function make(m){let q=new Map(),used=0,clock=0;return e=>{
 let code="ok";
 if(e.op==="add"){
 if(!Number.isSafeInteger(e.n)||e.n<0||q.has(e.id))code="invalid";
 else if((m!=="no_count"&&q.size>=3)||(m!=="no_bytes"&&used+e.n>6))code="full";
 else if(e.fail!=="none"){code="failed";if(m==="failed_accounting")used+=e.n;}
 else{q.set(e.id,{n:e.n,time:clock});used+=e.n;}
 }else if(e.op==="del"){if(!q.has(e.id)){code="missing";if(m==="double_release")used--;}else{used-=q.get(e.id).n;q.delete(e.id);}}
 else if(e.op==="clear"){q.clear();if(m!=="clear_leak")used=0;}
 else if(e.op==="tick")clock++;
 else if(e.op==="expire"){for(const [k,v] of q)if(clock-v.time>=2){q.delete(k);if(m!=="expiry_leak")used-=v.n;}}
 return [code,q.size,used];};}
 const exp={op:"expire"};
 const cases=[
 ["empty",[],[]],
 ["exact_bytes",[add("a",6)],[["ok",1,6]]],
 ["over_bytes",[add("a",7)],[["full",0,0]]],
 ["sum_bytes",[add("a",4),add("b",3)],[["ok",1,4],["full",1,4]]],
 ["zero_count",[add("a",0),add("b",0),add("c",0),add("d",0)],[["ok",1,0],["ok",2,0],["ok",3,0],["full",3,0]]],
 ["duplicate",[add("a",2),add("a",1)],[["ok",1,2],["invalid",1,2]]],
 ["negative",[add("a",-1)],[["invalid",0,0]]],
 ["fractional",[add("a",0.5)],[["invalid",0,0]]],
 ["unsafe",[add("a",Number.MAX_SAFE_INTEGER+1)],[["invalid",0,0]]],
 ["metadata_failure",[add("a",2,"metadata")],[["failed",0,0]]],
 ["payload_failure",[add("a",2,"payload")],[["failed",0,0]]],
 ["failure_existing",[add("a",2),add("b",3,"payload")],[["ok",1,2],["failed",1,2]]],
 ["double_delete",[add("a",2),del("a"),del("a")],[["ok",1,2],["ok",0,0],["missing",0,0]]],
 ["clear",[add("a",2),add("b",3),clear,clear],[["ok",1,2],["ok",2,5],["ok",0,0],["ok",0,0]]],
 ["expiry_boundary",[add("a",4),tick,exp,tick,exp],[["ok",1,4],["ok",1,4],["ok",1,4],["ok",1,4],["ok",0,0]]],
 ["mixed_age",[add("a",4),tick,add("b",2),tick,exp],[["ok",1,4],["ok",1,4],["ok",2,6],["ok",2,6],["ok",1,2]]],
 ["no_implicit_expiry",[add("a",6),tick,tick,add("b",1),exp,add("b",1)],[["ok",1,6],["ok",1,6],["ok",1,6],["full",1,6],["ok",0,0],["ok",1,1]]]
 ];
 const exec=m=>cases.map(([name,events,expected])=>{const f=make(m);const actual=events.map(f);return {name,expected,actual,pass:JSON.stringify(actual)===JSON.stringify(expected)}});
 const base=exec("none"),mutations=["no_count","no_bytes","failed_accounting","double_release","clear_leak","expiry_leak"].map(name=>({name,detected_by:exec(name).filter(x=>!x.pass).map(x=>x.name)}));
 if(base.some(x=>!x.pass)||mutations.some(x=>!x.detected_by.length))throw Error("oracle failure");
 return {result:"PASS",baseline:base.length,mutations:mutations.length,executions:base.length*(mutations.length+1),base,mutation_results:mutations,scope:"symbolic noncritical diagnostic queue; invented sizes and age; not actual allocator, MQTT outbox, production policy, firmware or safety test"};
}
console.log(JSON.stringify(run(),null,2));
