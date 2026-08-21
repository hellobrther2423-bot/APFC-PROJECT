# ⚡ APFC Smart System — ESP32

**Automatic Power Factor Correction** project using an ESP32 microcontroller.
The ESP32 hosts a real-time web dashboard over its own Wi-Fi access point — no internet or router required.

🌐 **[Live Demo →](https://YOUR-USERNAME.github.io/YOUR-REPO-NAME)**
*(Replace with your GitHub Pages link after setup — see below)*

---

## What It Does

| Feature | Detail |
|---|---|
| **Detects** low power factor (PF < 0.95) via a current sensor |
| **Corrects** it by switching a capacitor bank relay |
| **Shows** real-time metrics on a web dashboard served from the ESP32 |
| **Works offline** — ESP32 acts as its own Wi-Fi access point (Captive Portal) |

---

## Hardware

| Component | Pin |
|---|---|
| Capacitor bank relay | GPIO **26** |
| Fault simulation button | GPIO **4** |
| ACS712 current sensor | GPIO **34** (ADC) |
| Supply voltage | 220 V AC |

> **Calibration factor:** `0.05` — adjust in code for your ACS712 variant (5A / 20A / 30A).

### Wiring Diagram

```
ACS712 OUT  ─────── GPIO 34
Relay IN    ─────── GPIO 26
Sim Button  ─────── GPIO 4 ──── GND  (uses INPUT_PULLUP)
```

---

## Dashboard Preview

The dashboard shows live readings at 400 ms refresh:

- **Power Factor (PF)** — color-coded bar (green ≥ 0.95 / amber > 0.80 / red < 0.80)
- **Real current** (A), **Apparent power** (VA), **Reactive power** (VAR), **Real power** (W)
- **Relay status** — animated toggle showing capacitor bank state
- **Event log** — timestamped system events
- **PF trend chart** — last 40 readings

---

## How to Use (Hardware)

### 1. Flash the firmware

1. Open `firmware/APFC_Dashboard.ino` in **Arduino IDE**
2. Install required libraries via Library Manager:
   - `WiFi` (built-in with ESP32 board package)
   - `WebServer` (built-in)
   - `DNSServer` (built-in)
3. Select board: **ESP32 Dev Module**
4. Upload

### 2. Connect to the dashboard

1. On your phone or laptop, connect to Wi-Fi: **`APFC_Project_Mustafa`** (no password)
2. A captive portal may open automatically — if not, open a browser and go to **`192.168.4.1`**
3. The dashboard loads and updates live

### 3. Simulate a fault

- Press the button on **GPIO 4** → PF drops to 0.65, correction cycle starts
- Release → system returns to normal

---

## Project Structure

```
📁 APFC-Project/
├── 📁 firmware/
│   └── APFC_Dashboard.ino   ← ESP32 firmware (flash this)
├── 📁 docs/
│   └── index.html           ← Standalone demo dashboard (GitHub Pages)
└── README.md
```

---

## Enabling the Live Demo (GitHub Pages)

1. Push this repo to GitHub
2. Go to **Settings → Pages**
3. Under *Source*, select **Deploy from a branch**
4. Set branch to `main`, folder to `/docs`
5. Click **Save** — your demo will be live at:
   `https://YOUR-USERNAME.github.io/YOUR-REPO-NAME`
6. Update the link at the top of this README

---

## License

MIT — free to use, modify, and share.

---

*Built with ESP32 · Arduino IDE · Vanilla JS*
