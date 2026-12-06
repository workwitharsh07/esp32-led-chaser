/*
================================================================
          ESP32 9-LED WI-FI CHASER  -  LifeTronix
================================================================

WHAT IT DOES
  ESP32 makes its own Wi-Fi (no router needed). Open the dashboard
  on your phone to control 9 LEDs: 20 patterns, speed, brightness,
  play/pause and all on/off.

WIRING (each LED)
  GPIO pin -> 220 ohm resistor -> LED long leg (+)
  LED short leg (-) -> GND

  LED 1-9 -> GPIO 4, 16, 17, 5, 18, 19, 21, 22, 23
  (all on one side; do NOT use RX0 / TX0)

UPLOAD
  Arduino IDE -> install "esp32" core 3.x -> Board: ESP32 Dev Module
  -> Upload. Hold the BOOT button if it stays on "Connecting...".

USE
  1. Join Wi-Fi  ESP32-LED-CHASER   (password 12345678)
  2. Open http://192.168.4.1
  3. Tap a pattern, or use Pause/Play, < >, Speed and Brightness.
  Mode, speed and brightness are saved after restart.

HOW IT WORKS
  renderFrame(mode, step) builds the LED levels, show() applies
  brightness and writes PWM. loop() never blocks, so the web page
  stays fast. The page is stored in this file as PAGE.

CUSTOMISE
  Wi-Fi name/password: WIFI_SSID, WIFI_PASSWORD (min 8 chars)
  LED pins: LED_PINS (also PINS in the page script)
  AUTO switch time: AUTO_DURATION

WARNING
  Strobe and Double Flash can trigger photosensitive seizures.
  Change the default password before public use.
================================================================
*/

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>

// ================================================================
// DASHBOARD PAGE (HTML + CSS + JavaScript)
// Stored in flash and sent to the browser. Works fully offline.
// ================================================================
const char PAGE[] PROGMEM = R"PAGE(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#f4f1ea">
<title>LED Chaser</title>
<style>
:root{--paper:#f4f1ea;--card:#fffdf8;--ink:#1d1b18;--mute:#716b61;--hot:#ff5a1f}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{margin:0;color:var(--ink);font-family:system-ui,sans-serif;
  background:var(--paper) radial-gradient(#d9d3c6 1px,transparent 1px) 0 0/18px 18px}
main{max-width:640px;margin:auto;padding:16px}
header{display:flex;justify-content:space-between;align-items:center;margin:4px 0 16px}
h1{font-size:22px;margin:0;letter-spacing:-.5px}
h2{font:700 11px ui-monospace,monospace;letter-spacing:2px;color:var(--mute);margin:0 0 12px}
.pill{font:700 11px ui-monospace,monospace;border:2px solid var(--ink);border-radius:99px;padding:5px 10px;background:var(--card)}
.pill.off{background:#ffd9d2}
section{background:var(--card);border:2px solid var(--ink);border-radius:14px;box-shadow:5px 5px 0 var(--ink);padding:16px;margin-bottom:18px}
.strip{display:grid;grid-template-columns:repeat(9,1fr);gap:4px;text-align:center}
.led{aspect-ratio:1;width:100%;max-width:42px;margin:auto;border-radius:50%;border:2px solid var(--ink);background:#e4dfd4;position:relative}
.led:after{content:"";position:absolute;inset:0;border-radius:50%;background:var(--hot);box-shadow:0 0 14px 3px #ff8a3d;opacity:var(--v,0)}
.strip b{display:block;font:700 12px ui-monospace,monospace;margin-bottom:4px}
.strip small{font:10px ui-monospace,monospace;color:var(--mute)}
.now{display:flex;align-items:center;gap:8px;margin-top:14px;border-top:2px dashed #cfc8ba;padding-top:12px}
.title{flex:1;text-align:center;min-width:0}
#name{display:block;font-size:20px;font-weight:800}
button.step{width:44px;min-height:44px;font-size:24px;flex:none}
#run{font:700 12px ui-monospace,monospace}
.grid{display:grid;gap:10px}
.ctl{grid-template-columns:2fr 1fr 1fr;margin-bottom:18px}
#live{position:sticky;top:8px;z-index:2;padding:12px}
#live h2{margin-bottom:8px}
button.main{background:var(--ink);color:var(--card)}
.tabs{display:flex;flex-wrap:wrap;gap:6px;margin-bottom:14px}
.tabs button{min-height:36px;padding:0 12px;border-radius:99px;box-shadow:none;font-size:12px}
.tabs button.active{background:var(--ink);color:var(--card)}
[hidden]{display:none!important}
.offline .strip,.offline .now{opacity:.35}
@media(max-height:500px){#live{position:static}}
.modes{grid-template-columns:repeat(2,1fr)}
button{font:700 13px system-ui,sans-serif;color:var(--ink);background:var(--card);border:2px solid var(--ink);border-radius:10px;
  min-height:48px;box-shadow:3px 3px 0 var(--ink);cursor:pointer;transition:transform .08s,box-shadow .08s}
button:active{transform:translate(3px,3px);box-shadow:0 0 0 var(--ink)}
button:focus-visible,input:focus-visible{outline:3px solid #2563eb;outline-offset:2px}
button.active{background:var(--hot)}
.modes button{text-align:left;padding:0 10px}
.modes b{font:700 11px ui-monospace,monospace;opacity:.55;margin-right:8px}
label{display:flex;justify-content:space-between;font-weight:700;font-size:13px}
input{width:100%;accent-color:var(--hot);margin:10px 0 16px;height:28px}
footer{text-align:center;font:10px ui-monospace,monospace;color:var(--mute);padding:6px}
</style>
</head>
<body>
<main>
<header><h1>LED Chaser</h1><span class="pill off" id="link">CONNECTING</span></header>

<section id="live">
  <h2>LIVE STRIP (L = LED NO. / BELOW = GPIO)</h2>
  <div class="strip" id="strip"></div>
  <div class="now"><button class="step" data-step="-1" aria-label="Previous pattern">&lsaquo;</button><div class="title"><span id="name">-</span><span id="run">-</span></div><button class="step" data-step="1" aria-label="Next pattern">&rsaquo;</button></div>
</section>

<div class="grid ctl">
  <button id="play" class="main">Pause</button>
  <button data-cmd="on" id="allOn">All on</button>
  <button data-cmd="off" id="allOff">All off</button>
</div>

<section>
  <label for="speed">Speed <span id="speedOut"></span></label>
  <input id="speed" type="range" min="20" max="500" value="420">
  <label for="bright">Brightness <span id="brightOut"></span></label>
  <input id="bright" type="range" min="0" max="255" value="255" style="margin-bottom:0">
</section>

<section>
  <h2>PATTERNS</h2>
  <div class="tabs" id="tabs"></div>
  <div class="grid modes" id="modes"></div>
</section>

<footer>LifeTronix / ESP32 9-LED CHASER</footer>
</main>
<script>
const NAMES=["Forward Chase","Reverse Chase","Ping Pong","Center Out","Center In","Dual Chase","Running Trail","Fill Left","Fill Right","Strobe","Alternate","Odd to Even","Even to Odd","Comet","Wave","Center Build","Clear Down","Double Flash","Random","AUTO"];
const PINS=[4,16,17,5,18,19,21,22,23];
const $=id=>document.getElementById(id);

PINS.forEach((p,i)=>$("strip").insertAdjacentHTML("beforeend",`<div><b>L${i+1}</b><div class="led"></div><small>${p}</small></div>`));
NAMES.forEach((n,i)=>$("modes").insertAdjacentHTML("beforeend",
  `<button data-mode="${i+1}"><b>${String(i+1).padStart(2,"0")}</b>${n}</button>`));

const GROUPS={All:null,Chase:[1,2,3,6,7,14,15],Center:[4,5,16],Fill:[8,9,17],Flash:[10,11,18],Mix:[12,13,19,20]};
Object.keys(GROUPS).forEach((g,i)=>$("tabs").insertAdjacentHTML("beforeend",
  `<button data-group="${g}" class="${i?"":"active"}">${g}</button>`));
let isRunning=true, current=1;

// One request at a time: the ESP32 web server handles clients one by one.
let queue=Promise.resolve(), pending=0, dragging=null;
function send(url,done){
  pending++;
  queue=queue.then(async()=>{
    const c=new AbortController(), t=setTimeout(()=>c.abort(),2000);
    try{
      const r=await fetch(url,{cache:"no-store",signal:c.signal});
      if(!r.ok) throw 0;
      render(await r.json());
      link(true);
    }catch(e){link(false)}
    finally{clearTimeout(t);pending--;if(done) done()}
  });
}
function link(ok){document.body.classList.toggle("offline",!ok);$("link").textContent=ok?"LIVE":"OFFLINE";$("link").className="pill"+(ok?"":" off")}

function labels(){
  $("speedOut").textContent=(520-$("speed").value)+" ms / step";
  $("brightOut").textContent=Math.round($("bright").value/2.55)+"%";
}
function render(d){
  document.querySelectorAll(".led").forEach((e,i)=>e.style.setProperty("--v",d.leds[i]?Math.sqrt(d.leds[i]/255*d.brightness/255):0));
  $("name").textContent=NAMES[d.mode-1]+(d.mode==20?" / "+NAMES[d.auto-1]:"");
  isRunning=d.running; current=d.mode;
  const allOn=!d.running&&d.leds.every(v=>v==255), allOff=!d.running&&d.leds.every(v=>!v);
  $("run").textContent=d.running?"RUNNING":allOn?"ALL ON":allOff?"ALL OFF":"PAUSED";
  $("play").textContent=d.running?"Pause":"Play";
  $("allOn").classList.toggle("active",allOn);
  $("allOff").classList.toggle("active",allOff);
  document.querySelectorAll("[data-mode]").forEach(b=>b.classList.toggle("active",b.dataset.mode==d.mode));
  // don't fight the user's finger while a slider is in use
  if(dragging!="speed") $("speed").value=520-d.speed;
  if(dragging!="bright") $("bright").value=d.brightness;
  labels();
}

document.addEventListener("click",e=>{
  const b=e.target.closest("button");
  if(!b) return;
  if(navigator.vibrate) navigator.vibrate(15);
  if(b.dataset.group){
    const list=GROUPS[b.dataset.group];
    document.querySelectorAll("[data-group]").forEach(t=>t.classList.toggle("active",t==b));
    document.querySelectorAll("[data-mode]").forEach(m=>m.hidden=!!list&&!list.includes(+m.dataset.mode));
    return;
  }
  if(b.dataset.step){current=(current-1+Number(b.dataset.step)+20)%20+1;send("/mode?m="+current);return}
  if(b.dataset.mode) send("/mode?m="+b.dataset.mode);
  else send("/control?cmd="+(b.id=="play"?(isRunning?"stop":"start"):b.dataset.cmd));
});

// Sliders: send at most one value every 120 ms, always including the last one.
[["speed",v=>"/speed?v="+(520-v)],["bright",v=>"/brightness?v="+v]].forEach(([id,url])=>{
  let timer=0, version=0;
  $(id).addEventListener("input",()=>{
    dragging=id;version++;labels();
    if(!timer) timer=setTimeout(()=>{timer=0;const sent=version;send(url($(id).value),()=>{if(sent==version&&dragging==id) dragging=null})},120);
  });
});

(function poll(){
  if(!pending && !document.hidden) send("/state");
  setTimeout(poll,150);
})();
labels();
</script>
</body>
</html>
)PAGE";

// ================================================================
// SETTINGS
// ================================================================

const char* WIFI_SSID     = "ESP32-LED-CHASER";
const char* WIFI_PASSWORD = "12345678";   // change before real use (min 8 chars)

constexpr uint8_t LED_COUNT = 9;
const uint8_t LED_PINS[LED_COUNT] = {   // all on one side of the board
  4,    // LED 1
  16,    // LED 2
  17,    // LED 3
  5,    // LED 4
  18,    // LED 5
  19,    // LED 6
  21,    // LED 7
  22,    // LED 8
  23    // LED 9
};

constexpr uint8_t AUTO_MODE = 20;
constexpr unsigned long AUTO_DURATION = 5000;

WebServer server(80);
Preferences prefs;
bool dirty = false;              // settings changed, not yet saved
unsigned long changedAt = 0;

uint8_t level[LED_COUNT];        // pattern before master brightness
uint8_t currentMode = 1;
uint8_t autoMode = 1;
uint8_t brightness = 255;
uint16_t speedDelay = 100;
uint16_t stepIndex = 0;
bool running = true;
unsigned long lastFrame = 0;
unsigned long autoTimer = 0;
unsigned long pausedAfter = 0;   // time already spent on the AUTO pattern

// ================================================================
// LED OUTPUT
// ================================================================
// Each frame is built in level[] and written once, so LEDs never blink off mid-update.
void show() {
  for (uint8_t i = 0; i < LED_COUNT; i++)
    ledcWrite(LED_PINS[i], (uint16_t)level[i] * brightness / 255);
}

void fill(uint8_t v) { memset(level, v, sizeof(level)); }

void light(int i, uint8_t v = 255) { level[(i + LED_COUNT) % LED_COUNT] = v; }

// ================================================================
// PATTERNS
// mode = pattern number (1-19), s = step counter
// ================================================================
void renderFrame(uint8_t mode, uint16_t s) {
  static const uint8_t centerOut[9] = {4, 3, 5, 2, 6, 1, 7, 0, 8};
  static const uint8_t centerIn[9]  = {0, 8, 1, 7, 2, 6, 3, 5, 4};
  static const uint8_t oddEven[9]   = {0, 2, 4, 6, 8, 1, 3, 5, 7};
  static const uint8_t evenOdd[9]   = {1, 3, 5, 7, 0, 2, 4, 6, 8};
  static const uint8_t wave[9]      = {255, 200, 90, 25, 4, 4, 25, 90, 200};
  const uint8_t p = s % LED_COUNT;

  fill(0);
  switch (mode) {
    case 1:  light(p); break;
    case 2:  light(LED_COUNT - 1 - p); break;
    case 3:  { uint8_t t = s % 16; light(t < 9 ? t : 16 - t); } break;
    case 4:  light(centerOut[p]); break;
    case 5:  light(centerIn[p]); break;
    case 6:  light(p); light(p + 1); break;
    case 7:  for (int k = 0; k < 3; k++) light(p - k); break;
    case 8:  for (int i = 0; i <= p; i++) light(i); break;
    case 9:  for (int i = 0; i <= p; i++) light(LED_COUNT - 1 - i); break;
    case 10: fill(s % 2 ? 0 : 255); break;
    case 11: for (int i = s % 2; i < LED_COUNT; i += 2) light(i); break;
    case 12: light(oddEven[p]); break;
    case 13: light(evenOdd[p]); break;
    case 14: light(p); light(p - 1, 90); light(p - 2, 30); light(p - 3, 8); break;
    case 15: for (int i = 0; i < LED_COUNT; i++) level[i] = wave[(i - p + LED_COUNT) % LED_COUNT]; break;
    case 16: { int r = s % 5; for (int i = 4 - r; i <= 4 + r; i++) light(i); } break;
    case 17: { int off = s % (LED_COUNT + 1); for (int i = 0; i < LED_COUNT - off; i++) light(i); } break;
    case 18: { uint8_t t = s % 6; fill(t == 0 || t == 2 ? 255 : 0); } break;
    case 19: {
      uint8_t count = random(1, 4);
      while (count) {
        uint8_t i = random(LED_COUNT);
        if (!level[i]) { level[i] = 255; count--; }
      }
    } break;
  }
}

// Start the selected mode again from its first step.
void restartMode() {
  stepIndex = 0;
  autoMode = 1;
  autoTimer = millis();
  lastFrame = millis() - speedDelay;   // draw the first frame immediately
}

// Freeze the animation (used by Stop, All on, All off).
void pauseAnimation() {
  if (running) pausedAfter = millis() - autoTimer;
  running = false;
}

// Called from loop(): draws the next frame when it is due.
void updateAnimation() {
  if (!running) return;
  unsigned long now = millis();
  if (now - lastFrame < speedDelay) return;
  lastFrame = now;

  uint8_t mode = currentMode;
  if (mode == AUTO_MODE) {
    if (now - autoTimer >= AUTO_DURATION) {
      autoMode = autoMode % 19 + 1;
      autoTimer = now;
      stepIndex = 0;
    }
    mode = autoMode;
  }
  renderFrame(mode, stepIndex);
  show();
  // wrap at a common multiple of every cycle length (2,5,6,9,10,16) to avoid jumps
  stepIndex = (stepIndex + 1) % 720;
}

// ================================================================
// SAVED SETTINGS (kept after power off)
// ================================================================
// Saved 3 s after the last change, so dragging a slider does not wear the flash.
void markDirty() { dirty = true; changedAt = millis(); }

void loadSettings() {
  prefs.begin("chaser", false);
  currentMode = constrain(prefs.getUChar("mode", 1), 1, AUTO_MODE);
  speedDelay  = constrain(prefs.getUShort("speed", 100), 20, 500);
  brightness  = prefs.getUChar("bright", 255);
}

void saveSettings() {
  if (!dirty || millis() - changedAt < 3000) return;
  dirty = false;
  prefs.putUChar("mode", currentMode);
  prefs.putUShort("speed", speedDelay);
  prefs.putUChar("bright", brightness);
}

// ================================================================
// WEB SERVER HANDLERS
// ================================================================
// Reads an integer argument; rejects missing, non-numeric or out-of-range values.
bool readArg(const char* name, long lo, long hi, long& out) {
  String s = server.arg(name);
  bool ok = s.length() > 0 && s.length() <= 4;
  for (size_t i = 0; ok && i < s.length(); i++) ok = isDigit(s[i]);
  if (ok) { out = s.toInt(); ok = out >= lo && out <= hi; }
  if (!ok) server.send(400, "text/plain", "Bad value");
  return ok;
}

void sendState() {
  char json[200];
  int n = snprintf(json, sizeof(json),
    "{\"mode\":%u,\"auto\":%u,\"running\":%s,\"speed\":%u,\"brightness\":%u,\"leds\":[",
    currentMode, autoMode, running ? "true" : "false", speedDelay, brightness);
  for (uint8_t i = 0; i < LED_COUNT; i++)
    n += snprintf(json + n, sizeof(json) - n, "%s%u", i ? "," : "", level[i]);
  snprintf(json + n, sizeof(json) - n, "]}");
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void handleMode() {
  long v;
  if (!readArg("m", 1, AUTO_MODE, v)) return;
  currentMode = v;
  markDirty();
  running = true;
  restartMode();
  sendState();
}

void handleSpeed() {
  long v;
  if (!readArg("v", 20, 500, v)) return;
  speedDelay = v;
  markDirty();
  sendState();
}

void handleBrightness() {
  long v;
  if (!readArg("v", 0, 255, v)) return;
  brightness = v;
  markDirty();
  show();
  sendState();
}

void handleControl() {
  String cmd = server.arg("cmd");
  if (cmd == "start") {
    if (!running) autoTimer = millis() - pausedAfter;   // resume AUTO where it paused
    running = true;
  }
  else if (cmd == "stop") { pauseAnimation(); }
  else if (cmd == "on")   { pauseAnimation(); fill(255); show(); }
  else if (cmd == "off")  { pauseAnimation(); fill(0);   show(); }
  else { server.send(400, "text/plain", "Invalid command"); return; }
  sendState();
}

// ================================================================
// SETUP / LOOP
// ================================================================
void setup() {
  Serial.begin(115200);
  delay(300);
  loadSettings();

  for (uint8_t i = 0; i < LED_COUNT; i++) {
    if (!ledcAttach(LED_PINS[i], 5000, 8))
      Serial.printf("PWM failed on GPIO %u\n", LED_PINS[i]);
  }
  fill(0);
  show();

  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(WIFI_SSID, WIFI_PASSWORD)) {
    Serial.println("Access point failed, restarting...");
    delay(2000);
    ESP.restart();
  }

  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html; charset=utf-8", PAGE); });
  server.on("/state", HTTP_GET, sendState);
  server.on("/mode", HTTP_GET, handleMode);
  server.on("/speed", HTTP_GET, handleSpeed);
  server.on("/brightness", HTTP_GET, handleBrightness);
  server.on("/control", HTTP_GET, handleControl);
  server.onNotFound([]() { server.send(404, "text/plain", "Not Found"); });
  server.begin();

  Serial.print("Dashboard: http://");
  Serial.println(WiFi.softAPIP());
  restartMode();
}

void loop() {
  server.handleClient();
  updateAnimation();
  saveSettings();
  delay(1);
}
