#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

const int relayPin = 26;
const int simButtonPin = 4;
const int currentSensorPin = 34;

const float VOLTAGE = 220.0;
const float CALIBRATION_FACTOR = 0.05;
float realAmps = 0.0;
float apparentPower = 0.0;
float currentPF = 1.0;

bool isSimulating = false;
String sysStatus = "Normal";
String capStatus = "OFF";

const char* ssid = "APFC_Project_Mustafa";
const char* password = "";

const byte DNS_PORT = 53;
DNSServer dnsServer;
WebServer server(80);

// ==========================================
// DASHBOARD HTML — Professional Dark UI
// ==========================================
const char PAGE_HTML[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>APFC Monitor</title>
<link href="https://fonts.googleapis.com/css2?family=DM+Mono:wght@400;500&family=Syne:wght@400;600;700&display=swap" rel="stylesheet">
<style>
  *, *::before, *::after { box-sizing: border-box; margin: 0; padding: 0; }

  :root {
    --bg: #0a0c10;
    --bg2: #111318;
    --bg3: #181b22;
    --border: rgba(255,255,255,0.07);
    --border2: rgba(255,255,255,0.12);
    --text: #e8eaf0;
    --muted: #666a78;
    --dim: #3a3e4a;
    --green: #00e5a0;
    --green-dim: rgba(0,229,160,0.12);
    --amber: #ffb340;
    --amber-dim: rgba(255,179,64,0.12);
    --red: #ff4f5e;
    --red-dim: rgba(255,79,94,0.12);
    --blue: #4f9eff;
    --blue-dim: rgba(79,158,255,0.10);
    --radius: 12px;
    --radius-sm: 8px;
  }

  body {
    background: var(--bg);
    color: var(--text);
    font-family: 'Syne', sans-serif;
    min-height: 100vh;
    padding: 24px 20px 40px;
  }

  /* ---- HEADER ---- */
  .header {
    display: flex;
    align-items: flex-start;
    justify-content: space-between;
    margin-bottom: 28px;
    flex-wrap: wrap;
    gap: 12px;
  }
  .header-left h1 {
    font-size: 22px;
    font-weight: 700;
    letter-spacing: -0.3px;
    color: #fff;
  }
  .header-left p {
    font-size: 12px;
    color: var(--muted);
    margin-top: 3px;
    font-family: 'DM Mono', monospace;
    font-weight: 400;
  }
  .live-pill {
    display: flex;
    align-items: center;
    gap: 7px;
    background: var(--green-dim);
    border: 1px solid rgba(0,229,160,0.2);
    border-radius: 20px;
    padding: 6px 14px;
    font-size: 11px;
    font-family: 'DM Mono', monospace;
    color: var(--green);
    font-weight: 500;
  }
  .live-dot {
    width: 6px;
    height: 6px;
    border-radius: 50%;
    background: var(--green);
    animation: blink 1.4s ease-in-out infinite;
  }
  @keyframes blink { 0%,100%{opacity:1} 50%{opacity:0.2} }

  /* ---- STATUS BANNER ---- */
  .banner {
    border-radius: var(--radius);
    border: 1px solid var(--border2);
    padding: 14px 18px;
    display: flex;
    align-items: center;
    justify-content: space-between;
    margin-bottom: 20px;
    transition: background 0.5s, border-color 0.5s;
    flex-wrap: wrap;
    gap: 10px;
  }
  .banner-left { display: flex; align-items: center; gap: 12px; }
  .banner-icon {
    width: 36px; height: 36px;
    border-radius: var(--radius-sm);
    display: flex; align-items: center; justify-content: center;
    font-size: 18px;
    flex-shrink: 0;
  }
  .banner-title { font-size: 14px; font-weight: 600; }
  .banner-sub { font-size: 11px; color: var(--muted); margin-top: 1px; font-family: 'DM Mono', monospace; }
  .banner-pf {
    font-family: 'DM Mono', monospace;
    font-size: 28px;
    font-weight: 500;
    transition: color 0.4s;
  }

  /* ---- GRID ---- */
  .grid { display: grid; grid-template-columns: repeat(2, 1fr); gap: 14px; margin-bottom: 14px; }
  @media(min-width: 600px) { .grid { grid-template-columns: repeat(4, 1fr); } }

  .card {
    background: var(--bg2);
    border: 1px solid var(--border);
    border-radius: var(--radius);
    padding: 16px;
    position: relative;
    overflow: hidden;
  }
  .card::before {
    content: '';
    position: absolute;
    top: 0; left: 0; right: 0;
    height: 2px;
    border-radius: var(--radius) var(--radius) 0 0;
    opacity: 0;
    transition: opacity 0.4s;
  }
  .card.accent-green::before { background: var(--green); opacity: 1; }
  .card.accent-amber::before { background: var(--amber); opacity: 1; }
  .card.accent-red::before   { background: var(--red);   opacity: 1; }
  .card.accent-blue::before  { background: var(--blue);  opacity: 1; }

  .card-label {
    font-size: 10px;
    letter-spacing: 0.8px;
    text-transform: uppercase;
    color: var(--muted);
    margin-bottom: 10px;
    font-family: 'DM Mono', monospace;
  }
  .card-value {
    font-family: 'DM Mono', monospace;
    font-size: 24px;
    font-weight: 500;
    color: #fff;
    line-height: 1;
    transition: color 0.4s;
  }
  .card-unit {
    font-size: 12px;
    color: var(--muted);
    font-weight: 400;
    margin-left: 2px;
  }
  .card-sub {
    font-size: 10px;
    color: var(--dim);
    margin-top: 6px;
    font-family: 'DM Mono', monospace;
  }

  /* ---- PF BAR ---- */
  .pf-section { background: var(--bg2); border: 1px solid var(--border); border-radius: var(--radius); padding: 16px; margin-bottom: 14px; }
  .pf-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 12px; }
  .pf-label { font-size: 10px; letter-spacing: 0.8px; text-transform: uppercase; color: var(--muted); font-family: 'DM Mono', monospace; }
  .pf-zones { display: flex; gap: 0; border-radius: 6px; overflow: hidden; height: 6px; background: var(--bg3); margin-bottom: 6px; position: relative; }
  .pf-track-wrap { position: relative; height: 6px; border-radius: 6px; background: var(--bg3); overflow: hidden; margin-bottom: 8px; }
  .pf-fill { height: 100%; border-radius: 6px; transition: width 0.5s cubic-bezier(.4,0,.2,1), background 0.5s; }
  .pf-markers { display: flex; justify-content: space-between; font-family: 'DM Mono', monospace; font-size: 10px; color: var(--dim); }
  .pf-marker-line { position: absolute; top: -4px; width: 1px; height: 14px; background: rgba(255,255,255,0.15); }

  /* ---- RELAY / STATUS ---- */
  .row2 { display: grid; grid-template-columns: 1fr 1fr; gap: 14px; margin-bottom: 14px; }
  .relay-card { background: var(--bg2); border: 1px solid var(--border); border-radius: var(--radius); padding: 16px; }
  .relay-indicator {
    width: 48px; height: 24px;
    border-radius: 12px;
    background: var(--bg3);
    border: 1px solid var(--border2);
    position: relative;
    margin-bottom: 10px;
    transition: background 0.4s, border-color 0.4s;
  }
  .relay-knob {
    width: 18px; height: 18px;
    border-radius: 50%;
    background: var(--dim);
    position: absolute;
    top: 2px; left: 3px;
    transition: transform 0.4s cubic-bezier(.4,0,.2,1), background 0.4s;
  }
  .relay-on .relay-indicator { background: rgba(0,229,160,0.15); border-color: rgba(0,229,160,0.3); }
  .relay-on .relay-knob { transform: translateX(24px); background: var(--green); }
  .relay-label { font-size: 10px; letter-spacing: 0.8px; text-transform: uppercase; color: var(--muted); font-family: 'DM Mono', monospace; margin-bottom: 4px; }
  .relay-state { font-size: 15px; font-weight: 600; }

  .chip {
    display: inline-block;
    padding: 3px 10px;
    border-radius: 20px;
    font-size: 11px;
    font-family: 'DM Mono', monospace;
    font-weight: 500;
    margin-top: 6px;
  }
  .chip-green { background: var(--green-dim); color: var(--green); }
  .chip-amber { background: var(--amber-dim); color: var(--amber); }
  .chip-red   { background: var(--red-dim);   color: var(--red);   }
  .chip-blue  { background: var(--blue-dim);  color: var(--blue);  }

  /* ---- LOG ---- */
  .log-section { background: var(--bg2); border: 1px solid var(--border); border-radius: var(--radius); padding: 16px; }
  .log-header { display: flex; align-items: center; justify-content: space-between; margin-bottom: 10px; }
  .log-title { font-size: 10px; letter-spacing: 0.8px; text-transform: uppercase; color: var(--muted); font-family: 'DM Mono', monospace; }
  .log-box { font-family: 'DM Mono', monospace; font-size: 11px; max-height: 100px; overflow-y: auto; display: flex; flex-direction: column-reverse; }
  .log-row { display: flex; gap: 10px; padding: 3px 0; border-bottom: 1px solid var(--border); }
  .log-ts { color: var(--dim); flex-shrink: 0; }
  .log-green { color: var(--green); }
  .log-amber { color: var(--amber); }
  .log-red { color: var(--red); }

  /* ---- FOOTER ---- */
  .footer { display: flex; justify-content: space-between; margin-top: 24px; font-family: 'DM Mono', monospace; font-size: 10px; color: var(--dim); flex-wrap: wrap; gap: 6px; }

  /* scrollbar */
  ::-webkit-scrollbar { width: 4px; }
  ::-webkit-scrollbar-track { background: transparent; }
  ::-webkit-scrollbar-thumb { background: var(--dim); border-radius: 2px; }
</style>
</head>
<body>

<div class="header">
  <div class="header-left">
    <h1>APFC Monitor</h1>
    <p>ESP32 · AP Mode · 192.168.4.1</p>
  </div>
  <div class="live-pill"><div class="live-dot"></div>LIVE</div>
</div>

<!-- Status Banner -->
<div class="banner" id="banner">
  <div class="banner-left">
    <div class="banner-icon" id="bannerIcon">⚡</div>
    <div>
      <div class="banner-title" id="bannerTitle">System Normal</div>
      <div class="banner-sub" id="bannerSub">Capacitor bank · OFF</div>
    </div>
  </div>
  <div class="banner-pf" id="bannerPF">PF 1.00</div>
</div>

<!-- Metric Cards -->
<div class="grid">
  <div class="card accent-green" id="cardAmps">
    <div class="card-label">Real Current</div>
    <div class="card-value"><span id="amps">—</span><span class="card-unit">A</span></div>
    <div class="card-sub">RMS · ACS712</div>
  </div>
  <div class="card accent-blue" id="cardPower">
    <div class="card-label">Apparent Power</div>
    <div class="card-value"><span id="power">—</span><span class="card-unit">VA</span></div>
    <div class="card-sub">S = V × I</div>
  </div>
  <div class="card accent-amber" id="cardReactive">
    <div class="card-label">Reactive Power</div>
    <div class="card-value"><span id="reactive">—</span><span class="card-unit">VAR</span></div>
    <div class="card-sub">Q = √(S²−P²)</div>
  </div>
  <div class="card accent-green" id="cardReal">
    <div class="card-label">Real Power</div>
    <div class="card-value"><span id="realPow">—</span><span class="card-unit">W</span></div>
    <div class="card-sub">P = S × PF</div>
  </div>
</div>

<!-- PF Bar -->
<div class="pf-section">
  <div class="pf-header">
    <span class="pf-label">Power Factor</span>
    <span style="font-family:'DM Mono',monospace;font-size:11px;color:var(--muted);">Target ≥ 0.95</span>
  </div>
  <div class="pf-track-wrap">
    <div class="pf-fill" id="pfFill" style="width:100%;background:var(--green);"></div>
    <div class="pf-marker-line" style="left:80%;"></div>
    <div class="pf-marker-line" style="left:95%;"></div>
  </div>
  <div class="pf-markers">
    <span>0.50</span><span>0.65</span><span>0.80</span><span>0.95</span><span>1.00</span>
  </div>
</div>

<!-- Relay + Status -->
<div class="row2">
  <div class="relay-card" id="relayCard">
    <div class="relay-label">Capacitor Relay</div>
    <div class="relay-indicator"><div class="relay-knob"></div></div>
    <div class="relay-state" id="relayState">Open</div>
    <div class="chip chip-green" id="relayChip">Relay · Pin 26</div>
  </div>
  <div class="relay-card">
    <div class="relay-label">System Status</div>
    <div style="font-size:18px;font-weight:600;margin:10px 0 6px;" id="sysStatus">Normal</div>
    <div class="chip chip-green" id="sysChip">Optimal</div>
  </div>
</div>

<!-- Log -->
<div class="log-section">
  <div class="log-header">
    <span class="log-title">Event Log</span>
    <span style="font-family:'DM Mono',monospace;font-size:10px;color:var(--dim);" id="logCount">0 events</span>
  </div>
  <div class="log-box" id="logBox"></div>
</div>

<div class="footer">
  <span>APFC Project · Mustafa</span>
  <span id="footerTs">—</span>
</div>

<script>
  var logEntries = [];
  var logCount = 0;

  function addLog(msg, cls) {
    var d = new Date();
    var ts = pad(d.getHours())+':'+pad(d.getMinutes())+':'+pad(d.getSeconds());
    logEntries.unshift({ts:ts, msg:msg, cls:cls||'green'});
    if(logEntries.length > 40) logEntries.pop();
    renderLog();
  }

  function pad(n){ return n < 10 ? '0'+n : ''+n; }

  function renderLog() {
    var box = document.getElementById('logBox');
    box.innerHTML = '';
    logEntries.forEach(function(e) {
      var row = document.createElement('div');
      row.className = 'log-row';
      row.innerHTML = '<span class="log-ts">'+e.ts+'</span><span class="log-'+e.cls+'">'+e.msg+'</span>';
      box.appendChild(row);
    });
    logCount++;
    document.getElementById('logCount').textContent = logEntries.length + ' events';
  }

  function pfColor(pf) {
    if(pf >= 0.95) return 'var(--green)';
    if(pf > 0.80)  return 'var(--amber)';
    return 'var(--red)';
  }

  function updateUI(d) {
    var pf = parseFloat(d.pf);
    var amps = parseFloat(d.amps);
    var S = parseFloat(d.power);
    var P = (S * pf).toFixed(1);
    var Q = Math.sqrt(Math.max(0, S*S - P*P)).toFixed(1);
    var col = pfColor(pf);
    var pct = Math.max(0, Math.min(100, ((pf - 0.50) / 0.50) * 100));

    document.getElementById('amps').textContent = amps.toFixed(3);
    document.getElementById('power').textContent = S.toFixed(1);
    document.getElementById('reactive').textContent = Q;
    document.getElementById('realPow').textContent = P;

    document.getElementById('pfFill').style.width = pct.toFixed(1) + '%';
    document.getElementById('pfFill').style.background = col;
    document.getElementById('bannerPF').textContent = 'PF ' + pf.toFixed(2);
    document.getElementById('bannerPF').style.color = col;

    var banner = document.getElementById('banner');
    var relayCard = document.getElementById('relayCard');
    var relayState = document.getElementById('relayState');
    var relayChip = document.getElementById('relayChip');
    var sysStatus = document.getElementById('sysStatus');
    var sysChip = document.getElementById('sysChip');
    var bannerTitle = document.getElementById('bannerTitle');
    var bannerSub = document.getElementById('bannerSub');
    var bannerIcon = document.getElementById('bannerIcon');

    if(d.status === 'Normal' || d.status === 'Optimized') {
      banner.style.background = 'rgba(0,229,160,0.05)';
      banner.style.borderColor = 'rgba(0,229,160,0.2)';
      bannerIcon.textContent = '✓';
    } else if(d.status === 'Correcting...') {
      banner.style.background = 'rgba(255,179,64,0.05)';
      banner.style.borderColor = 'rgba(255,179,64,0.2)';
      bannerIcon.textContent = '↻';
    } else {
      banner.style.background = 'rgba(255,79,94,0.05)';
      banner.style.borderColor = 'rgba(255,79,94,0.2)';
      bannerIcon.textContent = '!';
    }

    bannerTitle.textContent = d.status;
    bannerSub.textContent = 'Capacitor bank · ' + d.cap;

    if(d.cap !== 'OFF') {
      relayCard.classList.add('relay-on');
      relayState.textContent = 'Closed';
      relayChip.className = 'chip chip-green';
      relayChip.textContent = 'Active · Pin 26';
    } else {
      relayCard.classList.remove('relay-on');
      relayState.textContent = 'Open';
      relayChip.className = 'chip chip-amber';
      relayChip.textContent = 'Idle · Pin 26';
    }

    sysStatus.textContent = d.status;
    if(pf >= 0.95) {
      sysChip.className = 'chip chip-green';
      sysChip.textContent = 'Optimal';
    } else if(pf > 0.80) {
      sysChip.className = 'chip chip-amber';
      sysChip.textContent = 'Correcting';
    } else {
      sysChip.className = 'chip chip-red';
      sysChip.textContent = 'Critical';
    }

    var now = new Date();
    document.getElementById('footerTs').textContent =
      'Last update: ' + pad(now.getHours())+':'+pad(now.getMinutes())+':'+pad(now.getSeconds());
  }

  var lastStatus = '';
  var lastCap = '';

  setInterval(function() {
    fetch('/data')
      .then(function(r){ return r.json(); })
      .then(function(d) {
        updateUI(d);
        if(d.status !== lastStatus) {
          var cls = 'green';
          if(d.status === 'Fault Detected!') cls = 'red';
          else if(d.status === 'Correcting...') cls = 'amber';
          addLog(d.status + ' — PF: ' + parseFloat(d.pf).toFixed(2), cls);
          lastStatus = d.status;
        }
        if(d.cap !== lastCap) {
          addLog('Capacitor bank → ' + d.cap, d.cap === 'OFF' ? 'green' : 'amber');
          lastCap = d.cap;
        }
      })
      .catch(function() {
        document.getElementById('bannerTitle').textContent = 'Connection lost';
      });
  }, 400);
</script>
</body>
</html>
)=====";

// ==========================================
// Server handlers
// ==========================================
void handleRoot() {
  server.send(200, "text/html", PAGE_HTML);
}

void handleData() {
  String json = "{";
  json += "\"amps\":\"" + String(realAmps, 3) + "\",";
  json += "\"power\":\"" + String(apparentPower, 1) + "\",";
  json += "\"pf\":\"" + String(currentPF, 2) + "\",";
  json += "\"status\":\"" + sysStatus + "\",";
  json += "\"cap\":\"" + capStatus + "\"";
  json += "}";
  server.send(200, "application/json", json);
}

void handleCaptivePortal() {
  server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString(), true);
  server.send(302, "text/plain", "");
}

// ==========================================
// Current sensor
// ==========================================
float getRealCurrent() {
  int maxValue = 0;
  int minValue = 4095;
  uint32_t start_time = millis();
  while ((millis() - start_time) < 50) {
    int readValue = analogRead(currentSensorPin);
    if (readValue > maxValue) maxValue = readValue;
    if (readValue < minValue) minValue = readValue;
  }
  float peakToPeak = (maxValue - minValue) * (3.3 / 4095.0);
  float currentRMS = (peakToPeak / 2.0) * 0.707 * CALIBRATION_FACTOR;
  return currentRMS;
}

// ==========================================
// Setup
// ==========================================
void setup() {
  Serial.begin(115200);
  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, LOW);
  pinMode(simButtonPin, INPUT_PULLUP);

  WiFi.softAP(ssid, password);
  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP IP: "); Serial.println(IP);

  dnsServer.start(DNS_PORT, "*", IP);

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.onNotFound(handleCaptivePortal);
  server.begin();
  Serial.println("Server started.");
}

// ==========================================
// Loop
// ==========================================
void loop() {
  dnsServer.processNextRequest();
  server.handleClient();

  int simState = digitalRead(simButtonPin);
  realAmps = getRealCurrent();
  apparentPower = VOLTAGE * realAmps;

  if (simState == HIGH) {
    digitalWrite(relayPin, LOW);
    currentPF = 1.0;
    sysStatus = "Normal";
    capStatus = "OFF";
    isSimulating = false;
  } else {
    if (!isSimulating) {
      isSimulating = true;
      currentPF = 0.65;
      sysStatus = "Fault Detected!";
      capStatus = "Connecting...";
      digitalWrite(relayPin, HIGH);
    } else {
      sysStatus = "Correcting...";
      capStatus = "ON (Active)";
      if (currentPF < 0.95) {
        currentPF += 0.03;
        if (currentPF > 0.95) currentPF = 0.95;
      } else {
        sysStatus = "Optimized";
      }
    }
  }

  delay(200);
}
