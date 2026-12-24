"use strict";
function study(){
 // Hypothetical bounded counts drawn from public SDK defaults and isolated requested profiles.
 // No actual driver heap, allocation, TCP session, transmission or target execution.
 const profiles=[
 {name:"base",srx:10,drx:32,stx:0,dtx:32,tx:5760,rx:5760},
 {name:"bounded",srx:6,drx:12,stx:0,dtx:12,tx:2880,rx:2880},
 {name:"static_tx",srx:10,drx:32,stx:16,dtx:0,tx:5760,rx:5760},
 {name:"iram_off",srx:10,drx:32,stx:0,dtx:32,tx:5760,rx:5760},
 {name:"combined",srx:6,drx:12,stx:0,dtx:12,tx:2880,rx:2880}
 ];
 const rows=[],window=[];
 for(const p of profiles){
  for(const payload of [256,800,1500])for(const sockets of [1,2,3,4]){
   const staticApprox=1600*(p.srx+p.stx);
   const dynamicSlots=(p.drx+p.dtx)*payload;
   const tcpWindowBytes=(p.tx+p.rx)*sockets;
   rows.push({profile:p.name,payload,sockets,staticApprox,dynamicSlots,tcpWindowBytes});
  }
  for(const rttMs of [10,50,100,250])window.push({profile:p.name,rttMs,idealWindowMbps:p.rx*8/rttMs/1000});
 }
 const base=rows.filter(r=>r.profile==="base"),small=rows.filter(r=>r.profile==="bounded");
 for(let i=0;i<base.length;i++){
  if(base[i].staticApprox-small[i].staticApprox!==6400||base[i].dynamicSlots-small[i].dynamicSlots!==40*base[i].payload||base[i].tcpWindowBytes-small[i].tcpWindowBytes!==5760*base[i].sockets)throw Error("independent difference");
 }
 if(rows.length!==60||window.length!==20)throw Error("count");
 return {profiles,rows,window,checks:36,scope:"Separate accounting axes only; never sum into a simultaneous heap peak; window/RTT arithmetic is an idealized single-flow receive-window ceiling, not measured throughput."};
}
console.log(JSON.stringify(study(),null,2));
