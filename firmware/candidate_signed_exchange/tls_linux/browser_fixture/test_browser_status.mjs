// Actual browser qualification; SDK payloads are taken from the exact
// SDK Linux job log. Test-only negative variants are derived from those
// bytes. No device route, credentials, external services or npm packages.
import assert from "node:assert/strict";
import {createHash} from "node:crypto";
import {spawn} from "node:child_process";
import {createServer} from "node:http";
import {readFile, mkdtemp, rm} from "node:fs/promises";
import {tmpdir} from "node:os";
import {join} from "node:path";
import {setTimeout as delay} from "node:timers/promises";
import {decodeStatus, readStatusResponse, StatusError} from "./status_model.mjs";

const argv = process.argv.slice(2);
assert(argv.length === 1 || (argv.length === 2 && argv[1] === "--model-only"),
  "usage: node test_browser_status.mjs SDK_LOG [--model-only]");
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
const observed = payloads.get("observed");
const changed = patch => JSON.stringify({...JSON.parse(observed),...patch});
const missingField = JSON.parse(observed); delete missingField.temperature;
const make = (name,body,state,options={}) => ({name,body,state,status:200,type:"application/json",cache:"no-store",...options});
const cases = [
  make("observed",observed,"observed"),
  make("unavailable",payloads.get("unavailable"),"unavailable"),
  make("stale",payloads.get("stale"),"stale"),
  make("missing_field",JSON.stringify(missingField),"missing"),
  make("missing_response",null,"missing",{status:404}),
  make("empty_response","","missing"),
  make("denied",null,"missing",{status:403}),
  make("invalid_json","{","invalid"),
  make("temperature_zero",changed({temperature:0}),"invalid"),
  make("foreign_schema",changed({schema:2}),"invalid"),
  make("contradictory_preview",changed({thermal:"stale"}),"invalid"),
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
const files = new Map();
for (const [path,name,type] of [
  ["/","index.html","text/html; charset=utf-8"],
  ["/status.css","status.css","text/css; charset=utf-8"],
  ["/status_model.mjs","status_model.mjs","text/javascript; charset=utf-8"],
  ["/status_view.mjs","status_view.mjs","text/javascript; charset=utf-8"],
]) files.set(path,{bytes:await readFile(new URL(name,import.meta.url)),type});
const requests = [];
let scenario = cases[0];
const server = createServer((req,res)=>{
  requests.push({method:req.method,path:req.url,cookie:req.headers.cookie,auth:req.headers.authorization});
  res.setHeader("Cache-Control","no-store");
  res.setHeader("X-Content-Type-Options","nosniff");
  res.setHeader("Content-Security-Policy","default-src 'none'; script-src 'self'; style-src 'self'; connect-src 'self'; base-uri 'none'; form-action 'none'; frame-ancestors 'none'");
  if (req.method !== "GET" && req.method !== "HEAD") {
    res.writeHead(405,{"Allow":"GET, HEAD","Content-Length":"0"});res.end();return;
  }
  if (req.url === "/status") {
    const item=scenario;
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
  const file=files.get(req.url);
  if(!file){res.writeHead(404,{"Content-Length":"0"});res.end();return;}
  res.writeHead(200,{"Content-Type":file.type,"Content-Length":file.bytes.length});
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
  const ids=["summary","detail","thermal","thermal-detail","stop","temperature","sensor","outputs","network","transport","preview","board","display","printer","physical"];
  const values=Object.fromEntries(ids.map(id=>[id,document.getElementById(id).textContent]));
  const visible=ids.every(id=>{const el=document.getElementById(id);const r=el.getBoundingClientRect(),s=getComputedStyle(el);return r.width>0&&r.height>0&&s.visibility==="visible"&&s.display!=="none";});
  return {state:document.getElementById("status").dataset.state,values,visible,
    controls:Array.from(document.querySelectorAll("button,input,select,textarea,a[href],form,[contenteditable]")).map(e=>e.id),
    elements:document.querySelectorAll("img,iframe,object,embed").length,
    width:document.documentElement.scrollWidth,viewport:window.innerWidth,
    statusRole:document.getElementById("status").getAttribute("role")};
})()`);
const click = () => evaluate('document.getElementById("refresh").click(); document.getElementById("status").dataset.state');
const count = ()=>requests.filter(x=>x.method==="GET"&&x.path==="/status").length;
const expected = {
  observed:["Mock engelleme gözlendi","Mock engelleme gözlendi","Yalnız statik önizleme"],
  unavailable:["Termal kanıt kullanılamıyor","Kullanılamıyor","Kullanılamıyor"],
  stale:["Önceki kanıt geçersiz","Geçersizleşmiş kanıt","Kullanılamıyor"],
  missing:["Durum verisi eksik","Bilinmiyor","Bilinmiyor"],
  invalid:["Geçersiz durum verisi","Bilinmiyor","Bilinmiyor"],
  loading:["Veri bekleniyor","Bilinmiyor","Bilinmiyor"],
};
function checkVisual(s,state){
  assert.equal(s.state,state);
  assert.deepEqual([s.values.summary,s.values.thermal,s.values.preview],expected[state]);
  assert.equal(s.values.temperature,"Ölçüm yok");
  assert.equal(s.values.physical,"Fiziksel kabul: doğrulanmadı.");
  assert(s.visible&&s.width<=s.viewport,"hidden or overflowing fields");
  assert.deepEqual(s.controls,["refresh"],"unexpected control or command affordance");
  assert.equal(s.elements,0,"injected elements");
  assert.equal(s.statusRole,"status");
  if(["observed","unavailable","stale"].includes(state)){
    assert.equal(s.values.stop,"Mock STOP etkin");
    assert.equal(s.values.outputs,"Gözlenmedi");
    assert.equal(s.values.network,"Yapılandırılmadı");
    assert.equal(s.values.transport,"API ve taşıma kullanılamıyor.");
    assert.equal(s.values.board,"Doğrulanmamış kart");
    assert.equal(s.values.display,"Yerel ekran devre dışı.");
    assert.equal(s.values.printer,"Yapılandırılmadı");
  }else for(const id of ["stop","outputs","network","board","printer"])assert.equal(s.values[id],"Bilinmiyor");
  if(state!=="observed")assert(!Object.values(s.values).includes("Mock engelleme gözlendi"));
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
  for(const item of cases.slice(1)) {
    // Establish observed data before negative cases to prove that stale
    // display is actually cleared, not merely an initially empty screen.
    if(["missing","invalid"].includes(item.state)){
      scenario=cases[0];assert.equal(await click(),"loading");
      checkVisual(await until(async()=>{const s=await snapshot();return s.state==="observed"?s:null;},"observed precondition"),"observed");
    }
    await show(item);
  }
  // Mobile viewport: verify real CSS sizing and all fields visible.
  await call("Emulation.setDeviceMetricsOverride",{width:390,height:844,deviceScaleFactor:1,mobile:true},session);
  await show({...cases[2],name:"mobile"});
  // Delayed old response must never overwrite a newer response.
  const before=count();
  scenario={...cases[0],delay:1200};assert.equal(await click(),"loading");
  await until(()=>count()>before,"delayed request");
  checkVisual(await snapshot(),"loading");
  await show(cases[2],true);await delay(1400);checkVisual(await snapshot(),"stale");
  console.log("THERMION_BROWSER_STATUS_CASE superseded_response stale PASS");
  const timeoutCase=make("timeout",observed,"missing",{delay:2600});
  await show(timeoutCase);
  // Test fixture's method boundary; HEAD is metadata-only, POST denied.
  scenario=cases[0];
  const head=await fetch(origin+"/status",{method:"HEAD"});
  assert.equal(head.status,200);assert.equal(head.headers.get("content-length"),String(Buffer.byteLength(observed)));assert.equal(await head.text(),"");
  const post=await fetch(origin+"/status",{method:"POST",body:"heat"});
  assert.equal(post.status,405);assert.equal(await post.text(),"");
  assert(requests.every(r=>!r.cookie&&!r.auth),"credential transmitted");
  assert(pageRequests.some(r=>r.url===origin+"/status"&&r.method==="GET"),"browser status request not observed");
  assert(pageRequests.every(r=>r.url.startsWith(origin+"/")&&r.method==="GET"),"foreign browser request or method");
  assert(requests.every(r=>files.has(r.path)||r.path==="/status"||r.path==="/favicon.ico"),"unexpected requested route");
  console.log("THERMION_BROWSER_STATUS_CASE method_boundary readonly PASS");
  const total=cases.length+4;
  console.log("THERMION_BROWSER_STATUS_EVIDENCE "+JSON.stringify({
    scope:"ACTUAL_CHROMIUM_LOOPBACK_SDK_EXACT_CAPTURE_READ_ONLY",
    browser:version.product,cases:total,passed:total,
    sdk_payload_sha256:Object.fromEntries([...payloads].map(([k,v])=>[k,createHash("sha256").update(v).digest("hex")])),
    desktop_width:1280,mobile_width:390,selected_listener_registered:false,
    selected_asset_modified:false,external_transport_admitted:false,runtime_device_executed:false,
  }));
  console.log("THERMION_BROWSER_STATUS "+total+"/"+total);
} catch(error) {
  console.error("Chrome diagnostic:",stderr);
  throw error;
} finally {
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
