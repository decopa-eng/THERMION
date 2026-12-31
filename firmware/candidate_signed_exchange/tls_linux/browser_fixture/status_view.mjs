import {readStatusResponse, StatusError} from "./status_model.mjs";
const byId = id => document.getElementById(id);
const put = (id, value) => { byId(id).textContent = value; };
const unavailableFields = {
  thermal: "Bilinmiyor", "thermal-detail": "Termal kanıt yok.", stop: "Bilinmiyor",
  temperature: "Ölçüm yok", sensor: "Sensör doğrulanmadı.", outputs: "Bilinmiyor",
  network: "Bilinmiyor", transport: "Bağlantı kanıtı yok.", preview: "Bilinmiyor",
  board: "Bilinmiyor", display: "Yerel ekran durumu bilinmiyor.",
  printer: "Bilinmiyor", physical: "Fiziksel kabul: doğrulanmadı.",
};
const messages = {
  loading: ["Veri bekleniyor", "Durum yanıtı okunuyor."],
  missing: ["Durum verisi eksik", "Yanıt yok, erişilemiyor veya zorunlu alan eksik. Önceki değerler gösterilmiyor."],
  invalid: ["Geçersiz durum verisi", "Yanıt doğrulanamadı. Önceki değerler gösterilmiyor."],
  observed: ["Mock engelleme gözlendi", "Yalnızca yerel yazılım denemesinde mantıksal engelleme gözlendi; fiziksel kabul değildir."],
  unavailable: ["Termal kanıt kullanılamıyor", "Henüz doğrulanmış bir mock engelleme gözlemi yok."],
  stale: ["Önceki kanıt geçersiz", "Önceki mock engelleme kanıtı geçersizleşti; güncel kabul veya ölçüm değildir."],
};
function render(state, status = null) {
  // Start from unknown on every render. Nothing from an earlier response
  // survives loading, missing, invalid, unavailable or stale transitions.
  for (const [id,value] of Object.entries(unavailableFields)) put(id,value);
  if (status) {
    put("stop","Mock STOP etkin");
    put("sensor","Sensör verisi kullanılamıyor.");
    put("outputs","Gözlenmedi");
    put("network","Yapılandırılmadı");
    put("transport","API ve taşıma kullanılamıyor.");
    put("board","Doğrulanmamış kart");
    put("display","Yerel ekran devre dışı.");
    put("printer","Yapılandırılmadı");
    put("preview", status.preview === "static_only" ? "Yalnız statik önizleme" : "Kullanılamıyor");
    if (state === "observed") {
      put("thermal","Mock engelleme gözlendi");
      put("thermal-detail","Fiziksel sıcaklık veya çıkış kanıtı yok.");
    } else if (state === "stale") {
      put("thermal","Geçersizleşmiş kanıt");
      put("thermal-detail","Önceki kanıtı güncel sonuç olarak kullanma.");
    } else {
      put("thermal","Kullanılamıyor");
      put("thermal-detail","Henüz gözlem yok.");
    }
  }
  put("summary",messages[state][0]);
  put("detail",messages[state][1]);
  byId("status").dataset.state = state;
}
let generation = 0;
let active = null;
async function refresh() {
  const turn = ++generation;
  active?.abort();
  const controller = new AbortController();
  active = controller;
  render("loading");
  const deadline = setTimeout(() => controller.abort(), 2000);
  try {
    const response = await fetch("/status", {
      method:"GET", cache:"no-store", credentials:"omit",
      redirect:"error", mode:"same-origin", signal:controller.signal,
      headers:{"Accept":"application/json"},
    });
    const status = await readStatusResponse(response);
    if (turn !== generation) return;
    // Timeout can race the last asynchronous read. Never publish after
    // abort, even if completion already resolved.
    if (controller.signal.aborted) { render("missing"); return; }
    render(status.thermal === "mock_denial_observed" ? "observed" : status.thermal, status);
  } catch(error) {
    if (turn === generation) render(error instanceof StatusError ? error.state : "missing");
  } finally {
    clearTimeout(deadline);
    if (turn === generation) active = null;
  }
}
byId("refresh").addEventListener("click",refresh);
window.addEventListener("pagehide",() => { ++generation; active?.abort(); active=null; render("loading"); });
window.addEventListener("pageshow",event => { if(event.persisted) void refresh(); });
void refresh();
