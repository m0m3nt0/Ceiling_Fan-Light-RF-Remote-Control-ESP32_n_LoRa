#include "web_ui.h"

#include <ESPAsyncWebServer.h>
#include <WiFi.h>

#include "protocol.h"
#include "switches.h"
#include "tx.h"
#include "wifi_mgr.h"

namespace {

AsyncWebServer server(80);

const char INDEX_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8"/>
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"/>
<meta name="apple-mobile-web-app-capable" content="yes"/>
<title>FanLight</title>
<style>
:root {
  --bg0: #0a1214;
  --bg1: #122026;
  --fg: #eef4f6;
  --muted: #8aa0a8;
  --line: rgba(255,255,255,0.08);
  --accent: #2eb8a0;
  --accent-dim: rgba(46,184,160,0.18);
  --ok: #4ade9b;
  --err: #ff7b72;
  --fan: #1f8fff;
  --fan-deep: #0d5fbf;
  --light: #f0b429;
  --light-deep: #c48a0a;
  --surface: rgba(18, 32, 38, 0.88);
  --radius: 16px;
  --safe-top: env(safe-area-inset-top, 0px);
  --safe-bot: env(safe-area-inset-bottom, 0px);
}
* { box-sizing: border-box; }
html, body {
  margin: 0; min-height: 100%;
  color: var(--fg);
  font-family: "Avenir Next", "Segoe UI", Futura, system-ui, sans-serif;
  -webkit-tap-highlight-color: transparent;
  background:
    radial-gradient(120% 80% at 10% -10%, #1a3a42 0%, transparent 55%),
    radial-gradient(90% 60% at 100% 0%, #243018 0%, transparent 45%),
    linear-gradient(165deg, var(--bg1), var(--bg0));
  background-attachment: fixed;
}
body { padding-bottom: calc(1.5rem + var(--safe-bot)); }
.top {
  display: grid;
  grid-template-columns: 44px 1fr 44px;
  align-items: center;
  padding: calc(0.85rem + var(--safe-top)) 0.85rem 0.35rem;
  max-width: 440px; margin: 0 auto;
}
.top h1 {
  margin: 0; text-align: center;
  font-size: 1.2rem; font-weight: 700; letter-spacing: 0.04em;
}
.top .sub {
  grid-column: 1 / -1; text-align: center;
  margin: 0.15rem 0 0; color: var(--muted); font-size: 0.8rem;
}
.icon-btn {
  width: 44px; height: 44px; border-radius: 12px;
  border: 1px solid var(--line); background: var(--surface);
  color: var(--fg); display: grid; place-items: center;
  cursor: pointer; padding: 0;
}
.icon-btn:active { transform: scale(0.96); }
.icon-btn svg { width: 22px; height: 22px; }
.spacer { width: 44px; height: 44px; }
.wrap { max-width: 440px; margin: 0 auto; padding: 0 0.85rem; }
.sw-row {
  display: grid; grid-template-columns: 1fr 1fr; gap: 0.6rem; margin: 0.9rem 0 0.35rem;
}
.sw {
  background: var(--surface); border: 1px solid var(--line);
  border-radius: var(--radius); padding: 0.7rem 0.8rem;
  backdrop-filter: blur(8px);
}
.sw .label { font-size: 0.68rem; letter-spacing: 0.08em; text-transform: uppercase; color: var(--muted); }
.sw .value { margin-top: 0.3rem; font-size: 1.05rem; font-weight: 700; }
.sw.closed .value { color: var(--ok); }
.sw.open .value { color: var(--muted); }
.dot {
  display: inline-block; width: 0.55rem; height: 0.55rem; border-radius: 50%;
  margin-right: 0.35rem; vertical-align: 0.05rem;
  background: currentColor; box-shadow: 0 0 8px currentColor;
}
#status {
  min-height: 1.2rem; text-align: center; font-size: 0.88rem;
  color: var(--muted); margin: 0.45rem 0 0.85rem;
}
#status.ok { color: var(--ok); }
#status.err { color: var(--err); }
#status.busy { color: var(--accent); }
.hero {
  display: grid; grid-template-columns: 1fr 1fr; gap: 0.7rem; margin-bottom: 1.1rem;
}
.hero button {
  min-height: 5.8rem; border: none; border-radius: 20px;
  color: #fff; font-size: 1.12rem; font-weight: 700; letter-spacing: 0.01em;
  cursor: pointer; position: relative; overflow: hidden;
  box-shadow: 0 10px 28px rgba(0,0,0,0.28);
}
.hero button span { position: relative; z-index: 1; display: block; line-height: 1.25; }
.hero .fan {
  background: linear-gradient(145deg, var(--fan), var(--fan-deep));
}
.hero .light {
  background: linear-gradient(145deg, var(--light), var(--light-deep));
  color: #1a1400;
}
.hero button::after {
  content: ""; position: absolute; inset: 0;
  background: linear-gradient(180deg, rgba(255,255,255,0.18), transparent 45%);
  pointer-events: none;
}
section { margin-top: 0.35rem; }
section h2 {
  margin: 0.85rem 0 0.45rem; font-size: 0.72rem; font-weight: 700;
  letter-spacing: 0.1em; text-transform: uppercase; color: var(--muted);
}
.grid { display: grid; grid-template-columns: 1fr 1fr; gap: 0.5rem; }
button.cmd {
  min-height: 3.05rem; border-radius: 14px; cursor: pointer;
  border: 1px solid var(--line); background: var(--surface);
  color: var(--fg); font-size: 0.95rem; font-weight: 600;
  backdrop-filter: blur(8px);
}
button.cmd:active, .hero button:active { filter: brightness(1.08); transform: scale(0.985); }
button:disabled { opacity: 0.45; }

/* Settings sheet */
.sheet-bg {
  position: fixed; inset: 0; background: rgba(4, 10, 12, 0.55);
  opacity: 0; pointer-events: none; transition: opacity 0.22s ease;
  z-index: 40; backdrop-filter: blur(2px);
}
.sheet-bg.open { opacity: 1; pointer-events: auto; }
.sheet {
  position: fixed; left: 0; right: 0; bottom: 0; z-index: 50;
  max-height: min(92vh, 720px);
  background: linear-gradient(180deg, #15262c, #0d171b);
  border-radius: 22px 22px 0 0;
  border: 1px solid var(--line); border-bottom: none;
  box-shadow: 0 -20px 50px rgba(0,0,0,0.45);
  transform: translateY(105%);
  transition: transform 0.28s cubic-bezier(0.2, 0.9, 0.2, 1);
  display: flex; flex-direction: column;
  padding-bottom: var(--safe-bot);
}
.sheet.open { transform: translateY(0); }
.sheet-head {
  display: flex; align-items: center; justify-content: space-between;
  padding: 0.9rem 1rem 0.55rem; border-bottom: 1px solid var(--line);
}
.sheet-head h2 { margin: 0; font-size: 1.05rem; font-weight: 700; }
.sheet-body {
  overflow: auto; padding: 0.85rem 1rem 1.25rem; -webkit-overflow-scrolling: touch;
}
.card {
  background: rgba(255,255,255,0.04); border: 1px solid var(--line);
  border-radius: 14px; padding: 0.75rem 0.85rem; margin-bottom: 0.85rem;
}
.card .row {
  display: flex; justify-content: space-between; gap: 0.75rem;
  padding: 0.28rem 0; font-size: 0.92rem;
}
.card .k { color: var(--muted); }
.card h3 {
  margin: 0 0 0.55rem; font-size: 0.72rem; letter-spacing: 0.08em;
  text-transform: uppercase; color: var(--muted);
}
label {
  display: block; margin: 0.75rem 0 0.3rem; font-size: 0.72rem;
  letter-spacing: 0.07em; text-transform: uppercase; color: var(--muted);
}
input {
  width: 100%; padding: 0.75rem 0.85rem; border-radius: 12px;
  border: 1px solid var(--line); background: rgba(0,0,0,0.28);
  color: var(--fg); font-size: 1rem;
}
.actions { display: grid; gap: 0.55rem; margin-top: 1rem; }
.actions button {
  padding: 0.85rem; border-radius: 12px; border: none;
  font-size: 1rem; font-weight: 700; cursor: pointer;
}
.actions .primary { background: var(--accent); color: #062019; }
.actions .danger {
  background: rgba(255,123,114,0.12); color: var(--err);
  border: 1px solid rgba(255,123,114,0.28);
}
.hint {
  margin: 0.9rem 0 0; font-size: 0.8rem; line-height: 1.45; color: var(--muted);
}
#settings-msg { min-height: 1.1rem; margin-top: 0.65rem; font-size: 0.88rem; color: var(--muted); }
#settings-msg.ok { color: var(--ok); }
#settings-msg.err { color: var(--err); }
</style>
</head>
<body>
<header class="top">
  <div class="spacer" aria-hidden="true"></div>
  <h1>FanLight</h1>
  <button class="icon-btn" id="btn-settings" aria-label="Settings" title="Settings">
    <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">
      <circle cx="12" cy="12" r="3"/>
      <path d="M12 2v2.2M12 19.8V22M4.9 4.9l1.6 1.6M17.5 17.5l1.6 1.6M2 12h2.2M19.8 12H22M4.9 19.1l1.6-1.6M17.5 6.5l1.6-1.6"/>
    </svg>
  </button>
  <p class="sub">tap a command to send</p>
</header>

<div class="wrap">
  <div class="sw-row">
    <div class="sw open" id="sw-fan">
      <div class="label">Wall · fan</div>
      <div class="value" id="sw-fan-val"><span class="dot"></span>—</div>
    </div>
    <div class="sw open" id="sw-light">
      <div class="label">Wall · light</div>
      <div class="value" id="sw-light-val"><span class="dot"></span>—</div>
    </div>
  </div>
  <div id="status"></div>
  <div class="hero">
    <button class="fan" data-id="1"><span>Fan<br/>on / off</span></button>
    <button class="light" data-id="8"><span>Light<br/>on / off</span></button>
  </div>
  <section>
    <h2>Fan speed</h2>
    <div class="grid">
      <button class="cmd" data-id="2">Speed 1</button>
      <button class="cmd" data-id="3">Speed 2</button>
      <button class="cmd" data-id="4">Speed 3</button>
      <button class="cmd" data-id="5">Speed 4</button>
      <button class="cmd" data-id="6">Speed 5</button>
      <button class="cmd" data-id="7">Speed 6</button>
    </div>
  </section>
  <section>
    <h2>Timers</h2>
    <div class="grid">
      <button class="cmd" data-id="9">1 hour</button>
      <button class="cmd" data-id="10">2 hours</button>
      <button class="cmd" data-id="11">4 hours</button>
      <button class="cmd" data-id="12">8 hours</button>
    </div>
  </section>
  <section>
    <h2>More</h2>
    <div class="grid">
      <button class="cmd" data-id="13">Breeze</button>
      <button class="cmd" data-id="14">Direction</button>
    </div>
  </section>
</div>

<div class="sheet-bg" id="sheet-bg"></div>
<aside class="sheet" id="sheet" role="dialog" aria-modal="true" aria-labelledby="sheet-title">
  <div class="sheet-head">
    <h2 id="sheet-title">Settings</h2>
    <button class="icon-btn" id="btn-close" aria-label="Close">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round">
        <path d="M6 6l12 12M18 6L6 18"/>
      </svg>
    </button>
  </div>
  <div class="sheet-body">
    <div class="card">
      <h3>Network</h3>
      <div class="row"><span class="k">Mode</span><span id="net-mode">…</span></div>
      <div class="row"><span class="k">Host</span><span id="net-host">FanLight.local</span></div>
      <div class="row"><span class="k">IP</span><span id="net-ip">…</span></div>
      <div class="row"><span class="k">Wi‑Fi</span><span id="net-ssid">…</span></div>
    </div>
    <div class="card">
      <h3>Device &amp; Wi‑Fi</h3>
      <form id="wifi-form">
        <label for="hostname">Hostname</label>
        <input id="hostname" name="hostname" required maxlength="31" pattern="[A-Za-z][A-Za-z0-9-]{0,30}" placeholder="FanLight"/>
        <p class="hint" style="margin:0.35rem 0 0">Used as SoftAP name and <b>http://&lt;name&gt;.local</b> on home Wi‑Fi. Letters, numbers, hyphen.</p>
        <label for="ssid">Home network (SSID)</label>
        <input id="ssid" name="ssid" autocomplete="username" maxlength="32" placeholder="optional if only changing hostname"/>
        <label for="pass">Password</label>
        <input id="pass" name="pass" type="password" autocomplete="current-password" maxlength="64"/>
        <div class="actions">
          <button class="primary" type="submit">Save &amp; reboot</button>
          <button class="danger" type="button" id="forget">Forget Wi‑Fi (SoftAP)</button>
        </div>
      </form>
      <div id="settings-msg"></div>
      <p class="hint">Wall reset: flip <b>both</b> switches together <b>3×</b>, less than 1&nbsp;s apart (one finger across both is fine). SoftAP password is set in firmware (<code>secrets.h</code>).</p>
    </div>
  </div>
</aside>

<script>
const statusEl = document.getElementById('status');
const sheet = document.getElementById('sheet');
const sheetBg = document.getElementById('sheet-bg');
const settingsMsg = document.getElementById('settings-msg');
let busy = false;

function setStatus(t, cls) {
  statusEl.textContent = t || '';
  statusEl.className = cls || '';
}
function openSettings() {
  sheet.classList.add('open');
  sheetBg.classList.add('open');
  refreshStatus();
}
function closeSettings() {
  sheet.classList.remove('open');
  sheetBg.classList.remove('open');
}
function paintSwitch(el, valEl, closed) {
  el.classList.toggle('closed', closed);
  el.classList.toggle('open', !closed);
  valEl.innerHTML = '<span class="dot"></span>' + (closed ? 'Closed' : 'Open');
}
async function refreshStatus() {
  try {
    const j = await (await fetch('/api/status')).json();
    paintSwitch(document.getElementById('sw-fan'), document.getElementById('sw-fan-val'), !!j.fan_closed);
    paintSwitch(document.getElementById('sw-light'), document.getElementById('sw-light-val'), !!j.light_closed);
    document.getElementById('net-mode').textContent = j.mode === 'sta' ? 'Home Wi‑Fi' : 'SoftAP';
    document.getElementById('net-ip').textContent = j.ip || '—';
    document.getElementById('net-host').textContent = (j.hostname || 'FanLight') + '.local';
    document.getElementById('net-ssid').textContent = j.ssid || '—';
    if (j.hostname && !document.getElementById('hostname').matches(':focus')) {
      document.getElementById('hostname').value = j.hostname;
    }
    if (j.configured_ssid && !document.getElementById('ssid').matches(':focus')) {
      document.getElementById('ssid').value = j.configured_ssid;
    }
  } catch (e) {}
}
async function send(id) {
  if (busy) return;
  busy = true;
  document.querySelectorAll('button[data-id]').forEach(b => b.disabled = true);
  setStatus('Sending…', 'busy');
  try {
    const r = await fetch('/api/send', {
      method: 'POST',
      headers: {'Content-Type': 'application/x-www-form-urlencoded'},
      body: 'id=' + id
    });
    const j = await r.json();
    if (j.ok) setStatus('Sent · ' + (j.name || id), 'ok');
    else setStatus(j.error || 'Failed', 'err');
  } catch (e) {
    setStatus('Network error', 'err');
  }
  document.querySelectorAll('button[data-id]').forEach(b => b.disabled = false);
  busy = false;
  refreshStatus();
}
document.getElementById('btn-settings').addEventListener('click', openSettings);
document.getElementById('btn-close').addEventListener('click', closeSettings);
sheetBg.addEventListener('click', closeSettings);
document.querySelectorAll('button[data-id]').forEach(btn => {
  btn.addEventListener('click', () => send(btn.dataset.id));
});
document.getElementById('wifi-form').addEventListener('submit', async (e) => {
  e.preventDefault();
  const host = document.getElementById('hostname').value.trim();
  settingsMsg.className = '';
  settingsMsg.textContent = 'Saving… device will reboot';
  const body = new URLSearchParams({
    hostname: host,
    ssid: document.getElementById('ssid').value,
    pass: document.getElementById('pass').value
  });
  try {
    const r = await fetch('/api/wifi', {
      method: 'POST',
      headers: {'Content-Type': 'application/x-www-form-urlencoded'},
      body
    });
    const j = await r.json();
    if (!j.ok) { settingsMsg.className = 'err'; settingsMsg.textContent = j.error || 'Failed'; return; }
    settingsMsg.className = 'ok';
    settingsMsg.textContent = 'Saved — rebooting. Then open http://' + host + '.local';
  } catch (err) {
    settingsMsg.className = 'ok';
    settingsMsg.textContent = 'Rebooting… then open http://' + host + '.local';
  }
});
document.getElementById('forget').addEventListener('click', async () => {
  if (!confirm('Clear home Wi‑Fi and reboot into SoftAP?')) return;
  settingsMsg.textContent = 'Clearing…';
  try { await fetch('/api/wifi/reset', { method: 'POST' }); } catch (e) {}
  settingsMsg.className = 'ok';
  settingsMsg.textContent = 'Rebooting to SoftAP FanLight…';
});
refreshStatus();
setInterval(refreshStatus, 1000);
if (new URLSearchParams(location.search).get('settings') === '1') openSettings();
</script>
</body>
</html>
)HTML";

const char SETUP_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8"/>
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"/>
<meta http-equiv="refresh" content="0;url=/?settings=1"/>
<title>Settings · FanLight</title>
</head>
<body>
<p><a href="/?settings=1">Open settings</a></p>
</body>
</html>
)HTML";

// Reboot-causing work runs from the loop, after the HTTP reply has gone out.
enum class Pending : uint8_t { None, Save, Reset };
volatile Pending g_pending = Pending::None;
String g_pendSsid, g_pendPass, g_pendHost;
uint32_t g_pendAtMs = 0;
constexpr uint32_t REBOOT_AFTER_MS = 500;

String jsonEscape(const String &in) {
  String out;
  out.reserve(in.length() + 2);
  for (size_t i = 0; i < in.length(); i++) {
    const char c = in[i];
    if (c == '"' || c == '\\') {
      out += '\\';
      out += c;
    } else if ((uint8_t)c < 0x20) {
      char buf[7];
      snprintf(buf, sizeof(buf), "\\u%04x", (unsigned)(uint8_t)c);
      out += buf;
    } else {
      out += c;
    }
  }
  return out;
}

String stripPort(String h) {
  const int colon = h.indexOf(':');
  if (colon >= 0) {
    h = h.substring(0, colon);
  }
  h.toLowerCase();
  return h;
}

// Blocks DNS rebinding (Host must be this device) and CSRF (cross-site Origin).
bool requestAllowed(AsyncWebServerRequest *request) {
  const String host = stripPort(request->host());
  String name = wifiMgrHostname();
  name.toLowerCase();
  if (host != wifiMgrIp() && host != name && host != name + ".local") {
    request->send(403, "application/json", "{\"ok\":false,\"error\":\"bad host\"}");
    return false;
  }
  if (request->method() == HTTP_POST && request->hasHeader("Origin")) {
    String origin = request->getHeader("Origin")->value();
    origin.toLowerCase();
    String expect = "http://" + request->host();
    expect.toLowerCase();
    if (origin != expect) {
      request->send(403, "application/json", "{\"ok\":false,\"error\":\"bad origin\"}");
      return false;
    }
  }
  return true;
}

void handleSend(AsyncWebServerRequest *request) {
  if (!requestAllowed(request)) {
    return;
  }
  if (!request->hasParam("id", true)) {
    request->send(400, "application/json", "{\"ok\":false,\"error\":\"missing id\"}");
    return;
  }
  const int id = request->getParam("id", true)->value().toInt();
  if (id < 1 || id > (int)REMOTE_COMMAND_COUNT) {
    request->send(400, "application/json", "{\"ok\":false,\"error\":\"id out of range\"}");
    return;
  }
  const uint8_t index0 = (uint8_t)(id - 1);
  if (!requestTransmit(index0)) {
    request->send(409, "application/json", "{\"ok\":false,\"error\":\"busy\"}");
    return;
  }
  String body = "{\"ok\":true,\"id\":";
  body += id;
  body += ",\"name\":\"";
  body += REMOTE_COMMANDS[index0].name;
  body += "\"}";
  request->send(200, "application/json", body);
}

void handleStatus(AsyncWebServerRequest *request) {
  if (!requestAllowed(request)) {
    return;
  }
  String body = "{\"fan_closed\":";
  body += switchFanClosed() ? "true" : "false";
  body += ",\"light_closed\":";
  body += switchLightClosed() ? "true" : "false";
  body += ",\"mode\":\"";
  body += (wifiMgrMode() == WifiMode::Station) ? "sta" : "ap";
  body += "\",\"ip\":\"";
  body += wifiMgrIp();
  body += "\",\"hostname\":\"";
  body += wifiMgrHostname();
  body += "\",\"ssid\":\"";
  if (wifiMgrMode() == WifiMode::Station) {
    body += jsonEscape(WiFi.SSID());
  } else {
    body += wifiMgrHostname();
  }
  body += "\",\"configured_ssid\":\"";
  body += jsonEscape(wifiMgrConfiguredSsid());
  body += "\",\"has_credentials\":";
  body += wifiMgrHasCredentials() ? "true" : "false";
  body += "}";
  request->send(200, "application/json", body);
}

void handleWifiSave(AsyncWebServerRequest *request) {
  if (!requestAllowed(request)) {
    return;
  }
  String hostname =
      request->hasParam("hostname", true) ? request->getParam("hostname", true)->value()
                                          : wifiMgrHostname();
  String ssid =
      request->hasParam("ssid", true) ? request->getParam("ssid", true)->value() : "";
  const String pass =
      request->hasParam("pass", true) ? request->getParam("pass", true)->value() : "";
  hostname.trim();
  ssid.trim();
  const char *err = nullptr;
  if (!wifiMgrValidHostname(hostname)) {
    err = "invalid hostname";
  } else if (ssid.length() > 32) {
    err = "SSID too long";
  } else if (pass.length() > 64) {
    err = "password too long";
  } else if (g_pending != Pending::None) {
    err = "already rebooting";
  }
  if (err) {
    String body = "{\"ok\":false,\"error\":\"";
    body += err;
    body += "\"}";
    request->send(400, "application/json", body);
    return;
  }
  g_pendSsid = ssid;
  g_pendPass = pass;
  g_pendHost = hostname;
  g_pendAtMs = millis();
  g_pending = Pending::Save;
  request->send(200, "application/json", "{\"ok\":true,\"rebooting\":true}");
}

void handleWifiReset(AsyncWebServerRequest *request) {
  if (!requestAllowed(request)) {
    return;
  }
  g_pendAtMs = millis();
  g_pending = Pending::Reset;
  request->send(200, "application/json", "{\"ok\":true,\"rebooting\":true}");
}

}  // namespace

void webUiBegin() {
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", INDEX_HTML);
  });
  server.on("/setup", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", SETUP_HTML);
  });
  server.on("/api/send", HTTP_POST, handleSend);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/wifi", HTTP_POST, handleWifiSave);
  server.on("/api/wifi/reset", HTTP_POST, handleWifiReset);

  server.onNotFound([](AsyncWebServerRequest *request) {
    request->send(404, "text/plain", "not found");
  });

  server.begin();
  Serial.println(F("HTTP server on :80"));
}

void webUiLoop() {
  const Pending p = g_pending;
  if (p == Pending::None || millis() - g_pendAtMs < REBOOT_AFTER_MS) {
    return;
  }
  if (p == Pending::Reset) {
    wifiMgrClearAndReboot();
  } else if (!wifiMgrSaveConfig(g_pendSsid, g_pendPass, g_pendHost)) {
    Serial.println(F("wifi save failed"));
    g_pending = Pending::None;
  }
}
