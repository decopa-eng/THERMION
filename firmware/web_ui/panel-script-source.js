const $=id=>document.getElementById(id),put=(id,v)=>{$(id).textContent=v};
$("brand-icon").href=$("brand-logo").src;
const LIMIT=512, fixed={schema:1,scope:"selected_local_fixture",logical_stop:"asserted_mock",board:"unqualified",sensor:"unavailable",temperature:null,heater:"unobserved",fan:"unobserved",wifi:"unconfigured",display:"disabled",api:"unavailable",printer:"unconfigured",transport:"unavailable",physical_acceptance:"not_verified"};
const keys=[...Object.keys(fixed),"thermal","preview"];
class SE extends Error{constructor(state){super(state);this.state=state}}
const missing=()=>new SE("missing"),invalid=()=>new SE("invalid");
function decode(text){
if(!text.length)throw missing();
if(new TextEncoder().encode(text).length>LIMIT)throw invalid();
let v;try{v=JSON.parse(text)}catch{throw invalid()}
if(!v||typeof v!=="object"||Array.isArray(v)||JSON.stringify(v)!==text)throw invalid();
if(Object.keys(v).some(k=>!keys.includes(k)))throw invalid();
if(keys.some(k=>!Object.hasOwn(v,k)))throw missing();
if(Object.entries(fixed).some(([k,x])=>v[k]!==x)||!["mock_denial_observed","unavailable","stale"].includes(v.thermal))throw invalid();
if(v.preview!==(v.thermal==="mock_denial_observed"?"static_only":"unavailable"))throw invalid();
return v;
}
const opt={cache:"no-store",credentials:"omit",redirect:"error",mode:"same-origin"};
async function read(r,dec=decode){
if([204,401,403,404,503].includes(r.status)){await r.body?.cancel();throw missing()}
if(r.status!==200||r.redirected||r.headers.get("content-type")!=="application/json"||r.headers.get("cache-control")!=="no-store"){await r.body?.cancel();throw invalid()}
const size=r.headers.get("content-length");
if(size!==null&&(!/^(0|[1-9][0-9]*)$/.test(size)||Number(size)>LIMIT)){await r.body?.cancel();throw invalid()}
if(!r.body)throw missing();
const reader=r.body.getReader(),bytes=new Uint8Array(LIMIT);let used=0;
try{for(;;){const {done,value}=await reader.read();if(done)break;if(value.byteLength>LIMIT-used)throw invalid();bytes.set(value,used);used+=value.byteLength}}
finally{try{await reader.cancel()}catch{}reader.releaseLock()}
if(size!==null&&used!==Number(size))throw invalid();
let text;try{text=new TextDecoder("utf-8",{fatal:true,ignoreBOM:true}).decode(bytes.subarray(0,used))}catch{throw invalid()}
return dec(text);
}
const blank=Object.fromEntries("thermal thermal-detail stop temperature sensor outputs network transport preview board display printer printer-detail physical schema profile".split(" ").map(id=>[id,$(id).textContent]));blank.display="Yerel ekran durumu bilinmiyor.";
const msg={
loading:["Veri bekleniyor","Durum yanıtı okunuyor."],
missing:["Durum verisi eksik","Yanıt eksik; alanlar temizlendi."],
invalid:["Geçersiz durum verisi","Yanıt reddedildi; alanlar temizlendi."],
expired:["Yanıt süresi doldu","Yenileyin. Cihaz ölçüm yaşı değil."],
observed:["Mock engelleme gözlendi","Yalnızca yerel yazılım örneği; fiziksel kabul değildir."],
unavailable:["Termal kanıt kullanılamıyor","Henüz doğrulanmış mock gözlemi yok."],
stale:["Önceki kanıt geçersiz","Önceki mock kanıtı güncel değil."]
};
function draw(state,v){
for(const [id,x] of Object.entries(blank))put(id,x);
if(v){
const info={stop:"Mock STOP etkin",sensor:"Sensör verisi kullanılamıyor.",outputs:"Gözlenmedi",network:"Yapılandırılmadı",transport:"API ve taşıma kullanılamıyor; harici güven onaylanmadı.",board:"Doğrulanmamış kart",display:"Yerel ekran devre dışı.",printer:"Yapılandırılmadı","printer-detail":"Sağlayıcı seçilmedi; kimlik, ilerleme ve ölçüm yok.",preview:v.preview==="static_only"?"Gömülü önizleme":"Kullanılamıyor",schema:"1 · Yerel örnek",profile:"Yapılandırılmamış test profili"};
for(const [id,x] of Object.entries(info))put(id,x);
const t={observed:["Mock engelleme gözlendi","Fiziksel ölçüm yok."],stale:["Geçersizleşmiş kanıt","Güncel değil."],unavailable:["Kullanılamıyor","Henüz gözlem yok."]}[state];
put("thermal",t[0]);put("thermal-detail",t[1]);
}
put("summary",msg[state][0]);put("detail",msg[state][1]);$("status").dataset.state=state;
}
let generation=0,active=null,l;const history=[];
function record(state){history.unshift(({observed:"Doğrulanmış örnek yanıt",unavailable:"Kanıt yok",stale:"Eski kanıt",missing:"Eksik yanıt",invalid:"Reddedilen yanıt"})[state]);history.length=Math.min(3,history.length);put("history",history.join(" · "))}
function expire(){++generation;active?.abort();active=null;clearTimeout(l);draw("expired")}
async function refresh(){
if(document.hidden||!navigator.onLine){expire();return}
clearTimeout(l);const n0=++generation;active?.abort();
const c=new AbortController();active=c;draw("loading");
const tm=setTimeout(()=>c.abort(),2000);
try{
const r=await fetch("/status",{method:"GET",...opt,signal:c.signal,headers:{Accept:"application/json"}});
const v=await read(r);if(n0!==generation)return;
if(c.signal.aborted){draw("missing");record("missing");return}
const state=v.thermal==="mock_denial_observed"?"observed":v.thermal;draw(state,v);record(state);
l=setTimeout(()=>{if(n0===generation)expire()},8000);
}catch(e){if(n0===generation){const state=e instanceof SE?e.state:"missing";draw(state);record(state)}}
finally{clearTimeout(tm);if(n0===generation)active=null}
}
$("refresh").addEventListener("click",refresh);
function life(f){for(const e of ["pagehide","offline"])window.addEventListener(e,f);document.addEventListener("visibilitychange",()=>{if(document.hidden)f()})}life(expire);
window.addEventListener("pageshow",e=>{if(e.persisted)void refresh()});
const nav=()=>{for(const a of document.querySelectorAll("nav a")){if(a.hash===(location.hash||"#overview"))a.setAttribute("aria-current","location");else a.removeAttribute("aria-current")}};
window.addEventListener("hashchange",nav);nav();void refresh();
if(location.search==="?preferences=fixture"){
const box=document.createElement("div");
box.innerHTML='<button id=pread>Oku</button> <label>Ayrıntı <select id=pdetail><option>0<option>1<option>2<option>3</select></label> <button id=psave disabled>Kaydet</button><p id=pstate role=status></p>';
$("pref").parentElement.after(box);put("scope","SDK NVS TESTİ");let cur=null,n0=0,l;const rb=$("pread"),sb=$("psave"),sel=$("pdetail");
const st="loaded committed unchanged not_committed uncertain stale_generation invalid_preferences unavailable invalid_record unauthorized exhausted".split(" "),lbl="Okundu|Kaydedildi|Değişmedi|Kaydedilmedi|Belirsiz|Eski sürüm|Geçersiz tercih|Kullanılamıyor|Geçersiz kayıt|Yetkisiz|Sınır doldu".split("|");
function pp(t){
const v=JSON.parse(t),i=st.indexOf(v?.state);
if(!v||JSON.stringify(v)!==t||Object.keys(v).join()!=="schema,scope,state,accepted,durable,notified,generation,detail"||v.schema!==1||v.scope!=="sdk_nvs_fixture"||i<0||[v.accepted,v.durable,v.notified].some(x=>typeof x!=="boolean")||v.notified&&!v.durable||v.durable!==(i<4)||v.accepted!==(i>0&&i<5)|| (v.durable?!(Number.isSafeInteger(v.generation)&&v.generation>0&&Number.isInteger(v.detail)&&v.detail>=0&&v.detail<=3):v.generation!==null||v.detail!==null))throw invalid();
return v
}
function cp(msg){cur=null;sb.disabled=true;put("pref","Kullanılamıyor");put("pstate",msg)}
async function pref(save){
if(document.hidden||!navigator.onLine||save&&!cur)return;
const pr=cur,n=++n0,requested=Number(sel.value);clearTimeout(l);cp("Bekleniyor");rb.disabled=true;const c=new AbortController(),tm=setTimeout(()=>c.abort(),2000);
try{
const v=await read(await fetch("/preferences",{method:save?"POST":"GET",...opt,signal:c.signal,...(save?{headers:{"Content-Type":"application/json"},body:JSON.stringify({generation:pr.generation,detail:requested})}:{})}),pp);
if(n!==n0)return;
// A durable outcome must refer to this exact action and original snapshot.
// Non-durable outcomes never restore a confirmed record.
if(c.signal.aborted||!save&&v.accepted||save&&v.durable&&(
!v.accepted||v.generation!==pr.generation+Number(v.state==="committed")||
v.detail!==(v.state==="not_committed"?pr.detail:requested)||
v.state==="unchanged"&&requested!==pr.detail))throw invalid();
put("pstate",lbl[st.indexOf(v.state)]+" · Kabul "+Number(v.accepted)+" / Kalıcı "+Number(v.durable)+" / Bildirim "+Number(v.notified));
if(v.durable){cur=v.notified?v:null;put("pref","Sürüm "+v.generation+" · Ayrıntı "+v.detail);sel.value=v.detail;sb.disabled=!v.notified;l=setTimeout(()=>cp("Okuma süresi doldu"),8000)}
}catch{if(n===n0)cp("Yanıt geçersiz; okuyun")}
finally{clearTimeout(tm);if(n===n0)rb.disabled=false}
}
rb.onclick=()=>pref(false);sb.onclick=()=>pref(true);
const lose=()=>{++n0;clearTimeout(l);cp("Okuma gerekli");rb.disabled=false};
life(lose);
}