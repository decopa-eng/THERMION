// Actual selected embedded HTML qualification; SDK payloads are taken
// from the exact SDK Linux job log. Test-only negative variants are derived from those
// bytes. No device route, credentials, external services or npm packages.
import assert from "node:assert/strict";
import {createHash} from "node:crypto";
import {spawn} from "node:child_process";
import {gunzipSync} from "node:zlib";
import {createServer} from "node:http";
import {readFile, mkdtemp, rm, open, stat, writeFile, rename, unlink} from "node:fs/promises";
import {tmpdir} from "node:os";
import {join, dirname} from "node:path";
import {setTimeout as delay} from "node:timers/promises";
import {decodeStatus, readStatusResponse, StatusError} from "./status_model.mjs";

const argv = process.argv.slice(2);
assert(argv.length === 2, "usage: node test_browser_status.mjs SDK_LOG SDK_BINARY|--model-only");
const log = await readFile(argv[0],"utf8");
const payloads = new Map();
const lines = log.split(/\r?\n/);
for (const line of lines) {
  const match = /^THERMION_SDK_SELECTED_STATUS_JSON (observed|unavailable|stale) (.*)$/.exec(line);
  if (match) {
    assert(!payloads.has(match[1]),"duplicate SDK case");
    const model = decodeStatus(match[2]);
    assert.equal(model.thermal,match[1] === "observed" ? "mock_denial_observed" : match[1]);
    payloads.set(match[1],match[2]); // retain exact original SDK bytes
  }
}
assert.equal(payloads.size,3,"actual SDK payloads missing");
for (const marker of ["THERMION_SDK_SELECTED_STATUS_PROJECTION 3/3","THERMION_SDK_TLS_RUNTIME 9/9"])
  assert.equal(lines.filter(line=>line===marker).length,1,"SDK success marker missing");
const wifiPayloads = lines.filter(line=>line.startsWith("THERMION_PRODUCT_WIFI_STATE ")).map(line=>line.slice("THERMION_PRODUCT_WIFI_STATE ".length));
const expectedWifiStates=["missing_profile", "first_run", "invalid_input", "testing", "associated", "ip_ready", "profile_confirmed", "connection_lost", "old_session_refused", "reconnect_pending", "stale_generation_refused", "reconnect_associated", "reconnect_ip_pending", "restored", "canceled", "canceled_replay_refused", "foreign_event_refused", "loss_before_association", "loss_after_association", "duplicate_ip_refused", "persist_failed_before", "persist_uncertain_after", "restart_after_uncertainty", "persist_link_lost_after_commit", "restart_after_link_loss_commit"];
assert.deepEqual(wifiPayloads.map(x=>JSON.parse(x).state),expectedWifiStates,"SDK Wi-Fi cases");
assert.equal(lines.filter(x=>x==="THERMION_PRODUCT_WIFI_JOURNEY 25/25 PASS").length,1);
const printerPayloads=lines.filter(x=>x.startsWith("THERMION_PRODUCT_PRINTER_STATE ")).map(x=>x.slice("THERMION_PRODUCT_PRINTER_STATE ".length));
const printerJourneys=["waiting","current","duplicate_refused","missing","stale","recovered","ambiguous_activity","inactive_progress","paused_report","reordered_refused","network_lost","late_refused","restarted","invalid_frame"];
const expectedPrinterStates=[[null,"unselected"],...["bambu","klipper","prusa","snapmaker"].flatMap(p=>printerJourneys.map(s=>[p,s]))];
assert.deepEqual(printerPayloads.map(x=>{const v=JSON.parse(x);return [v.provider,v.state]}),expectedPrinterStates,"SDK printer journeys");
assert.equal(lines.filter(x=>x==="THERMION_PRODUCT_PRINTER_JOURNEY 57/57 PASS").length,1);
const diagnosticPayloads=lines.filter(x=>x.startsWith("THERMION_PRODUCT_DIAGNOSTICS_STATE ")).map(x=>x.slice("THERMION_PRODUCT_DIAGNOSTICS_STATE ".length));
const expectedDiagnostic=["unavailable","current","overflow","rejected","stale","invalid","resource_invalid","resource_stale","clock_loss","restart","ambiguous_reset","foreign_reset","expired_reset"];
assert.deepEqual(diagnosticPayloads.map(x=>JSON.parse(x).case),expectedDiagnostic);
assert.equal(lines.filter(x=>x==="THERMION_PRODUCT_DIAGNOSTICS_JOURNEY 10/10 PASS").length,1);
const maintenancePayloads=lines.filter(x=>x.startsWith("THERMION_PRODUCT_MAINTENANCE_STATE ")).map(x=>x.slice("THERMION_PRODUCT_MAINTENANCE_STATE ".length));
const expectedMaintenance=["unavailable","corrupt","incompatible","unauthorized","verified_transfer","duplicate","interrupted","drained","lease_released","wrong_selection","selected","boot_mismatch","running_pending","confirmed","clock_lost","running_rejected","rolled_back"];
assert.deepEqual(maintenancePayloads.map(x=>JSON.parse(x).case),expectedMaintenance);
assert.equal(lines.filter(x=>x==="THERMION_PRODUCT_MAINTENANCE_JOURNEY 17/17 PASS").length,1);
const observed = payloads.get("observed");
const changed = patch => JSON.stringify({...JSON.parse(observed),...patch});
const missingField = JSON.parse(observed); delete missingField.temperature;
const make = (name,body,state,options={}) => ({name,body,state,status:200,type:"application/json",cache:"no-store",...options});
const cases = [
  make("observed",observed,"observed",{owner:true}),
  make("unavailable",payloads.get("unavailable"),"unavailable",{owner:true}),
  make("stale",payloads.get("stale"),"stale",{owner:true}),
  make("missing_field",JSON.stringify(missingField),"missing"),
  make("missing_response",null,"missing",{status:404}),
  make("empty_response","","missing"),
  make("denied",null,"missing",{status:403}),
  make("invalid_json","{","invalid"),
  make("temperature_zero",changed({temperature:0}),"invalid"),
  make("foreign_schema",changed({schema:2}),"invalid"),
  make("contradictory_preview",changed({thermal:"stale"}),"invalid"),
  make("forged_printer",changed({printer:"connected"}),"invalid"),
  make("forged_network",changed({wifi:"connected"}),"invalid"),
  make("unknown_field",changed({command:"heat"}),"invalid"),
  make("duplicate_key",observed.replace('"schema":1','"schema":2,"schema":1'),"invalid"),
  make("injected_markup",changed({thermal:'<img src="/forbidden" onerror="alert(1)">'}),"invalid"),
  make("wrong_content_type",observed,"invalid",{type:"text/html"}),
  make("missing_no_store",observed,"invalid",{cache:null}),
  make("oversized_length",observed+" ".repeat(512),"invalid"),
  make("oversized_stream",observed+" ".repeat(512),"invalid",{stream:true}),
  make("invalid_utf8",Buffer.from([0xc2,0x20]),"invalid"),
];
const headersFor = item => {
  const h = {"Content-Type":item.type};
  if (item.cache !== null) h["Cache-Control"] = item.cache;
  if (!item.stream) h["Content-Length"] = String(Buffer.byteLength(item.body ?? ""));
  return h;
};
if (argv[1] === "--model-only") {
  for (const item of cases) {
    const response = new Response(item.body,{status:item.status,headers:headersFor(item)});
    try {
      const model = await readStatusResponse(response);
      assert.equal(model.thermal === "mock_denial_observed" ? "observed" : model.thermal,item.state,item.name);
    } catch(e) {
      assert(e instanceof StatusError,item.name+" unexpected error");
      assert.equal(e.state,item.state,item.name);
    }
  }
  console.log("THERMION_BROWSER_STATUS_MODEL_ONLY "+cases.length+"/"+cases.length);
  process.exit(0);
}

// A closed route table, ephemeral loopback endpoint and immutable captured
// status bytes. Only this test process can change the current scenario.
// There is no HTTP management endpoint or connection to any firmware.
// Serve the committed embedded asset itself, not the former browser-only page.
// It is a single file with inline CSS/JS and no external dependencies.
const assetPath = "../../../web_ui/assets/index.html";
const asset = await readFile(new URL(assetPath,import.meta.url));
const html = asset.toString("utf8");
const style = /<style>([\s\S]*?)<\/style>/.exec(html);
const script = /<script>([\s\S]*?)<\/script>/.exec(html);
assert(style&&script,"selected asset must contain inline style and script");
assert(asset.length<=16384,"selected raw asset bound");
const cspHash = text=>createHash("sha256").update(text).digest("base64");
const csp = "default-src 'none'; script-src 'sha256-"+cspHash(script[1])+
  "'; style-src 'sha256-"+cspHash(style[1])+"'; connect-src 'self'; img-src data:; base-uri 'none'; form-action 'none'";
assert(html.includes('content="'+csp+'"'),"embedded CSP does not bind actual inline bytes");
// Each positive request obtains a new actual owner result. The SDK fixture
// consumes the one-shot read in the same owner turn and checks local parity.
// Negative responses are still explicit test variants, not owner outputs.
// SDK Linux console writes must not encounter a nonblocking Node pipe.
// Keep each execution isolated in regular files with a writable gcov prefix.
async function sdk(mode){
  const dir=await mkdtemp(join(tmpdir(),"thermion-owner-"));
  let out,err;
  try{
    out=await open(join(dir,"out"),"wx");err=await open(join(dir,"err"),"wx");
    const result=await new Promise((resolve,reject)=>{
      const child=spawn(argv[1],[],{cwd:dir,stdio:["ignore",out.fd,err.fd],env:{PATH:process.env.PATH||"/usr/bin:/bin",LC_ALL:"C",THM_TLS_CASE:mode,GCOV_PREFIX:join(dir,"gcov"),GCOV_PREFIX_STRIP:"1"}});
      const timer=setTimeout(()=>child.kill("SIGKILL"),1800);
      child.once("error",e=>{clearTimeout(timer);reject(e)});
      child.once("exit",(code,signal)=>{clearTimeout(timer);resolve({code,signal})});
    });
    await out.close();out=null;await err.close();err=null;
    assert((await stat(join(dir,"out"))).size<=65536&&(await stat(join(dir,"err"))).size<=65536,"SDK fixture output bound");
    const diagnostic=await readFile(join(dir,"err"),"utf8");
    assert.equal(result.code,0,"SDK fixture "+mode+" "+result.signal+" "+diagnostic.slice(0,512));
    assert(!diagnostic.includes("profiling:"),"SDK fixture gcov path failure");
    return await readFile(join(dir,"out"),"utf8");
  }finally{await out?.close();await err?.close();await rm(dir,{recursive:true,force:true,maxRetries:3,retryDelay:100});}
}
const one = (output,prefix) => {const found=output.split(/\r?\n/).filter(x=>x.startsWith(prefix));assert.equal(found.length,1,prefix);return found[0].slice(prefix.length)};
const sha = bytes=>createHash("sha256").update(bytes).digest("hex");
const packed=Buffer.from(one(await sdk("product_ui_asset"),"THERMION_PRODUCT_UI_GZIP "),"hex");
assert(packed.length<=8192&&gunzipSync(packed).equals(asset),"SDK packed asset not exact committed HTML");
const brandMeta=JSON.parse(await readFile(new URL("../../../../assets/branding/embedded-emblem-rev716.json",import.meta.url)));
const brandSource=await readFile(new URL("../../../../assets/branding/thermion-logo.webp",import.meta.url));
assert.equal(sha(brandSource),brandMeta.source_sha256);assert.equal(brandSource.length,brandMeta.source_bytes);
const brandUri=/id=brand-logo[^>]*src="(data:image\/webp;base64,[A-Za-z0-9+/=]+)"/.exec(html)?.[1];
assert(brandUri,"owner emblem missing");const brandBytes=Buffer.from(brandUri.split(",")[1],"base64");
assert.equal(sha(brandBytes),brandMeta.derivative_sha256);assert.equal(brandBytes.length,brandMeta.derivative_bytes);
const ownerOutcomes=[];const fixtureErrors=[];
async function ownerResponse(item){
  const output=await sdk("product_ui_"+item.state);
  const body=one(output,"THERMION_PRODUCT_UI_OWNER_JSON ");assert.equal(body,payloads.get(item.state),"fresh owner response differs from SDK contract");
  const thermal=decodeStatus(body).thermal;
  assert(output.split(/\r?\n/).includes("THERMION_SELECTED_LOCAL_PANEL page=overview thermal="+thermal+" sensor=unavailable wifi=unconfigured physical=not_verified"),"local overview parity");
  assert(output.includes("THERMION_SELECTED_LOCAL_PANEL page=settings preferences=unavailable display_preference=unknown detail=unknown persistence=not_requested"),"local settings parity");
  assert.equal(one(output,"THERMION_PRODUCT_UI_OWNER "),"exact_once=1 replay_refused=1 local_parity=1 inhibited=1");
  ownerOutcomes.push({state:item.state,sha256:sha(body)});return body;
}
// Explicitly isolated host fixture. The selected target has no route.
let prefDir,prefChild,prefExit,prefBusy=false,prefFault="",prefEnabled=false,prefWire=null;
const prefOutcomes=[];let prefPartition;
async function startPrefs(){
  prefDir=await mkdtemp(join(tmpdir(),"thermion-pref-"));
  const tablePath=join(dirname(argv[1]),"partition_table","partition-table.bin");
  const size=(await stat(tablePath)).size;assert(size>0&&size<=4096,"generated partition table bound");
  const table=await readFile(tablePath);assert.equal(table.length,size);
  await writeFile(join(prefDir,"partition-table.bin"),table,{flag:"wx"});
  prefPartition={bytes:size,sha256:sha(table),source:"exact SDK build partition table"};
  const out=await open(join(prefDir,"out"),"wx"),err=await open(join(prefDir,"err"),"wx");
  try{
    prefChild=spawn(argv[1],[],{cwd:prefDir,stdio:["ignore",out.fd,err.fd],env:{PATH:process.env.PATH||"/usr/bin:/bin",LC_ALL:"C",THM_TLS_CASE:"product_preferences",GCOV_PREFIX:join(prefDir,"gcov"),GCOV_PREFIX_STRIP:"1"}});
    prefExit=new Promise((resolve,reject)=>{prefChild.once("error",reject);prefChild.once("exit",resolve)});
  }finally{await out.close();await err.close();}
}
async function preferenceCommand(command){
  assert(!prefBusy,"serialized fixture requests");prefBusy=true;
  try{
    await writeFile(join(prefDir,"preference.input"),command,{flag:"wx"});
    await rename(join(prefDir,"preference.input"),join(prefDir,"preference.request"));
    const deadline=Date.now()+1800;
    while(Date.now()<deadline){
      if(prefChild.exitCode!==null)throw Error("preference owner exited: "+(await readFile(join(prefDir,"err"),"utf8")).slice(-512));
      try{
        const path=join(prefDir,"preference.response");
        const text=await readFile(path,"utf8");await unlink(path);
        assert(Buffer.byteLength(text)<=512&&text.endsWith("\n"),"bounded owner output");
        const data=JSON.parse(text);assert.equal(text,JSON.stringify(data)+"\n");
        prefOutcomes.push({command,...data});return text.trimEnd();
      }catch(e){if(e.code!=="ENOENT")throw e;}
      await delay(10);
    }
    throw Error("preference owner deadline");
  }finally{prefBusy=false;}
}
async function stopPrefs(){
  if(!prefDir)return;
  if(prefChild?.exitCode===null){
    await writeFile(join(prefDir,"preference.input"),"stop",{flag:"wx"});await rename(join(prefDir,"preference.input"),join(prefDir,"preference.request"));
    await Promise.race([prefExit,delay(2000)]);if(prefChild.exitCode===null){prefChild.kill("SIGKILL");await prefExit;}
  }
  const err=await readFile(join(prefDir,"err"),"utf8");
  assert.equal(prefChild.exitCode,0,"preference fixture cleanup "+err.slice(-512));
  const output=await readFile(join(prefDir,"out"),"utf8");
  assert(Buffer.byteLength(output)<=65536&&Buffer.byteLength(err)<=65536,"preference fixture console bound");
  const delivered=output.split(/\r?\n/).filter(x=>x.startsWith("THERMION_PREFERENCE_LOCAL_DELIVERY "));
  assert.deepEqual(delivered,prefOutcomes.filter(x=>x.notified).map(x=>"THERMION_PREFERENCE_LOCAL_DELIVERY "+x.generation+" "+x.detail+" "+x.state),"actual local notification delivery parity");
  console.log("THERMION_PRODUCT_PREFERENCE_NOTIFICATION_DELIVERIES "+delivered.length+"/"+prefOutcomes.length);
  assert.equal(output.split(/\r?\n/).filter(x=>x==="THERMION_PREFERENCES_SCHEMA_RESTART 5/5 PASS").length,1,"S14 exact SDK storage/readback marker");
  console.log("THERMION_PREFERENCES_SCHEMA_RESTART 5/5 PASS");
  await rm(prefDir,{recursive:true,force:true,maxRetries:3,retryDelay:100});prefDir=null;
}
const files = new Map([["/",{bytes:packed,type:"text/html; charset=utf-8"}]]);
const wifiHtml=await readFile(new URL("./wifi_fixture.html",import.meta.url));
const wifiText=wifiHtml.toString("utf8");
const wifiStyle=/<style>([\s\S]*?)<\/style>/.exec(wifiText);
const wifiScript=/<script>([\s\S]*?)<\/script>/.exec(wifiText);
assert(wifiStyle&&wifiScript);
const wifiCsp="default-src 'none'; script-src 'sha256-"+cspHash(wifiScript[1])+"' ; style-src 'sha256-"+cspHash(wifiStyle[1])+"'; connect-src 'self'; base-uri 'none'; form-action 'none'; frame-ancestors 'none'";
let wifiEnabled=false,wifiBody=wifiPayloads[0];
const printerHtml=await readFile(new URL("./printer_fixture.html",import.meta.url));
const printerText=printerHtml.toString("utf8");
const printerStyle=/<style>([\s\S]*?)<\/style>/.exec(printerText);
const printerScript=/<script>([\s\S]*?)<\/script>/.exec(printerText);
assert(printerStyle&&printerScript);
const printerCsp="default-src 'none'; script-src 'sha256-"+cspHash(printerScript[1])+"'; style-src 'sha256-"+cspHash(printerStyle[1])+"'; connect-src 'self'; base-uri 'none'; form-action 'none'; frame-ancestors 'none'";
let printerEnabled=false,printerBody=printerPayloads[0];
const diagnosticHtml=await readFile(new URL("./diagnostic_fixture.html",import.meta.url));
const diagnosticText=diagnosticHtml.toString("utf8"),diagnosticStyle=/<style>([\s\S]*?)<\/style>/.exec(diagnosticText),diagnosticScript=/<script>([\s\S]*?)<\/script>/.exec(diagnosticText);
assert(diagnosticStyle&&diagnosticScript);
const diagnosticCsp="default-src 'none'; script-src 'sha256-"+cspHash(diagnosticScript[1])+"'; style-src 'sha256-"+cspHash(diagnosticStyle[1])+"'; connect-src 'self'; base-uri 'none'; form-action 'none'; frame-ancestors 'none'";
let diagnosticEnabled=false,diagnosticBody=diagnosticPayloads[0];
const maintenanceHtml=await readFile(new URL("./maintenance_fixture.html",import.meta.url));
const maintenanceText=maintenanceHtml.toString("utf8"),maintenanceStyle=/<style>([\s\S]*?)<\/style>/.exec(maintenanceText),maintenanceScript=/<script>([\s\S]*?)<\/script>/.exec(maintenanceText);
assert(maintenanceStyle&&maintenanceScript);
const maintenanceCsp="default-src 'none'; script-src 'sha256-"+cspHash(maintenanceScript[1])+"'; style-src 'sha256-"+cspHash(maintenanceStyle[1])+"'; connect-src 'self'; base-uri 'none'; form-action 'none'; frame-ancestors 'none'";
let maintenanceEnabled=false,maintenanceBody=maintenancePayloads[0];
const requests = [];
let scenario = cases[0];
const server = createServer(async (req,res)=>{
  requests.push({method:req.method,path:req.url,cookie:req.headers.cookie,auth:req.headers.authorization});
  res.setHeader("Cache-Control","no-store");
  res.setHeader("X-Content-Type-Options","nosniff");
  res.setHeader("Content-Security-Policy",csp+"; frame-ancestors 'none'");
  if(maintenanceEnabled&&(req.url==="/maintenance-fixture"||req.url==="/maintenance-fixture/state")){
    if(req.method!=="GET"||req.headers.cookie||req.headers.authorization){res.writeHead(405);res.end();return;}
    if(req.url==="/maintenance-fixture"){
      res.writeHead(200,{"Content-Type":"text/html; charset=utf-8","Content-Security-Policy":maintenanceCsp,"Content-Length":maintenanceHtml.length});res.end(maintenanceHtml);
    }else{
      if(maintenanceBody===null){res.writeHead(404,{"Content-Length":"0"});res.end();return;}
      res.writeHead(200,{"Content-Type":"application/json","Content-Length":Buffer.byteLength(maintenanceBody)});res.end(maintenanceBody);
    }
    return;
  }
  if(diagnosticEnabled&&(req.url==="/diagnostics-fixture"||req.url==="/diagnostics-fixture/state")){
    if(req.method!=="GET"||req.headers.cookie||req.headers.authorization){res.writeHead(405);res.end();return;}
    if(req.url==="/diagnostics-fixture"){
      res.writeHead(200,{"Content-Type":"text/html; charset=utf-8","Content-Security-Policy":diagnosticCsp,"Content-Length":diagnosticHtml.length});res.end(diagnosticHtml);
    }else{
      if(diagnosticBody===null){res.writeHead(404,{"Content-Length":"0"});res.end();return;}
      res.writeHead(200,{"Content-Type":"application/json","Content-Length":Buffer.byteLength(diagnosticBody)});res.end(diagnosticBody);
    }
    return;
  }
  if(printerEnabled&&(req.url==="/printer-fixture"||req.url==="/printer-fixture/state")){
    if(req.method!=="GET"||req.headers.cookie||req.headers.authorization){res.writeHead(405);res.end();return;}
    if(req.url==="/printer-fixture"){
      res.writeHead(200,{"Content-Type":"text/html; charset=utf-8","Content-Security-Policy":printerCsp,"Content-Length":printerHtml.length});res.end(printerHtml);
    }else{
      if(printerBody===null){res.writeHead(404,{"Content-Length":"0"});res.end();return;}
      res.writeHead(200,{"Content-Type":"application/json","Content-Length":Buffer.byteLength(printerBody)});res.end(printerBody);
    }
    return;
  }
  if(wifiEnabled&&(req.url==="/wifi-fixture"||req.url==="/wifi-fixture/state")){
    if(req.method!=="GET"||req.headers.cookie||req.headers.authorization){res.writeHead(405);res.end();return;}
    if(req.url==="/wifi-fixture"){
      res.writeHead(200,{"Content-Type":"text/html; charset=utf-8","Content-Security-Policy":wifiCsp,"Content-Length":wifiHtml.length});res.end(wifiHtml);
    }else{
      if(wifiBody===null){res.writeHead(404,{"Content-Length":0});res.end();return;}
      res.writeHead(200,{"Content-Type":"application/json","Content-Length":Buffer.byteLength(wifiBody)});res.end(wifiBody);
    }
    return;
  }
  if(req.url==="/preferences"&&prefEnabled){
    const refuse=()=>{res.writeHead(400,{"Content-Length":"0"});res.end()};
    try{
      if(req.headers.cookie||req.headers.authorization||req.headers.host!=="127.0.0.1:"+server.address().port)return refuse();
      let command="read";
      if(req.method==="POST"){
        if(req.headers.origin!=="http://127.0.0.1:"+server.address().port||req.headers["content-type"]!=="application/json")return refuse();
        let body="";for await(const chunk of req){body+=chunk.toString("utf8");if(Buffer.byteLength(body)>80)return refuse();}
        let v;try{v=JSON.parse(body)}catch{return refuse()}
        if(!v||JSON.stringify(v)!==body||Object.keys(v).join()!=="generation,detail"||!Number.isSafeInteger(v.generation)||v.generation<1||v.generation>9007199254740990||!Number.isInteger(v.detail)||v.detail<0||v.detail>3)return refuse();
        command="save "+v.generation+" "+v.detail;
      }else if(req.method!=="GET")return refuse();
      // One-shot contradictory wire response, never passed to the NVS owner.
      // Bound to the expected request so a missing/wrong browser action fails.
      if(prefWire){
        const wire=prefWire;prefWire=null;assert.equal(command,wire.command);
        const body=JSON.stringify(wire.body);
        res.writeHead(200,{"Content-Type":"application/json","Content-Length":Buffer.byteLength(body)});res.end(body);return;
      }
      const fault=prefFault;prefFault="";
      const body=await preferenceCommand(["unavailable","wrong_domain","corrupt_schema","short_record","long_record","foreign_magic","zero_generation","disabled_detail"].includes(fault)?fault:(fault?fault+" ":"")+command);
      res.writeHead(200,{"Content-Type":"application/json","Content-Length":Buffer.byteLength(body)});res.end(body);
    }catch(e){fixtureErrors.push(String(e));if(!res.headersSent)res.writeHead(503);res.end();}
    return;
  }
  if (req.method !== "GET" && req.method !== "HEAD") {
    res.writeHead(405,{"Allow":"GET, HEAD","Content-Length":"0"});res.end();return;
  }
  if (req.url === "/status") {
    let item=scenario;
    if(req.method==="GET"&&item.owner&&!item.delay&&item.status===200&&item.cache==="no-store"){
      try{item={...item,body:await ownerResponse(item)};}catch(e){fixtureErrors.push(String(e));if(!res.destroyed){res.writeHead(503);res.end();}return;}
    }
    const send=()=>{
      if(res.destroyed)return;
      if(item.cache===null)res.removeHeader("Cache-Control");
      res.writeHead(item.status,headersFor(item));
      if(req.method==="HEAD"||item.body===null){res.end();return;}
      if(item.stream){const bytes=Buffer.from(item.body);res.write(bytes.subarray(0,200));res.end(bytes.subarray(200));}
      else res.end(item.body);
    };
    if(item.delay){const timer=setTimeout(send,item.delay);res.once("close",()=>clearTimeout(timer));}
    else send();
    return;
  }
  const file=files.get(req.url)||((prefEnabled&&req.url==="/?preferences=fixture")?files.get("/"):null);
  if(!file){res.writeHead(404,{"Content-Length":"0"});res.end();return;}
  res.writeHead(200,{"Content-Type":file.type,"Content-Encoding":"gzip","Content-Length":file.bytes.length});
  res.end(req.method==="HEAD"?undefined:file.bytes);
});
await new Promise((resolve,reject)=>{server.once("error",reject);server.listen(0,"127.0.0.1",resolve);});
const origin = "http://127.0.0.1:"+server.address().port;
const profile = await mkdtemp(join(tmpdir(),"thermion-browser-"));
const executable=process.env.CHROME_BIN || "/usr/bin/google-chrome";
let child, exit, socket, stderr="";
const pending = new Map();
let serial=0;
let session;
const pageRequests=[];
function failPending(error){for(const p of pending.values()){clearTimeout(p.timer);p.reject(error);}pending.clear();}
function call(method,params={},sessionId){
  return new Promise((resolve,reject)=>{
    const id=++serial;
    const timer=setTimeout(()=>{pending.delete(id);reject(new Error("CDP timeout "+method));},8000);
    pending.set(id,{resolve,reject,timer});
    const msg={id,method,params};
    if(sessionId)msg.sessionId=sessionId;
    try { socket.send(JSON.stringify(msg)); }
    catch(error){clearTimeout(timer);pending.delete(id);reject(error);}
  });
}
async function evaluate(expression){
  const r=await call("Runtime.evaluate",{expression,returnByValue:true,awaitPromise:true},session);
  assert(!r.exceptionDetails, "browser evaluation failed: "+JSON.stringify(r.exceptionDetails));
  return r.result.value;
}
async function until(fn,label,ms=6000){
  const end=Date.now()+ms;
  while(Date.now()<end){const value=await fn();if(value)return value;await delay(25);}
  throw new Error("timeout: "+label);
}
const snapshot = () => evaluate(`(() => {
  const ids=["summary","detail","thermal","thermal-detail","stop","temperature","sensor","outputs","network","transport","preview","board","display","printer","printer-detail","physical","schema","profile","device-identity","firmware","config-identity","ram","cpu","uptime"];
  const values=Object.fromEntries(ids.map(id=>[id,document.getElementById(id).textContent]));
  const visible=ids.every(id=>{const el=document.getElementById(id);const r=el.getBoundingClientRect(),s=getComputedStyle(el);return r.width>0&&r.height>0&&s.visibility==="visible"&&s.display!=="none";});
  return {state:document.getElementById("status").dataset.state,values,visible,
    controls:Array.from(document.querySelectorAll("button,input,select,textarea,a[href],form,[contenteditable]")).map(e=>e.id),
    elements:document.querySelectorAll("img,iframe,object,embed").length,
    logo:(()=>{const i=document.getElementById("brand-logo"),r=i.getBoundingClientRect();return {complete:i.complete,naturalWidth:i.naturalWidth,naturalHeight:i.naturalHeight,visible:r.width>0&&r.height>0,icon:document.getElementById("brand-icon").href===i.src}})(),
    history:document.getElementById("history").textContent,
    contrast:(()=>{const lin=n=>{n/=255;return n<=.04045?n/12.92:((n+.055)/1.055)**2.4};const lum=c=>c.match(/\\d+/g).slice(0,3).map(Number).map(lin).reduce((a,n,i)=>a+n*[.2126,.7152,.0722][i],0);return [".note",".value",".disabled","nav a[aria-current]"].map(q=>{let e=document.querySelector(q),f=lum(getComputedStyle(e).color),b;for(let n=e;n;n=n.parentElement){let c=getComputedStyle(n).backgroundColor;if(c!=="rgba(0, 0, 0, 0)"){b=lum(c);break}}return (Math.max(f,b)+.05)/(Math.min(f,b)+.05)})})(),
    width:document.documentElement.scrollWidth,viewport:window.innerWidth,
    statusRole:document.getElementById("status").getAttribute("role"),
    nav:Array.from(document.querySelectorAll("nav a")).map(a=>({id:a.id,hash:a.hash,current:a.getAttribute("aria-current")})),
    settingsText:document.getElementById("settings").textContent,
    settingsControls:document.getElementById("settings").querySelectorAll("input,select,textarea,button,a[href],form,[contenteditable]").length};
})()`);

const palettePath="../../../../assets/branding/palette.json";
const paletteBytes=await readFile(new URL(palettePath,import.meta.url));
const palette=JSON.parse(paletteBytes);
const roles=[["--bg","dark_anthracite"],["--deep","deep_background"],["--cyan","turquoise"],["--heat","thermal_orange"],["--amber","thermal_amber"],["--silver","silver"],["--ti","titanium"]];
const expectedPalette=roles.map(([,name])=>palette.colors.find(c=>c.name===name).hex.toLowerCase());
const rgb=hex=>"rgb("+[1,3,5].map(i=>parseInt(hex.slice(i,i+2),16)).join(", ")+")";
const premiumLayouts=[];
async function premiumLayout(page,width,selected=false){
  const result=await evaluate(`(()=>{const root=getComputedStyle(document.documentElement),cs=q=>getComputedStyle(document.querySelector(q)),rect=e=>{const r=e.getBoundingClientRect();return {x:r.x,y:r.y,w:r.width,h:r.height}};
  const cards=[...document.querySelectorAll(".grid>.card")].map(rect), button=document.getElementById("refresh");
  const primary=document.querySelector("main>section[aria-live],.grid>.card:first-child");
  return {viewport:innerWidth,scroll:document.documentElement.scrollWidth,palette:${JSON.stringify(roles.map(x=>x[0]))}.map(x=>root.getPropertyValue(x).trim().toLowerCase()),
    bg:root.backgroundColor,fg:root.color,buttonBg:getComputedStyle(button).backgroundColor,buttonFg:getComputedStyle(button).color,buttonHeight:button.getBoundingClientRect().height,
    heat:primary&&getComputedStyle(primary).borderTopColor,
    selectedRoles:${selected}?[cs("aside").backgroundColor,cs(".grid>.card:first-child").borderTopColor,cs(".grid>.card:nth-child(3)").borderTopColor,cs(".grid>.card:nth-child(5)").borderTopColor,cs("aside").borderRightColor]:null,
    tagline:document.querySelector(".brand small")?.textContent||null,cards};
  })()`);
  assert.equal(result.viewport,width,"premium viewport");
  assert(result.scroll<=width,"premium horizontal overflow: "+page+" "+width);
  assert.deepEqual(result.palette,expectedPalette,"palette tokens "+page);
  assert.equal(result.bg,rgb(expectedPalette[0]));assert.equal(result.fg,rgb(expectedPalette[5]));
  assert.equal(result.buttonBg,rgb(expectedPalette[2]));assert.equal(result.buttonFg,rgb(expectedPalette[1]));
  assert(result.buttonHeight>=44,"usable refresh target");
  assert.equal(result.heat,rgb(expectedPalette[3]),"thermal accent");
  for(let i=0;i<result.cards.length;i++)for(let j=i+1;j<result.cards.length;j++){
    const a=result.cards[i],b=result.cards[j];assert(a.x+a.w<=b.x+.5||b.x+b.w<=a.x+.5||a.y+a.h<=b.y+.5||b.y+b.h<=a.y+.5,"card overlap "+page);
  }
  if(selected){
    assert.deepEqual(result.selectedRoles,[rgb(expectedPalette[1]),rgb(expectedPalette[3]),rgb(expectedPalette[2]),rgb(expectedPalette[4]),rgb(expectedPalette[6])],"applied brand roles");
    assert.equal(result.tagline,"PRECISION THERMAL INTELLIGENCE");
    assert.equal(result.cards.length,6);
    if(width>=768)assert(result.cards[0].w>result.cards[1].w,"thermal hierarchy");
    else if(width===390){assert(result.cards[0].w>result.cards[1].w&&Math.abs(result.cards[0].w-result.cards[5].w)<1,"mobile hero and printer fill row");}
    else assert(result.cards.every(c=>Math.abs(c.w-result.cards[0].w)<1),"narrow single column");
  }
  premiumLayouts.push({page,width,palette:result.palette,bg:result.bg,fg:result.fg,button:result.buttonBg,heat:result.heat,roles:result.selectedRoles,overflow:false,card_overlap:false});
}
async function premiumFixture(page){
  await premiumLayout(page,390);
  await call("Emulation.setDeviceMetricsOverride",{width:1280,height:900,deviceScaleFactor:1,mobile:false},session);
  try{await premiumLayout(page,1280);}
  finally{await call("Emulation.setDeviceMetricsOverride",{width:390,height:844,deviceScaleFactor:1,mobile:true},session);}
}

const click = () => evaluate('document.getElementById("refresh").click(); document.getElementById("status").dataset.state');
const count = ()=>requests.filter(x=>x.method==="GET"&&x.path==="/status").length;
const expected = {
  observed:["Mock engelleme gözlendi","Mock engelleme gözlendi","Gömülü önizleme"],
  unavailable:["Termal kanıt kullanılamıyor","Kullanılamıyor","Kullanılamıyor"],
  stale:["Önceki kanıt geçersiz","Geçersizleşmiş kanıt","Kullanılamıyor"],
  missing:["Durum verisi eksik","Bilinmiyor","Bilinmiyor"],
  invalid:["Geçersiz durum verisi","Bilinmiyor","Bilinmiyor"],
  loading:["Veri bekleniyor","Bilinmiyor","Bilinmiyor"],
  expired:["Yanıt süresi doldu","Bilinmiyor","Bilinmiyor"],
};
function checkVisual(s,state){
  assert.equal(s.state,state);
  assert.deepEqual([s.values.summary,s.values.thermal,s.values.preview],expected[state]);
  assert.equal(s.values.temperature,"Ölçüm yok");
  assert.equal(s.values.physical,"Fiziksel kabul: doğrulanmadı.");
  assert(s.visible&&s.width<=s.viewport,"hidden or overflowing fields");
  assert.deepEqual(s.controls,["nav-overview","nav-identity","nav-diagnostics","nav-settings","refresh"],"unexpected control or command affordance");
  assert.deepEqual(s.nav.map(n=>n.hash),["#overview","#identity","#diagnostics","#settings"],"section navigation");
  assert.equal(s.settingsControls,0,"settings must be read-only");
  assert(s.settingsText.includes("Kullanılamıyor")&&s.settingsText.includes("Bu panelde sunulmuyor"),"settings availability missing");
  for(const id of ["device-identity","firmware","config-identity","uptime"])assert.equal(s.values[id],"Bilinmiyor","invented identity");
  for(const id of ["ram","cpu"])assert.equal(s.values[id],"Ölçüm yok","invented resource measurement");
  assert.equal(s.elements,1,"only approved emblem may render");
  assert(s.logo.complete&&s.logo.visible&&s.logo.icon&&s.logo.naturalWidth===brandMeta.width&&s.logo.naturalHeight===brandMeta.height,"actual logo/favicon decode");
  assert(s.contrast.every(c=>c>=4.5),"contrast below WCAG AA for text: "+s.contrast);
  assert(s.history.split(" · ").length<=3,"history exceeded session bound");
  assert.equal(s.statusRole,"status");
  if(["observed","unavailable","stale"].includes(state)){
    assert.equal(s.values.stop,"Mock STOP etkin");
    assert.equal(s.values.outputs,"Gözlenmedi");
    assert.equal(s.values.network,"Yapılandırılmadı");
    assert.equal(s.values.transport,"API ve taşıma kullanılamıyor; harici güven onaylanmadı.");
    assert.equal(s.values.board,"Doğrulanmamış kart");
    assert.equal(s.values.display,"Yerel ekran devre dışı.");
    assert.equal(s.values.printer,"Yapılandırılmadı");
    assert.equal(s.values["printer-detail"],"Sağlayıcı seçilmedi; kimlik, ilerleme ve ölçüm yok.");
    assert.equal(s.values.schema,"1 · Yerel örnek");
    assert.equal(s.values.profile,"Yapılandırılmamış test profili");
  }else {
    for(const id of ["stop","outputs","network","board","printer","schema","profile"])assert.equal(s.values[id],"Bilinmiyor");
    assert.equal(s.values["printer-detail"],"Kimlik ve bilgi yok.");
    assert.equal(s.values.transport,"Bağlantı kanıtı yok.");
  }
  if(state!=="observed")assert(!Object.values(s.values).includes("Mock engelleme gözlendi"));
}
async function navigation(label){
  const before=count();
  for(const section of ["identity","diagnostics","settings","overview"]){
    await evaluate(`document.getElementById("nav-${section}").click(); true`);
    const selected=await until(async()=>await evaluate(`location.hash==="#${section}" && document.getElementById("nav-${section}").getAttribute("aria-current")==="location" && document.querySelectorAll("nav [aria-current]").length===1`),label+" "+section);
    assert(selected);
    const target=await evaluate(`(() => {const s=document.getElementById("${section}");const r=s.getBoundingClientRect();return r.width>0&&r.height>0&&getComputedStyle(s).visibility==="visible"&&r.top<innerHeight&&r.bottom>0})()`);
    assert(target,"navigation did not reach section "+section);
  }
  assert.equal(count(),before,"navigation made a status request");
  console.log("THERMION_BROWSER_STATUS_CASE "+label+" readonly PASS");
}
async function show(item,quiet=false){
  const before=count();scenario=item;
  assert.equal(await click(),"loading");
  await until(()=>count()>before,item.name+" request");
  const s=await until(async()=>{const value=await snapshot();return value.state===item.state?value:null;},item.name);
  checkVisual(s,item.state);
  if(!quiet)console.log("THERMION_BROWSER_STATUS_CASE "+item.name+" "+item.state+" PASS");
}
try {
  child=spawn(executable,["--headless=new","--no-sandbox","--disable-dev-shm-usage",
    "--remote-debugging-port=0","--remote-debugging-address=127.0.0.1","--no-first-run","--no-default-browser-check",
    "--disable-background-networking","--disable-component-update","--disable-sync","--disable-extensions",
    "--no-proxy-server","--host-resolver-rules=MAP * ~NOTFOUND, EXCLUDE 127.0.0.1",
    "--user-data-dir="+profile,"about:blank"],{stdio:["ignore","ignore","pipe"]});
  exit=new Promise(resolve=>{child.once("exit",resolve);child.once("error",resolve);});
  child.on("error",e=>failPending(e));
  child.on("exit",()=>failPending(new Error("Chrome exited: "+stderr)));
  child.stderr.on("data",b=>{stderr=(stderr+b.toString()).slice(-4000);});
  // Chrome's temporary profile supplies the dynamically assigned local
  // DevTools endpoint. No globally exposed debug port or fixed-port race.
  const endpoint=await until(async()=>{
    if(child.exitCode!==null)throw new Error("Chrome exited during startup: "+stderr);
    try {
      const [port,path]=(await readFile(join(profile,"DevToolsActivePort"),"utf8")).trim().split(/\r?\n/);
      assert(/^\d+$/.test(port)&&Number(port)>0&&Number(port)<=65535);
      assert(/^\/devtools\/browser\/[a-f0-9-]+$/i.test(path));
      return "ws://127.0.0.1:"+port+path;
    } catch(e) { if(e.code==="ENOENT")return null;throw e; }
  },"Chrome local DevTools startup",18000);
  socket=new WebSocket(endpoint);
  await new Promise((resolve,reject)=>{
    const timer=setTimeout(()=>reject(new Error("Chrome DevTools websocket open timeout: "+stderr)),8000);
    socket.addEventListener("open",()=>{clearTimeout(timer);resolve();},{once:true});
    socket.addEventListener("error",()=>{clearTimeout(timer);reject(new Error("Chrome DevTools websocket failed: "+stderr));},{once:true});
  });
  socket.addEventListener("error",()=>failPending(new Error("Chrome DevTools websocket error: "+stderr)));
  socket.addEventListener("close",()=>failPending(new Error("Chrome DevTools websocket closed")));
  socket.addEventListener("message",event=>{
    const packet=JSON.parse(event.data);
    if(packet.id){
      const p=pending.get(packet.id);if(!p)return;pending.delete(packet.id);clearTimeout(p.timer);
      if(packet.error)p.reject(new Error(JSON.stringify(packet.error)));else p.resolve(packet.result);
    }else if(packet.method==="Network.requestWillBeSent"&&packet.sessionId===session){
      pageRequests.push({url:packet.params.request.url,method:packet.params.request.method});
    }
  });
  const version=await call("Browser.getVersion");
  assert(/Chrome\//.test(version.product),"real Chromium browser required");
  const target=await call("Target.createTarget",{url:"about:blank"});
  session=(await call("Target.attachToTarget",{targetId:target.targetId,flatten:true})).sessionId;
  await call("Target.activateTarget",{targetId:target.targetId});
  await call("Page.enable",{},session);
  await call("Runtime.enable",{},session);
  await call("Network.enable",{},session);
  await call("Emulation.setDeviceMetricsOverride",{width:1280,height:900,deviceScaleFactor:1,mobile:false},session);
  await call("Page.navigate",{url:origin+"/"},session);
  await until(async()=>{try{return await evaluate('document.getElementById("physical") !== null')}catch{return false;}}, "page");
  // Initial load may complete before the DOM observation; assert the
  // real request count and rendered state instead of triggering another.
  await until(()=>count()===1,"initial status request");
  checkVisual(await until(async()=>{const s=await snapshot();return s.state==="observed"?s:null;},"observed"),"observed");
  console.log("THERMION_BROWSER_STATUS_CASE observed observed PASS");
  await premiumLayout("selected",1280,true);
  await navigation("desktop_navigation");
  // Keyboard activation, not a scripted click: the safe user action reaches a
  // new SDK owner. Focus indicator must be visible, browser renders outcome.
  await evaluate('document.getElementById("nav-settings").focus();true');
  await call("Input.dispatchKeyEvent",{type:"keyDown",key:"Tab",code:"Tab",windowsVirtualKeyCode:9},session);
  await call("Input.dispatchKeyEvent",{type:"keyUp",key:"Tab",code:"Tab",windowsVirtualKeyCode:9},session);
  assert(await evaluate('document.activeElement.id==="refresh" && getComputedStyle(document.activeElement).outlineStyle!=="none"'));
  const previousOwners=ownerOutcomes.length,previousRequests=count();scenario=cases[0];
  // Use Chromium's native Space activation (button click on keyup). Record
  // trusted browser events; no script click or synthetic success fallback.
  await evaluate('window.fixtureKeys=[]; const b=document.getElementById("refresh"); for(const t of ["keydown","keyup","click"])b.addEventListener(t,e=>fixtureKeys.push({type:e.type,trusted:e.isTrusted,key:e.key||""}));true');
  const space={key:" ",code:"Space",windowsVirtualKeyCode:32,nativeVirtualKeyCode:32};
  await call("Input.dispatchKeyEvent",{type:"keyDown",...space,text:" ",unmodifiedText:" "},session);
  await call("Input.dispatchKeyEvent",{type:"keyUp",...space},session);
  const keys=await evaluate('window.fixtureKeys');
  assert(keys.some(e=>e.type==="click"&&e.trusted),"native keyboard activation: "+JSON.stringify(keys));
  await until(()=>{assert.deepEqual(fixtureErrors,[],"keyboard owner fixture refusal");return count()>previousRequests;},"keyboard status request");
  await until(()=>{assert.deepEqual(fixtureErrors,[],"keyboard owner fixture refusal");return ownerOutcomes.length>previousOwners;},"keyboard owner read");
  checkVisual(await until(async()=>{const s=await snapshot();return s.state==="observed"?s:null;},"keyboard owner render"),"observed");
  assert.equal(count(),previousRequests+1,"keyboard read count");assert.equal(ownerOutcomes.length,previousOwners+1,"keyboard owner count");
  console.log("THERMION_BROWSER_STATUS_CASE keyboard_owner_refresh observed PASS");
  for(const item of cases.slice(1)) {
    // Establish observed data before negative cases to prove that stale
    // display is actually cleared, not merely an initially empty screen.
    if(["missing","invalid"].includes(item.state)){
      scenario=cases[0];assert.equal(await click(),"loading");
      checkVisual(await until(async()=>{const s=await snapshot();return s.state==="observed"?s:null;},"observed precondition"),"observed");
    }
    await show(item);
  }
  // Palette/geometry at tablet and narrow-phone widths, without additional status requests.
  for(const [width,height] of [[768,1024],[320,700]]){
    await call("Emulation.setDeviceMetricsOverride",{width,height,deviceScaleFactor:1,mobile:true},session);await premiumLayout("selected",width,true);
  }
  // Mobile viewport: verify real CSS sizing and all fields visible.
  await call("Emulation.setDeviceMetricsOverride",{width:390,height:844,deviceScaleFactor:1,mobile:true},session);
  await premiumLayout("selected",390,true);
  await show({...cases[2],name:"mobile"});
  await navigation("mobile_navigation");
  // Delayed old response must never overwrite a newer response.
  const before=count();
  scenario={...cases[0],delay:1200};assert.equal(await click(),"loading");
  await until(()=>count()>before,"delayed request");
  checkVisual(await snapshot(),"loading");
  await show(cases[2],true);await delay(1400);checkVisual(await snapshot(),"stale");
  console.log("THERMION_BROWSER_STATUS_CASE superseded_response stale PASS");
  const timeoutCase=make("timeout",observed,"missing",{delay:2600});
  await show(timeoutCase);
  // A valid local response is a bounded display snapshot, not a
  // measurement lease. Expire without an automatic request.
  await show(cases[0],true);
  let lifecycleCount=count();
  checkVisual(await until(async()=>{const s=await snapshot();return s.state==="expired"?s:null;},"display lease expiry",11000),"expired");
  assert.equal(count(),lifecycleCount,"expiry polled the status route");
  console.log("THERMION_BROWSER_STATUS_CASE display_lease_expiry expired PASS");
  // Dispatch explicit fixture lifecycle events through the actual DOM.
  // A late response after loss must not resurrect any accepted fields.
  scenario={...cases[0],delay:1200};assert.equal(await click(),"loading");
  await until(()=>count()>lifecycleCount,"offline in-flight request");
  lifecycleCount=count();
  await evaluate('window.dispatchEvent(new Event("offline")); true');
  checkVisual(await snapshot(),"expired");
  await delay(1400);checkVisual(await snapshot(),"expired");
  assert.equal(count(),lifecycleCount,"offline caused retry");
  await show(cases[0],true);
  console.log("THERMION_BROWSER_STATUS_CASE offline_inflight_clear expired PASS");
  lifecycleCount=count();
  await evaluate('Object.defineProperty(document,"hidden",{value:true,configurable:true});document.dispatchEvent(new Event("visibilitychange")); true');
  checkVisual(await snapshot(),"expired");
  assert.equal(await click(),"expired","hidden refresh must refuse");
  await delay(100);assert.equal(count(),lifecycleCount,"hidden refresh made a request");
  await evaluate('delete document.hidden;document.dispatchEvent(new Event("visibilitychange")); true');
  checkVisual(await snapshot(),"expired");
  await show(cases[0],true);
  console.log("THERMION_BROWSER_STATUS_CASE hidden_snapshot_clear expired PASS");
  lifecycleCount=count();
  await evaluate('window.dispatchEvent(new PageTransitionEvent("pagehide",{persisted:true})); true');
  checkVisual(await snapshot(),"expired");
  assert.equal(count(),lifecycleCount,"pagehide made a request");
  scenario=cases[2];
  await evaluate('window.dispatchEvent(new PageTransitionEvent("pageshow",{persisted:true})); true');
  await until(()=>count()===lifecycleCount+1,"restored page request");
  checkVisual(await until(async()=>{const s=await snapshot();return s.state==="stale"?s:null;},"restored stale projection"),"stale");
  console.log("THERMION_BROWSER_STATUS_CASE restored_page_refetch stale PASS");
  // Test fixture's method boundary; HEAD is metadata-only, POST denied.
  scenario=cases[0];
  const head=await fetch(origin+"/status",{method:"HEAD"});
  assert.equal(head.status,200);assert.equal(head.headers.get("content-length"),String(Buffer.byteLength(observed)));assert.equal(await head.text(),"");
  const post=await fetch(origin+"/status",{method:"POST",body:"heat"});
  assert.equal(post.status,405);assert.equal(await post.text(),"");
  assert(requests.every(r=>!r.cookie&&!r.auth),"credential transmitted");
  assert(pageRequests.some(r=>r.url===origin+"/status"&&r.method==="GET"),"browser status request not observed");
  assert(pageRequests.every(r=>(r.url.startsWith(origin+"/")||r.url===brandUri)&&r.method==="GET"),"foreign browser request or method");
  assert(requests.every(r=>files.has(r.path)||r.path==="/status"||r.path==="/favicon.ico"),"unexpected requested route");
  console.log("THERMION_BROWSER_STATUS_CASE method_boundary readonly PASS");
  // PF02: actual SDK NVS owner, local panel and real Chromium. Existing
  // PF01 status assertions above ran with no preference route or controls.
  await startPrefs();prefEnabled=true;scenario=cases[0];
  await call("Page.navigate",{url:origin+"/?preferences=fixture#settings"},session);
  await until(async()=>{try{return await evaluate('!!document.getElementById("pread")')}catch{return false;}},"preference controls");
  const pref=()=>evaluate(`({state:document.getElementById("pstate").textContent,value:document.getElementById("pref").textContent,disabled:document.getElementById("psave").disabled,width:document.documentElement.scrollWidth,viewport:innerWidth})`);
  async function turn(label,operation,expected,accepted,durable,notified,generation,detail,disabled,trace=true){
    const before=prefOutcomes.length;
    if(typeof operation==="function")await operation();else await evaluate(operation);
    await until(()=>{assert.deepEqual(fixtureErrors,[],label+" fixture refusal");return prefOutcomes.length===before+1;},label+" owner result");
    await until(async()=>{const v=await pref();return v.state.includes("Kabul")&&v.disabled===disabled?v:null;},label+" rendering");
    const result=prefOutcomes.at(-1);
    assert.deepEqual([result.state,result.accepted,result.durable,result.notified,result.generation,result.detail],[expected,accepted,durable,notified,generation,detail],label);
    const ui=await pref();
    assert.equal(ui.value,durable?"Sürüm "+generation+" · Ayrıntı "+detail:"Kullanılamıyor",label+" web/local snapshot");
    assert(ui.state.includes("Kabul "+Number(accepted)+" / Kalıcı "+Number(durable)+" / Bildirim "+Number(notified)),label+" separate outcomes");
    assert(ui.width<=ui.viewport,label+" mobile overflow");
    if(trace)console.log("THERMION_BROWSER_PREFERENCE_CASE "+label+" PASS");
  }
  const load='document.getElementById("pread").click()';
  const save=n=>`document.getElementById("pdetail").value=${n};document.getElementById("psave").click()`;
  await turn("initial",load,"loaded",false,true,true,1,1,false);
  await turn("commit",save(2),"committed",true,true,true,2,2,false);
  await turn("restart",load,"loaded",false,true,true,2,2,false);
  await turn("unchanged",save(2),"unchanged",true,true,true,2,2,false);
  const local=JSON.parse(await preferenceCommand("save 2 3"));
  assert.equal(local.state,"committed");assert.equal(local.generation,3);
  await turn("stale",save(1),"stale_generation",false,false,false,null,null,true);
  await turn("local_parity",load,"loaded",false,true,true,3,3,false);
  prefFault="before";await turn("interrupted_before",save(2),"uncertain",true,false,false,null,null,true);
  await turn("before_restart",load,"loaded",false,true,true,3,3,false);
  prefFault="after";await turn("interrupted_after",save(2),"uncertain",true,false,false,null,null,true);
  await turn("after_restart",load,"loaded",false,true,true,4,2,false);
  prefFault="lost";await turn("lost_notification",save(1),"committed",true,true,false,5,1,true);
  await turn("notification_recovery",load,"loaded",false,true,true,5,1,false);
  const invalid=JSON.parse(await preferenceCommand("save 5 9"));
  assert.equal(invalid.state,"invalid_preferences");assert.equal(invalid.accepted,false);assert.equal(invalid.durable,false);
  console.log("THERMION_BROWSER_PREFERENCE_CASE invalid_owner PASS");
  prefFault="unavailable";await turn("unavailable",load,"unavailable",false,false,false,null,null,true);
  await turn("reopen_after_unavailable",load,"loaded",false,true,true,5,1,false);
  const bad=await evaluate(`fetch("/preferences",{method:"POST",headers:{"Content-Type":"application/json"},body:'{"generation":5,"detail":1,"heater":true}'}).then(r=>r.status)`);
  assert.equal(bad,400);assert.equal(prefOutcomes.at(-1).generation,5);
  console.log("THERMION_BROWSER_PREFERENCE_CASE invalid_wire PASS");
  prefFault="wrong_domain";await turn("foreign_domain",load,"unavailable",false,false,false,null,null,true);
  await turn("domain_recovery",load,"loaded",false,true,true,5,1,false);
  // S15: owner-confirmed snapshot before each one-shot contradictory response.
  // Only recovery GETs reach the actual SDK owner; rejected saves cannot
  // mutate its store. Retain the 20 baseline and five compatibility outcomes.
  const truthStart=prefOutcomes.length,truthOutcomes=[];
  const wireBody=(state,accepted,generation,detail)=>({schema:1,scope:"sdk_nvs_fixture",state,accepted,durable:true,notified:true,generation,detail});
  const truthCases=[
    ["get_claims_commit",load,"read",wireBody("committed",true,6,2)],
    ["commit_wrong_generation",save(2),"save 5 2",wireBody("committed",true,7,2)],
    ["commit_wrong_detail",save(2)+';document.getElementById("pdetail").value=3',"save 5 2",wireBody("committed",true,6,3)],
    ["save_claims_load",save(2),"save 5 2",wireBody("loaded",false,5,1)],
    ["unchanged_wrong_request",save(2),"save 5 2",wireBody("unchanged",true,5,2)],
    ["not_committed_wrong_snapshot",save(2),"save 5 2",wireBody("not_committed",true,5,2)]
  ];
  const keyboardRead=async()=>{
    await evaluate('window.preferenceKeys=[]; const b=document.getElementById("pread");document.getElementById("refresh").focus();b.addEventListener("click",e=>preferenceKeys.push(e.isTrusted),{once:true});true');
    await call("Input.dispatchKeyEvent",{type:"keyDown",key:"Tab",code:"Tab",windowsVirtualKeyCode:9},session);
    await call("Input.dispatchKeyEvent",{type:"keyUp",key:"Tab",code:"Tab",windowsVirtualKeyCode:9},session);
    assert(await evaluate('document.activeElement.id==="pread"&&getComputedStyle(document.activeElement).outlineStyle!=="none"'));
    await call("Input.dispatchKeyEvent",{type:"keyDown",...space,text:" ",unmodifiedText:" "},session);
    await call("Input.dispatchKeyEvent",{type:"keyUp",...space},session);
    assert.deepEqual(await evaluate('window.preferenceKeys'),[true],"trusted preference keyboard read");
  };
  for(const [label,operation,command,body] of truthCases){
    const before=prefOutcomes.length;
    assert.equal((await pref()).value,"Sürüm 5 · Ayrıntı 1");
    prefWire={command,body};
    await evaluate(operation);
    await until(async()=>{const v=await pref();return v.state==="Yanıt geçersiz; okuyun"&&v.disabled?v:null;},label+" refusal");
    const refused=await pref();
    assert.equal(refused.value,"Kullanılamıyor");assert(refused.width<=refused.viewport);
    assert(await evaluate('document.getElementById("pstate").getAttribute("role")==="status"&&!document.getElementById("pread").disabled'));
    assert.equal(prefWire,null);assert.equal(prefOutcomes.length,before);assert.deepEqual(fixtureErrors,[]);
    await turn(label+"_recovery",label==="get_claims_commit"?keyboardRead:load,"loaded",false,true,true,5,1,false,false);
    assert.equal(prefOutcomes.length,before+1);
    truthOutcomes.push({case:label,command,wire:body,refused:true,save_disabled:true,owner_write:false,recovery:prefOutcomes.at(-1),trusted_keyboard_recovery:label==="get_claims_commit"});
    console.log("THERMION_BROWSER_STATE_TRUTH_CASE "+label+" PASS");
  }
  const truthEnd=prefOutcomes.length;
  assert.equal(truthOutcomes.length,6);assert.equal(truthEnd-truthStart,6);
  console.log("THERMION_BROWSER_STATE_TRUTH 6/6 PASS");
  console.log("THERMION_PRODUCT_UI_STATE_TRUTH_EVIDENCE "+JSON.stringify({scope:"SDK_LINUX_BROWSER_FIXTURE_ONLY",cases:6,passed:6,owner_writes:0,keyboard_recovery:true,outcomes:truthOutcomes,actual_device_write:false,operational_control:false}));

  prefFault="corrupt_schema";await turn("invalid_persisted_schema",load,"unavailable",false,false,false,null,null,true);
  await turn("no_automatic_repair",load,"unavailable",false,false,false,null,null,true);
  const baselinePreferenceOutcomes=prefOutcomes.filter((_,i)=>i<truthStart||i>=truthEnd);
  const compatibilityStart=prefOutcomes.length;
  for(const invalidRecord of ["short_record","long_record","foreign_magic","zero_generation","disabled_detail"]){
    prefFault=invalidRecord;await turn("compatibility_"+invalidRecord,load,"unavailable",false,false,false,null,null,true);
  }
  const compatibilityOutcomes=prefOutcomes.slice(compatibilityStart);
  assert.equal(compatibilityOutcomes.length,5);
  await stopPrefs();prefEnabled=false;
  console.log("THERMION_BROWSER_PREFERENCES_COMPATIBILITY 5/5 PASS");
  console.log("THERMION_PRODUCT_PREFERENCES_COMPATIBILITY_EVIDENCE "+JSON.stringify({scope:"SDK_LINUX_EMULATED_NVS_ONLY",cases:5,passed:5,owner_outcomes:compatibilityOutcomes,raw_record_unchanged:true,fault_history_unchanged:true,actual_device_write:false,automatic_repair:false}));
  console.log("THERMION_PRODUCT_PREFERENCES_EVIDENCE "+JSON.stringify({scope:"SDK_LINUX_EMULATED_NVS_ONLY",partition_table:prefPartition,cases:20,passed:20,owner_outcomes:baselinePreferenceOutcomes,owner_restart:"NVS_DEINIT_INIT_AND_FRESH_OWNER_PER_REQUEST",fault_history_unchanged:true,device_write:false,operational_intent:false,selected_listener_registered:false}));
  wifiEnabled=true;
  const wifiStart=requests.length;
  await call("Page.navigate",{url:origin+"/wifi-fixture"},session);
  await until(()=>evaluate('document.body?.dataset.state==="missing_profile"'),"Wi-Fi first read");
  await premiumFixture("wifi");
  const wifiCheck=async (body,expected)=>{
    wifiBody=body;
    await evaluate('document.getElementById("refresh").click()');
    await until(()=>evaluate('document.body.dataset.state==='+JSON.stringify(expected)),expected);
    const view=await evaluate('({state:document.body.dataset.state,link:document.getElementById("link").textContent,ip:document.getElementById("ip").textContent,generation:document.getElementById("generation").textContent,admission:document.getElementById("admission").textContent,trust:document.getElementById("trust").textContent,application:document.getElementById("application").textContent,local:document.getElementById("local").textContent,controls:document.querySelectorAll("form,input,select,textarea,button").length})');
    assert.equal(view.trust,"Not admitted");assert.equal(view.application,"Unavailable");assert.equal(view.controls,1);
    if(expected==="invalid"){
      assert.equal(view.admission,"Not admitted");assert.equal(view.local,"Unavailable");assert.equal(view.generation,"Unavailable");assert.equal(view.ip,"Unavailable");
    }else{
      const v=JSON.parse(body);
      assert.equal(view.admission,v.admission?"Fixture only":"Not admitted");
      assert.equal(view.local,"Available (mock)");
      assert.equal(view.generation,v.profile_generation===null?"Unavailable":String(v.profile_generation));
      assert.equal(view.ip,{observed:"Observed (fixture)",not_observed:"Not observed",unavailable:"Unavailable"}[v.ip]);
      assert.equal(view.link,v.link==="unavailable"?"Unavailable":"Associated");
    }
    console.log("THERMION_BROWSER_WIFI_CASE "+expected+" PASS");
  };
  for(let i=0;i<wifiPayloads.length;i++)await wifiCheck(wifiPayloads[i],expectedWifiStates[i]);
  for(const bad of [null,"{",wifiPayloads[5].replace('"admission":false','"admission":true'),wifiPayloads[6].replace('"trust":"not_admitted"','"trust":"admitted"'),wifiPayloads[6].replace('"schema":1','"schema":2,"schema":1'),wifiPayloads[6]+" ".repeat(512),wifiPayloads[12].replace('"application":"unavailable"','"application":"ready"'),wifiPayloads[23].replace('"profile_generation":4','"profile_generation":3')])await wifiCheck(bad,"invalid");
  assert.equal(await evaluate('fetch("/wifi-fixture/state",{method:"POST",body:"test"}).then(r=>r.status)'),405);
  assert(requests.slice(wifiStart).every(r=>!r.cookie&&!r.auth&&["/wifi-fixture","/wifi-fixture/state","/favicon.ico"].includes(r.path)));
  wifiEnabled=false;
  console.log("THERMION_BROWSER_WIFI 34/34 PASS");
  console.log("THERMION_PRODUCT_WIFI_EVIDENCE "+JSON.stringify({scope:"ACTUAL_SDK_LINUX_OWNER_NVS_AND_CHROMIUM_FIXTURE",sdk_cases:25,browser_cases:34,radio_activated:false,device_write:false,physical_acceptance:false,sdk_payload_sha256:wifiPayloads.map(x=>sha(Buffer.from(x)))}));
  printerEnabled=true;
  const printerStart=requests.length;
  await call("Page.navigate",{url:origin+"/printer-fixture"},session);
  await until(()=>evaluate('document.body?.dataset.state==="unselected"'),"printer first read");
  await premiumFixture("printer");
  const printerCheck=async(body,expected)=>{
    printerBody=body;await evaluate('document.getElementById("refresh").click()');
    await until(()=>evaluate('document.body.dataset.state==='+JSON.stringify(expected)),expected);
    const v=await evaluate('({provider:document.getElementById("provider").textContent,identity:document.getElementById("identity").textContent,activity:document.getElementById("activity").textContent,activityAge:document.getElementById("activity-age").textContent,progress:document.getElementById("progress").textContent,progressAge:document.getElementById("progress-age").textContent,chamber:document.getElementById("chamber").textContent,trust:document.getElementById("trust").textContent,local:document.getElementById("local").textContent,controls:document.querySelectorAll("form,input,select,textarea,button").length})');
    assert.equal(v.trust,"Not admitted");assert.equal(v.chamber,"Unsupported");assert.equal(v.controls,1);
    if(expected==="invalid"){
      for(const k of ["provider","identity","activity","activityAge","progress","progressAge","local"])assert.equal(v[k],"Unavailable");
    }else{
      const d=JSON.parse(body),states={unknown:"Unknown",stale:"Expired",unavailable:"Unavailable"};
      assert.equal(v.local,"Available (mock)");
      assert.equal(v.identity,d.provider===null?"Unavailable":d.fixture_model+" / "+d.fixture_firmware);
      assert.equal(v.provider,d.provider===null?"Unavailable":({bambu:"Bambu",klipper:"Klipper / Moonraker",prusa:"PrusaLink",snapmaker:"Snapmaker"}[d.provider])+" / "+d.dialect);
      assert.equal(v.activity,d.activity_state==="current"?d.activity:states[d.activity_state]);
      assert.equal(v.progress,d.progress_state==="current"?(d.progress_permille/10).toFixed(1)+"%":states[d.progress_state]);
      assert.equal(v.activityAge,d.activity_age_us===null?"Unavailable":d.activity_age_us+" µs");
      assert.equal(v.progressAge,d.progress_age_us===null?"Unavailable":d.progress_age_us+" µs");
    }
    console.log("THERMION_BROWSER_PRINTER_CASE "+(expected==="invalid"?"invalid":JSON.parse(body).provider??"none")+" "+expected+" PASS");
  };
  for(let i=0;i<printerPayloads.length;i++)await printerCheck(printerPayloads[i],expectedPrinterStates[i][1]);
  const knownPrinter=printerPayloads[2];const printerPatch=p=>JSON.stringify({...JSON.parse(knownPrinter),...p});
  for(const bad of [null,"{",printerPatch({fixture_model:999}),printerPatch({progress_permille:1001}),printerPatch({progress_age_us:500001}),printerPatch({trust:"admitted"}),knownPrinter.replace('"schema":1','"schema":2,"schema":1'),knownPrinter+" ".repeat(1024),printerPatch({activity_age_us:JSON.parse(knownPrinter).progress_age_us+1}),printerPatch({activity:"idle"}),printerPatch({chamber:0}),printerPatch({dialect:"prusalink_status"})])await printerCheck(bad,"invalid");
  assert.equal(await evaluate('fetch("/printer-fixture/state",{method:"POST",body:"test"}).then(r=>r.status)'),405);
  assert(requests.slice(printerStart).every(r=>!r.cookie&&!r.auth&&["/printer-fixture","/printer-fixture/state","/favicon.ico"].includes(r.path)));
  printerEnabled=false;
  console.log("THERMION_BROWSER_PRINTER 70/70 PASS");
  console.log("THERMION_PRODUCT_PRINTER_EVIDENCE "+JSON.stringify({scope:"ACTUAL_SDK_LINUX_FOUR_PROVIDER_OWNER_AND_CHROMIUM_FIXTURE",sdk_cases:57,browser_cases:70,provider_families:["bambu","klipper","prusa","snapmaker"],external_peer:false,device_write:false,physical_acceptance:false,sdk_payload_sha256:printerPayloads.map(x=>sha(Buffer.from(x)))}));
  diagnosticEnabled=true;
  const diagnosticStart=requests.length;
  await call("Page.navigate",{url:origin+"/diagnostics-fixture"},session);
  await until(()=>evaluate('document.body?.dataset.state==="unavailable"'),"diagnostics first read");
  await premiumFixture("diagnostic");
  const diagnosticCheck=async(body,expected)=>{
    diagnosticBody=body;await evaluate('document.getElementById("refresh").click()');
    await until(()=>evaluate('document.body.dataset.state==='+JSON.stringify(expected)),expected);
    const v=await evaluate('({events:[...document.querySelectorAll("#events li")].map(e=>e.textContent),loss:document.getElementById("loss").textContent,ram:document.getElementById("ram").textContent,ramAge:document.getElementById("ram-age").textContent,flash:document.getElementById("flash").textContent,cpu:document.getElementById("cpu").textContent,reset:document.getElementById("reset").textContent,history:document.getElementById("history").textContent,controls:document.querySelectorAll("form,input,select,textarea,button").length})');
    assert.equal(v.cpu,"Unavailable");assert.equal(v.controls,1);
    if(expected==="invalid_wire"){
      assert.deepEqual(v.events,[]);assert.equal(v.loss,"Loss unknown");for(const k of ["ram","ramAge","flash","reset","history"])assert.equal(v[k],"Unavailable");
    }else{
      const d=JSON.parse(body),names={unavailable:"Unavailable",stale:"Expired",invalid:"Invalid",current:"Current fixture observation"};
      assert.equal(v.history,names[d.history]);
      assert.deepEqual(v.events,d.events.map(e=>"#"+e.seq+" · "+e.signal+" · mask "+e.reason_mask+" · "+e.age_ticks+" ticks"));
      assert.equal(v.loss,d.history==="current"?d.evicted+" evicted · "+d.rejected+" rejected":"Loss unknown");
      assert.equal(v.ram,d.ram_values?d.ram_values.free_bytes+" B free":names[d.ram]);
      assert.equal(v.ramAge,d.ram_values?d.ram_values.age_us+" µs old · fixture only":"Unavailable");
      assert.equal(v.flash,d.flash_values?d.flash_values.image_bytes+" / "+d.flash_values.slot_bytes+" B":names[d.flash]);
      assert.equal(v.reset,d.reset==="unavailable"?"Unavailable":d.reset+" (fixture)");
    }
    console.log("THERMION_BROWSER_DIAGNOSTICS_CASE "+expected+" PASS");
  };
  for(let i=0;i<10;i++)await diagnosticCheck(diagnosticPayloads[i],expectedDiagnostic[i]);
  const currentDiag=JSON.parse(diagnosticPayloads[1]),mut=p=>JSON.stringify({...currentDiag,...p});
  for(const bad of [null,"{",mut({device_measured:true}),mut({events:[...currentDiag.events,{...currentDiag.events[1],seq:9}]}),mut({ram_values:{...currentDiag.ram_values,minimum_free_bytes:999999}}),mut({flash_values:{...currentDiag.flash_values,remaining_bytes:500}}),diagnosticPayloads[1].replace('"schema":2','"schema":1,"schema":2'),diagnosticPayloads[1]+" ".repeat(4096)])await diagnosticCheck(bad,"invalid_wire");
  assert.equal(await evaluate('fetch("/diagnostics-fixture/state",{method:"POST",body:"test"}).then(r=>r.status)'),405);
  assert(requests.slice(diagnosticStart).every(r=>!r.cookie&&!r.auth&&["/diagnostics-fixture","/diagnostics-fixture/state","/favicon.ico"].includes(r.path)));
  console.log("THERMION_BROWSER_DIAGNOSTICS 19/19 PASS");
  for(let i=10;i<diagnosticPayloads.length;i++)await diagnosticCheck(diagnosticPayloads[i],expectedDiagnostic[i]);
  for(const bad of [mut({reset_age_ticks:101}),mut({history_session:null}),mut({reset:"unavailable"})])await diagnosticCheck(bad,"invalid_wire");
  diagnosticEnabled=false;
  console.log("THERMION_BROWSER_DIAGNOSTICS_HYGIENE 6/6 PASS");
  console.log("THERMION_PRODUCT_DIAGNOSTICS_EVIDENCE "+JSON.stringify({scope:"ACTUAL_SDK_LINUX_BOUNDED_DIAGNOSTIC_OWNER_AND_CHROMIUM_FIXTURE",sdk_cases:13,browser_cases:25,retained_max:8,resource_sample:"GENERATED_STRUCT_FIXTURE_ONLY",cpu_device_measured:false,rf_device_measured:false,installed_flash_observed:false,sdk_payload_sha256:diagnosticPayloads.map(x=>sha(Buffer.from(x)))}));
  maintenanceEnabled=true;
  const maintStart=requests.length;
  await call("Page.navigate",{url:origin+"/maintenance-fixture"},session);
  await until(()=>evaluate('document.body?.dataset.state==="unavailable"'),"maintenance first read");
  await premiumFixture("maintenance");
  const maintenanceCheck=async(body,expected)=>{
    maintenanceBody=body;await evaluate('document.getElementById("refresh").click()');
    await until(()=>evaluate('document.body.dataset.state==='+JSON.stringify(expected)),expected);
    const v=await evaluate('({phase:document.getElementById("phase").textContent,transfer:document.getElementById("transfer").textContent,release:document.getElementById("release").textContent,selection:document.getElementById("selection").textContent,running:document.getElementById("running").textContent,installed:document.getElementById("installed").textContent,secure:document.getElementById("secure").textContent,authorization:document.getElementById("authorization").textContent,recovery:document.getElementById("recovery").textContent,controls:document.querySelectorAll("form,input,select,textarea,button").length})');
    assert.equal(v.installed,"Unknown");assert.equal(v.secure,"Unverified");assert.equal(v.authorization,"Not authorized");assert.equal(v.recovery,"Trusted receipt required");assert.equal(v.controls,1);
    if(expected==="invalid_wire"){assert.equal(v.phase,"Unknown");for(const k of ["transfer","release","selection","running"])assert.equal(v[k],"Not observed");}
    else{const d=JSON.parse(body),labels={idle:"Idle",refused:"Refused",verified_transfer:"Verified transfer / lease held",draining:"Draining",lease_released:"Lease released",drained_released:"Drained and released",selected:"Selection observed",running_pending:"Running pending",running_rejected:"Running rejected",confirmed:"Confirmed fixture boot",rolled_back:"Rollback observed",unknown:"Unknown"};
      assert.equal(v.phase,labels[d.phase]);assert.equal(v.transfer,d.transfer_verified?"Previously verified (fixture)":"Not observed");
      for(const k of ["release","selection","running"])assert.equal(v[k],d[k+"_observed"]?"Observed (fixture)":"Not observed");
    }
    console.log("THERMION_BROWSER_MAINTENANCE_CASE "+expected+" PASS");
  };
  for(let i=0;i<maintenancePayloads.length;i++)await maintenanceCheck(maintenancePayloads[i],expectedMaintenance[i]);
  const maintKnown=JSON.parse(maintenancePayloads[13]),maintPatch=p=>JSON.stringify({...maintKnown,...p});
  for(const bad of [null,"{",maintPatch({write_authorized:true}),maintPatch({installed_image:"forged"}),maintPatch({secure_boot:"verified"}),maintPatch({selection_observed:false}),maintenancePayloads[13].replace('"schema":1','"schema":2,"schema":1'),maintenancePayloads[13]+" ".repeat(2048)])await maintenanceCheck(bad,"invalid_wire");
  assert.equal(await evaluate('fetch("/maintenance-fixture/state",{method:"POST",body:"test"}).then(r=>r.status)'),405);
  assert(requests.slice(maintStart).every(r=>!r.cookie&&!r.auth&&["/maintenance-fixture","/maintenance-fixture/state","/favicon.ico"].includes(r.path)));
  maintenanceEnabled=false;
  console.log("THERMION_BROWSER_MAINTENANCE 26/26 PASS");
  console.log("THERMION_PRODUCT_MAINTENANCE_EVIDENCE "+JSON.stringify({scope:"ACTUAL_SDK_LINUX_EXISTING_MAINTENANCE_OWNER_AND_CHROMIUM_FIXTURE",sdk_cases:17,browser_cases:26,device_write:false,installed_image_observed:false,secure_boot_verified:false,selected_listener_registered:false,sdk_payload_sha256:maintenancePayloads.map(x=>sha(Buffer.from(x)))}));
  assert.deepEqual(fixtureErrors,[],"SDK owner fixture errors");
  assert(["observed","unavailable","stale"].every(x=>ownerOutcomes.some(y=>y.state===x)),"real owner outcome coverage");
  assert.equal(premiumLayouts.length,12,"complete premium layout matrix");
  console.log("THERMION_BROWSER_PREMIUM_UI 12/12 PASS");
  console.log("THERMION_PRODUCT_PREMIUM_UI_EVIDENCE "+JSON.stringify({scope:"ACTUAL_CHROMIUM_EXACT_SELECTED_ASSET_AND_HOST_FIXTURES",cases:12,palette_source_sha256:sha(paletteBytes),token_roles:roles,layouts:premiumLayouts,selected_asset_modified:true,device_listener_registered:false}));
  const total=cases.length+11;
  console.log("THERMION_PRODUCT_UI_EVIDENCE "+JSON.stringify({owner_reads:ownerOutcomes.length,owner_states:[...new Set(ownerOutcomes.map(x=>x.state))],owner_outcomes:ownerOutcomes,packed_sha256:sha(packed),packed_bytes:packed.length,raw_sha256:sha(asset),brand_source_sha256:sha(brandSource),brand_derivative_sha256:sha(brandBytes),logo_decoded:true,favicon_bound:true,keyboard_refresh:true,contrast_aa:true,history_bound:3,local_parity:true,scope:"SDK_LINUX_FIXTURE_ONLY_NO_TARGET_LISTENER"}));
  console.log("THERMION_BROWSER_STATUS_EVIDENCE "+JSON.stringify({
    scope:"ACTUAL_CHROMIUM_LOOPBACK_EXACT_SELECTED_ASSET_READ_ONLY",
    asset_path:"firmware/web_ui/assets/index.html",asset_bytes:asset.length,asset_sha256:createHash("sha256").update(asset).digest("hex"),
    asset_exact:true,navigation_cases:2,lifecycle_cases:4,display_lease_ms:8000,
    browser:version.product,cases:total,passed:total,
    sdk_payload_sha256:Object.fromEntries([...payloads].map(([k,v])=>[k,createHash("sha256").update(v).digest("hex")])),
    desktop_width:1280,mobile_width:390,selected_listener_registered:false,
    selected_asset_modified:true,external_transport_admitted:false,runtime_device_executed:false,
  }));
  console.log("THERMION_BROWSER_STATUS "+total+"/"+total);
} catch(error) {
  console.error("Chrome diagnostic:",stderr);
  throw error;
} finally {
  if(prefDir){try{await stopPrefs()}finally{prefChild?.kill("SIGKILL");if(prefDir)await rm(prefDir,{recursive:true,force:true});}}
  if(child){
    if(child.exitCode===null){
      if(socket?.readyState===WebSocket.OPEN){try{await call("Browser.close")}catch{}}
      socket?.close();child.kill();
    }
    await Promise.race([exit,delay(3000)]);if(child.exitCode===null)child.kill("SIGKILL");
  }
  server.closeAllConnections();
  await new Promise(resolve=>server.close(resolve));
  await rm(profile,{recursive:true,force:true,maxRetries:3,retryDelay:100});
}
