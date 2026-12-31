// Exact scoped Rev687 status schema. This is not a general device API.
// A fixture response never provides temperature, applied outputs, a live
// network or physical acceptance. New/foreign schemas fail closed.
export const MAX_STATUS_BYTES = 512;
const invariant = Object.freeze({
  schema: 1, scope: "selected_local_fixture", logical_stop: "asserted_mock",
  board: "unqualified", sensor: "unavailable", temperature: null,
  heater: "unobserved", fan: "unobserved", wifi: "unconfigured",
  display: "disabled", api: "unavailable", printer: "unconfigured",
  transport: "unavailable", physical_acceptance: "not_verified",
});
const keys = Object.freeze([...Object.keys(invariant), "thermal", "preview"]);
export class StatusError extends Error {
  constructor(state) { super(state); this.state = state; }
}
const missing = () => new StatusError("missing");
const invalid = () => new StatusError("invalid");

export function decodeStatus(text) {
  if (typeof text !== "string") throw invalid();
  if (!text.length) throw missing();
  if (new TextEncoder().encode(text).length > MAX_STATUS_BYTES) throw invalid();
  let value;
  try { value = JSON.parse(text); } catch { throw invalid(); }
  if (!value || typeof value !== "object" || Array.isArray(value)) throw invalid();
  // The SDK emits compact fixed JSON, not arbitrary wire JSON. In addition
  // to exact validation, require the compact representation: repeated keys,
  // escapes that change representation and alternate literal spellings are
  // rejected rather than accepted with JSON.parse's last-key-wins behavior.
  if (JSON.stringify(value) !== text) throw invalid();
  const own = Object.keys(value);
  if (own.some(key => !keys.includes(key))) throw invalid();
  if (keys.some(key => !Object.hasOwn(value, key))) throw missing();
  if (Object.entries(invariant).some(([key, expected]) => value[key] !== expected)) throw invalid();
  if (!["mock_denial_observed", "unavailable", "stale"].includes(value.thermal)) throw invalid();
  if (value.preview !== (value.thermal === "mock_denial_observed" ? "static_only" : "unavailable")) throw invalid();
  return Object.freeze(value);
}

// Read at most MAX_STATUS_BYTES from a single approved response. Never
// retain chunks beyond the bound or render partial data. Headers are
// part of the local fixture contract; no cached response is admitted.
export async function readStatusResponse(response) {
  if ([204,401,403,404,503].includes(response.status)) {
    await response.body?.cancel();
    throw missing();
  }
  if (response.status !== 200 || response.redirected ||
      response.headers.get("content-type") !== "application/json" ||
      response.headers.get("cache-control") !== "no-store") {
    await response.body?.cancel();
    throw invalid();
  }
  const length = response.headers.get("content-length");
  if (length !== null && (!/^(0|[1-9][0-9]*)$/.test(length) || Number(length) > MAX_STATUS_BYTES)) {
    await response.body?.cancel();
    throw invalid();
  }
  if (!response.body) throw missing();
  const reader = response.body.getReader();
  const bytes = new Uint8Array(MAX_STATUS_BYTES);
  let used = 0;
  try {
    for (;;) {
      const {done, value} = await reader.read();
      if (done) break;
      if (value.byteLength > MAX_STATUS_BYTES - used) throw invalid();
      bytes.set(value, used);
      used += value.byteLength;
    }
  } finally {
    // Release the pending stream on every terminal path, including overflow.
    try { await reader.cancel(); } catch { /* aborted/failed transport */ }
    reader.releaseLock();
  }
  if (length !== null && used !== Number(length)) throw invalid();
  let text;
  try { text = new TextDecoder("utf-8", {fatal:true, ignoreBOM:true}).decode(bytes.subarray(0,used)); }
  catch { throw invalid(); }
  return decodeStatus(text);
}
