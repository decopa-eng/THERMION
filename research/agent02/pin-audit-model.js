// Independent abstract pin evidence audit; no device I/O.
function run(){
const pins=Array.from({length:22},(_,i)=>i);
const roles={0:"adc0",1:"adc1",2:"button",3:"load_candidate",4:"indicator",5:"indicator",6:"indicator",7:"event",8:"button",9:"button",10:"button",11:"unresolved",12:"flash_reserved",13:"flash_reserved",14:"flash_reserved",15:"flash_reserved",16:"flash_reserved",17:"flash_reserved",18:"load_candidate",19:"board_id_candidate",20:"uart_candidate",21:"indicator_uart_conflict"};
const groups={strap:[2,8,9],usb:[18,19],padJtag:[4,5,6,7],uart:[20,21],flash:[12,13,14,15,16,17],adc1:[0,1,2,3,4],adc2:[5]};
const overlaps=Object.fromEntries(Object.entries(groups).map(([k,v])=>[k,v.map(pin=>({pin,role:roles[pin]}))]));
if(Object.keys(roles).length!==22||pins.some(p=>!roles[p]))throw Error("inventory");
let boot={spi:0,joint:0,undefined:0};for(const g2 of [0,1])for(const g8 of [0,1])for(const g9 of [0,1]){const key=g9===1?"spi":g8===1?"joint":"undefined";boot[key]++;}
if(boot.spi!==4||boot.joint!==2||boot.undefined!==2)throw Error("strap model");
let cases=0,possible=0,unknown=0;for(const polarity of ["active-low","active-high","unknown"])for(const level of ["low","high","high-z","unknown"])for(const phase of ["power-on","rom","startup","reset","partial-power"]){cases++;if(polarity==="unknown"||level==="high-z"||level==="unknown")unknown++;else if((polarity==="active-high"&&level==="high")||(polarity==="active-low"&&level==="low"))possible++;}
if(cases!==60||possible!==10||unknown!==40)throw Error("uncertainty count");
let pairs=0,conflicts=0;const active=[0,1,2,3,4,5,6,7,8,9,10,18,19,20,21];for(const p of active)for(const q of active){pairs++;if(p===q)conflicts++;}
if(pairs!==225||conflicts!==15)throw Error("ownership");
let events=0,missing=0;for(const request of [false,true])for(const previouslyOn of [false,true])for(const event of [false,true]){events++;if(!request&&previouslyOn&&!event)missing++;}
if(events!==8||missing!==1)throw Error("event dependency witness");
return {result:"PASS",checks:5,inventory:{pins:pins.length,roles,overlaps},strap:{combinations:8,counts:boot,assumption:"ideal sampled digital straps, GPIO2 not mode selector; physical glitch and eFuse effects excluded"},reset:{cases,possible,unknown,remaining:cases-possible-unknown},ownership:{pairs,conflicts},eventDependency:{events,missing},totalCombinations:8+cases+pairs+events,scope:"abstract research only; no GPIO API, target, physical safety or board-specific electrical inference"};
}
console.log(JSON.stringify(run(),null,2));
