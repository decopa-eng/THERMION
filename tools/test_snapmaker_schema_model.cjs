#!/usr/bin/env node
// Independent offline research model; no device/network access.
function runTests(){
 const cases=[];function check(name,pass){cases.push({name,pass:!!pass});if(!pass)throw Error(name);}
 const buf=(n)=>new Uint8Array(n);
 const view=a=>new DataView(a.buffer,a.byteOffset,a.byteLength);
 function bed(a,signed){if(!(a instanceof Uint8Array)||a.length<2||a[1]>8||a.length!==2+7*a[1])return null;const d=view(a),ids=new Set,out=[];for(let k=0;k<a[1];k++){let p=2+k*7,id=d.getUint8(p);if(ids.has(id))return null;ids.add(id);out.push({id,observed:d.getInt32(p+1,true)/1000,target:signed?d.getInt16(p+5,true):d.getUint16(p+5,true)});}return {module:a[0],zones:out};}
 function fixture(z){let a=buf(2+z.length*7),d=view(a);a[0]=5;a[1]=z.length;z.forEach(([id,value,target],i)=>{let p=2+i*7;d.setUint8(p,id);d.setInt32(p+1,value,true);d.setUint16(p+5,target,true);});return a;}
 for(const [i,[raw,want]] of [[0,0],[25000,25],[-1250,-1.25],[25123,25.123],[2147483647,2147483.647],[-2147483648,-2147483.648]].entries())check("scaled_integer_"+i,bed(fixture([[0,raw,0]]),false).zones[0].observed===want);
 let a=fixture([[2,25123,0xffff],[3,1000,0]]);
 check("unsigned_target",bed(a,false).zones[0].target===65535);
 check("signed_target",bed(a,true).zones[0].target===-1);
 check("distinct_zone_identity",bed(a,true).zones[1].id===3);
 check("duplicate_zone",bed(fixture([[1,0,0],[1,0,0]]),true)===null);
 check("empty_explicit_zone_list",bed(fixture([]),true).zones.length===0);
 for(let i=0;i<a.length;i++)check("truncation_"+i,bed(a.slice(0,i),true)===null);
 const padded=buf(a.length+1);padded.set(a);check("extra_byte",bed(padded,true)===null);
 check("count_cap",bed(fixture(Array.from({length:9},(_,i)=>[i,0,0])),true)===null);
 function enclosure(a){if(!(a instanceof Uint8Array)||a.length<6||a[3]>8||a.length!==6+2*a[3])return null;let p=4+2*a[3];if(a[p]>1)return null;return{key:a[0],door:a[p]===1,fanLevel:a[p+1]};}
 check("enclosure_zero_tests",enclosure(Uint8Array.from([1,0,0,0,0,2])).door===false);
 check("enclosure_variable_tests",enclosure(Uint8Array.from([1,0,0,1,4,1,1,3])).door===true);
 check("enclosure_invalid_door",enclosure(Uint8Array.from([1,0,0,0,2,3]))===null);
 check("enclosure_truncated",enclosure(Uint8Array.from([1,0,0,1,4,1,1]))===null);
 function frameSize(length){return Number.isInteger(length)&&length>=8&&length<=1024?length+7:null;}
 for(const [n,v] of [[0,null],[7,null],[8,15],[9,16],[1024,1031],[1025,null],[65535,null],[1.5,null]])check("length_"+n,frameSize(n)===v);
 return {schema:1,scope:"Independent offline shape and representation tests. Synthetic caps, sentinel numbers not physically valid temperatures. No actual checksum, network, printer, firmware or safety testing.",total:cases.length,passed:cases.filter(x=>x.pass).length,cases};
}
console.log(JSON.stringify(runTests(),null,2));
