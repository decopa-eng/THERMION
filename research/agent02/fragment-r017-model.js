// Original independent research fixture, no MQTT protocol or device access.
function run(){
  const cap=8;
  // Independent synthetic byte-stream experiment. Not MQTT implementation or an application parser.
  function make(m="none"){
    const buf=new Uint8Array(cap);let epoch=1,active=null;
    const status=(s)=>({status:s});
    const fail=()=>{active=null;return status("reject");};
    return {
      reset(){epoch++;if(m!=="retain_reset")active=null;return status("reset");},
      feed(f){
        if(m!=="ignore_epoch"&&f.epoch!==epoch)return status("stale");
        if(!Number.isSafeInteger(f.total)||!Number.isSafeInteger(f.offset)||f.total<0||f.offset<0||f.offset>f.total)return fail();
        if(m!=="ignore_capacity"&&f.total>cap)return fail();
        if(!Array.isArray(f.bytes)||f.bytes.some(x=>!Number.isInteger(x)||x<0||x>255)||f.bytes.length>f.total-f.offset)return fail();
        if(f.bytes.length===0&&f.total!==0)return fail();
        if(!active){
          if(f.offset!==0||typeof f.topic!=="string"||!f.topic.length||f.topic.length>4)return fail();
          active={key:f.key,total:f.total,topic:f.topic,next:0};
        }else{
          if(f.key!==active.key)return fail();
          if(m!=="ignore_total"&&f.total!==active.total)return fail();
          if(m!=="ignore_offset"&&f.offset!==active.next)return fail();
          if(m!=="ignore_topic"&&f.topic!==undefined&&f.topic!==active.topic)return fail();
        }
        if(f.offset+f.bytes.length>buf.length)return fail();
        buf.set(f.bytes,f.offset);
        active.next=f.offset+f.bytes.length;
        if(m!=="early_complete"&&active.next!==active.total)return status("partial");
        const out={status:"complete",topic:active.topic,bytes:Array.from(buf.slice(0,active.next))};
        active=null;return out;
      }
    };
  }
  const f=(offset,total,bytes,other={})=>({epoch:1,key:"a",offset,total,bytes,...(offset===0?{topic:"t"}:{}),...other});
  const p={status:"partial"},r={status:"reject"},s={status:"stale"},z={status:"reset"};
  const c=(bytes,topic="t")=>({status:"complete",topic,bytes});
  const cases=[
    ["single",[f(0,3,[0,255,7])],[c([0,255,7])]],
    ["two_parts",[f(0,4,[0,255]),f(2,4,[3,4])],[p,c([0,255,3,4])]],
    ["topic_only_first",[f(0,3,[8]),f(1,3,[9]),f(2,3,[10])],[p,p,c([8,9,10])]],
    ["empty_payload",[f(0,0,[])],[c([])]],
    ["exact_capacity",[f(0,8,[0,1,2,3,4,5,6,7])],[c([0,1,2,3,4,5,6,7])]],
    ["oversize",[f(0,9,[1])],[r]],
    ["negative_length",[f(0,-1,[])],[r]],
    ["negative_offset",[f(-1,2,[1])],[r]],
    ["fractional_offset",[f(0.5,2,[1])],[r]],
    ["unsafe_total",[f(0,Number.MAX_SAFE_INTEGER+1,[1])],[r]],
    ["offset_outside",[f(3,2,[])],[r]],
    ["fragment_overrun",[f(0,2,[1,2,3])],[r]],
    ["bad_byte",[f(0,1,[256])],[r]],
    ["missing_first_topic",[f(0,1,[1],{topic:undefined})],[r]],
    ["oversize_topic",[f(0,1,[1],{topic:"abcde"})],[r]],
    ["continuation_without_begin",[f(1,2,[1])],[r]],
    ["zero_progress",[f(0,2,[])],[r]],
    ["gap",[f(0,4,[1]),f(2,4,[3,4])],[p,r]],
    ["overlap",[f(0,4,[1,2]),f(1,4,[8,9,10])],[p,r]],
    ["duplicate_prefix",[f(0,3,[1]),f(0,3,[1])],[p,r]],
    ["changed_total",[f(0,4,[1,2]),f(2,5,[3,4])],[p,r]],
    ["changed_topic",[f(0,3,[1]),f(1,3,[2,3],{topic:"x"})],[p,r]],
    ["different_key",[f(0,3,[1]),f(1,3,[2,3],{key:"b"})],[p,r]],
    ["reset_discards",[f(0,3,[1]),"reset",f(1,3,[2,3],{epoch:2})],[p,z,r]],
    ["stale_does_not_poison",[f(0,3,[1]),"reset",f(0,3,[9],{epoch:2}),f(1,3,[2,3]),f(1,3,[8,7],{epoch:2})],[p,z,p,s,c([9,8,7])]],
    ["new_message_after_completion",[f(0,1,[1]),f(0,1,[2])],[c([1]),c([2])]],
    ["abort_then_fresh",[f(0,3,[1]),f(2,3,[3]),f(0,2,[4,5])],[p,r,c([4,5])]],
    ["no_partial_publication",[f(0,4,[1,2])],[p]]
  ];
  function exec(mut){return cases.map(([name,events,expected])=>{const x=make(mut);const actual=events.map(e=>e==="reset"?x.reset():x.feed(e));return {name,expected,actual,pass:JSON.stringify(expected)===JSON.stringify(actual)};});}
  const base=exec("none");
  const mutations=["ignore_epoch","ignore_capacity","ignore_total","ignore_offset","ignore_topic","early_complete","retain_reset"].map(name=>({name,detected_by:exec(name).filter(x=>!x.pass).map(x=>x.name)}));
  let partitions=0,fragments=0;
  for(let n=1;n<=cap;n++){
    const bytes=Array.from({length:n},(_,i)=>(i*73+255)%256);
    for(let mask=0;mask<2**(n-1);mask++){
      const x=make();let start=0;
      for(let i=1;i<=n;i++)if(i===n||(mask&(1<<(i-1)))){
        const got=x.feed(f(start,n,bytes.slice(start,i)));
        const want=i===n?c(bytes):p;
        if(JSON.stringify(got)!==JSON.stringify(want))throw Error("partition oracle");
        fragments++;start=i;
      }
      partitions++;
    }
  }
  if(base.some(x=>!x.pass)||mutations.some(x=>!x.detected_by.length)||partitions!==255)throw Error("fixture or mutation check");
  return {result:"PASS",baseline_cases:base.length,baseline_pass:base.length,mutations:mutations.length,mutations_detected:mutations.length,fixture_executions:base.length*(mutations.length+1),ordered_partitions:partitions,partition_fragment_checks:fragments,fixtures:base,mutation_results:mutations,scope:"original fixed-size byte-buffer experiment, synthetic local epoch/key and arbitrary capacity, not MQTT wire parser, authentication, concurrent SDK execution, exactly-once delivery or firmware"};
}
console.log(JSON.stringify(run(),null,2));
