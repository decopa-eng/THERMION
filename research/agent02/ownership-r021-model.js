// Original independent resource ownership experiment, no network/device I/O.
function run(){
 // Original synthetic ownership-token ledger; not lwIP, no device or network I/O.
 function make(m){
  const objects=new Map(),tokens=new Map();let destroyed=0;
  return e=>{
   let status="ok";
   if(e.op==="new"){
    if(objects.has(e.object)||tokens.has(e.token))status="invalid";
    else if(e.fail)status="failed";
    else{objects.set(e.object,e.domain);tokens.set(e.token,e.object);}
   }else if(e.op==="retain"||e.op==="transfer"){
    if(!tokens.has(e.from)||tokens.has(e.to))status="invalid";
    else{const obj=tokens.get(e.from);tokens.set(e.to,obj);
     if((e.op==="transfer"&&m!=="transfer_retains")||(e.op==="retain"&&m==="retain_moves"))tokens.delete(e.from);}
   }else if(e.op==="release"){
    if(!tokens.has(e.token)){status="missing";if(m==="duplicate_cleanup")destroyed++;}
    else{
     const obj=tokens.get(e.token);tokens.delete(e.token);
     if(m==="premature_cleanup"||![...tokens.values()].includes(obj)){
      if(objects.has(obj)){objects.delete(obj);if(m!=="skip_custom"||e.domain!=="custom")destroyed++;}
     }
    }
   }
   return [status,objects.size,tokens.size,destroyed];
  };
 }
 const n=(object,token,domain="heap",fail=false)=>({op:"new",object,token,domain,fail});
 const r=(token,domain="heap")=>({op:"release",token,domain});
 const ret=(from,to)=>({op:"retain",from,to}),mv=(from,to)=>({op:"transfer",from,to});
 const cases=[
 ["single",[n("a","x"),r("x")],[["ok",1,1,0],["ok",0,0,1]]],
 ["retained",[n("a","x"),ret("x","y"),r("x"),r("y")],[["ok",1,1,0],["ok",1,2,0],["ok",1,1,0],["ok",0,0,1]]],
 ["reverse_release",[n("a","x"),ret("x","y"),r("y"),r("x")],[["ok",1,1,0],["ok",1,2,0],["ok",1,1,0],["ok",0,0,1]]],
 ["transfer",[n("a","x"),mv("x","y"),r("x"),r("y")],[["ok",1,1,0],["ok",1,1,0],["missing",1,1,0],["ok",0,0,1]]],
 ["duplicate_release",[n("a","x"),r("x"),r("x")],[["ok",1,1,0],["ok",0,0,1],["missing",0,0,1]]],
 ["custom",[n("a","x","custom"),r("x","custom")],[["ok",1,1,0],["ok",0,0,1]]],
 ["allocation_failure",[n("a","x","heap",true),r("x")],[["failed",0,0,0],["missing",0,0,0]]],
 ["duplicate_token",[n("a","x"),n("b","x"),r("x")],[["ok",1,1,0],["invalid",1,1,0],["ok",0,0,1]]],
 ["duplicate_object",[n("a","x"),n("a","y")],[["ok",1,1,0],["invalid",1,1,0]]],
 ["unknown_retain",[ret("x","y")],[["invalid",0,0,0]]],
 ["unknown_transfer",[mv("x","y")],[["invalid",0,0,0]]],
 ["destination_conflict",[n("a","x"),n("b","y"),mv("x","y")],[["ok",1,1,0],["ok",2,2,0],["invalid",2,2,0]]],
 ["independent_objects",[n("a","x"),n("b","y"),ret("a","z"),r("x"),r("y")],[["ok",1,1,0],["ok",2,2,0],["invalid",2,2,0],["ok",1,1,1],["ok",0,0,2]]],
 ["multiple_transfers",[n("a","x"),mv("x","y"),mv("y","z"),r("z")],[["ok",1,1,0],["ok",1,1,0],["ok",1,1,0],["ok",0,0,1]]]
 ];
 function exec(m){return cases.map(([name,events,expected])=>{const f=make(m);const actual=events.map(f);return {name,expected,actual,pass:JSON.stringify(actual)===JSON.stringify(expected)}})}
 const base=exec("none"),mutations=["transfer_retains","retain_moves","duplicate_cleanup","premature_cleanup","skip_custom"].map(name=>({name,detected_by:exec(name).filter(x=>!x.pass).map(x=>x.name)}));
 if(base.some(x=>!x.pass)||mutations.some(x=>!x.detected_by.length))throw Error("oracle failure");
 return {result:"PASS",baseline_cases:base.length,mutants:mutations.length,executions:base.length*(mutations.length+1),base,mutation_results:mutations,scope:"synthetic token accounting, not allocator, packet chain, lwIP, concurrency or product implementation"};
}
console.log(JSON.stringify(run(),null,2));
