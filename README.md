# 💡 ESP32 LED Chaser
 
Control 9 LEDs and 20 patterns from your phone with no internet. **ESP32 LED Chaser** creates its own Wi-Fi hotspot and shows a control dashboard in your browser. No app is needed.
 
---
 
## ✨ Features
 
- 📶 Works fully offline with its own Wi-Fi hotspot
- 🎛️ 20 LED patterns, including an **AUTO** mode
- ⚡ Speed control from 20 to 500 ms per step
- 🔆 Brightness control using PWM
- ⏯️ Pause, Play, All ON and All OFF
- ◀ ▶ Previous and next pattern buttons with filter tabs
- 👁️ Live LED strip on the dashboard (L1 to L9 with GPIO numbers)
- 💾 Mode, speed and brightness are saved after restart
- 📱 Light, mobile-friendly design
- 📚 No extra libraries needed
 
---
 
## 🛠️ Hardware Required
 
| Component | Quantity |
|-----------|:--------:|
| ESP32 Development Board (WROOM) | 1 |
| 5 mm LED (red or yellow glow best at 3.3 V) | 9 |
| 220 Ω Resistor | 9 |
| Breadboard | 1 |
| Jumper Wires | 12 to 15 |
| USB Data Cable | 1 |
| USB Power Source (charger or power bank) | 1 |
 
---
 
## 🔌 Circuit Diagram
 
![ESP32 LED Chaser Circuit Diagram](circuit.webp)
 
Connect each LED like this:
 
```
GPIO pin ──[ 220 Ω ]──► LED long leg (+)
                        LED short leg (−) ──► GND
```
 
| LED | GPIO | Board Label |
|-----|:----:|-------------|
| L1 | 4 | D4 |
| L2 | 16 | RX2 |
| L3 | 17 | TX2 |
| L4 | 5 | D5 |
| L5 | 18 | D18 |
| L6 | 19 | D19 |
| L7 | 21 | D21 |
| L8 | 22 | D22 |
| L9 | 23 | D23 |
 
All nine pins are on one side of the board. Connect every LED's short leg to the same **GND** line.
 
> ⚠️ Never connect an LED without a resistor, never use 5V or VIN for the LEDs, and do not use **RX0 / TX0** (used for upload and the Serial Monitor). Boards with an ESP32-WROVER chip usually cannot use GPIO 16 and 17.
 
---
 
## 💻 Software Requirements
 
- Arduino IDE
- **esp32 by Espressif Systems** board package (version 3.x)
 
Built-in libraries used: `WiFi`, `WebServer`, `Preferences`
 
---
 
## 🚀 Getting Started
 
1. Download this repository (**Code → Download ZIP**) and extract it, or clone it.
2. Open `ledanimation.ino` in Arduino IDE. It must be inside a folder named `ledanimation`.
3. Change `WIFI_PASSWORD` in the sketch (at least 8 characters).
4. Connect the ESP32 with the USB cable.
5. Select these under **Tools**:
 
| Setting | Value |
|---------|-------|
| Board | ESP32 Dev Module |
| Upload Speed | 921600 |
| Port | Your ESP32's COM port |
 
6. Click **Upload**.
7. Open the Serial Monitor at **115200 baud** to see the dashboard address.
 
---
 
## 📲 How to Use
 
1. Connect your phone or computer to the Wi-Fi network **ESP32-LED-CHASER** using your password.
2. If the phone says there is no internet, choose to stay connected.
3. Open **http://192.168.4.1** in Chrome or Safari.
4. Tap any pattern to start it.
5. Use **Pause / Play** to freeze or resume, and **‹ ›** to change patterns.
6. Move the **Speed** and **Brightness** sliders.
7. Use **All on** or **All off** to hold every LED on or off.
 
---
 
## 🎨 Patterns
 
| # | Pattern | # | Pattern |
|:-:|---------|:-:|---------|
| 1 | Forward Chase | 11 | Alternate |
| 2 | Reverse Chase | 12 | Odd to Even |
| 3 | Ping Pong | 13 | Even to Odd |
| 4 | Center Out | 14 | Comet |
| 5 | Center In | 15 | Wave |
| 6 | Dual Chase | 16 | Center Build |
| 7 | Running Trail | 17 | Clear Down |
| 8 | Fill Left | 18 | Double Flash |
| 9 | Fill Right | 19 | Random |
| 10 | Strobe | 20 | AUTO |
 
AUTO plays patterns 1 to 19, five seconds each, then repeats.
 
---
 
## 📟 Dashboard Status
 
| Label | Meaning |
|-------|---------|
| LIVE | Dashboard is connected to the ESP32 |
| OFFLINE | Connection lost |
| RUNNING | A pattern is playing |
| PAUSED | Pattern is frozen |
| ALL ON / ALL OFF | LEDs are held on or off |
 
---
 
## ⚙️ Customization
 
| Setting | Default | Purpose |
|---------|---------|---------|
| `WIFI_SSID` | ESP32-LED-CHASER | Wi-Fi name |
| `WIFI_PASSWORD` | 12345678 | Wi-Fi password |
| `LED_PINS` | 4, 16, 17, 5, 18, 19, 21, 22, 23 | LED pins (also update `PINS` in the page script) |
| `AUTO_DURATION` | 5000 | Milliseconds per pattern in AUTO mode |
 
---
 
## 📌 Limitations
 
- Exactly 9 LEDs unless you edit the code
- Settings are saved about 3 seconds after the last change
- The preview on the page may skip steps at very high speeds
- Uses plain HTTP, so share the Wi-Fi password only with people you trust
- Strobe and Double Flash can trigger photosensitive seizures
 
---
 
## ⚠️ Troubleshooting
 
| Problem | Solution |
|---------|----------|
| Wi-Fi network not visible | Check the Serial Monitor and press the **EN** button |
| Page doesn't open | Stay connected to ESP32-LED-CHASER and turn off mobile data |
| One LED doesn't light | Check the long leg faces the resistor, and check the resistor and GPIO wire |
| All LEDs look dim | Use red or yellow LEDs, or two 220 Ω resistors in parallel |
| LEDs flicker | Push the wires and resistors firmly into the breadboard |
| Upload to board fails | Check the cable and port, or hold **BOOT** while uploading starts |
| Compile error | Check that the board is ESP32 Dev Module and read the first `error:` line |
 
---
 
## ⭐ Support
 
If you found this project helpful, consider giving this repository a **⭐ Star**.
 
Your support helps **LifeTronix** create more open-source Arduino, ESP32, IoT, and Robotics projects.
 
---
 
## 📄 License
 
This project is licensed under the **MIT License**.
 
---
 
<p align="center">
Made with ❤️ by <strong>LifeTronix</strong>
</p>
