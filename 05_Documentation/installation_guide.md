# Installation & Assembly Guide

## 1. Mechanical & Winch Assembly
1. Mount the **1 HP Geared Electric Motor** firmly to the farm curtain support frame using heavy-duty M10 steel bolts.
2. Connect the motor gearbox output shaft to the existing curtain hand winch drum using a flexible steel shaft coupling.
3. Mount the **Incremental Rotary Encoder** on the rear output shaft of the winch drum using a flexible jaw coupling. Secure the encoder housing to prevent rotation.
4. Install the **Fully Open Limit Switch** at the top curtain travel stop position.
5. Install the **Fully Closed Limit Switch** at the bottom curtain resting frame.

---

## 2. Electrical Wiring Setup
1. Mount the control enclosure box within 2 meters of the winch motor.
2. Install the **NodeMCU ESP8266**, **2-Channel Relay Board**, **230V DIN Rail Power Supply**, and **Reversing Contactor Panel** inside the IP65 enclosure.
3. Wire high-voltage 230V AC lines according to `04_Hardware_Design/wiring_diagram/wiring_diagram.md`.
4. Wire low-voltage 3.3V/5V sensor lines for encoder channels A/B, limit switches, and emergency stop button.
5. Connect shielded cables to ground at one end to prevent electrical noise from motor starter spikes.

---

## 3. Backend Deployment (Render)
1. Deploy `02_Backend_Render` to Render web service.
2. Configure `JWT_SECRET` in Render dashboard environment settings.
3. Obtain your backend domain URL (e.g., `poultry-backend.onrender.com`).

---

## 4. Microcontroller Flashing (NodeMCU ESP8266)
1. Open `03_NodeMCU_ESP8266/Poultry_Controller/config.h` in Arduino IDE.
2. Enter your Wi-Fi credentials (`WIFI_SSID`, `WIFI_PASSWORD`).
3. Set `WS_HOST` to your Render backend domain.
4. Generate a device token using `GET /api/token/generate-device-token` on your backend, and paste it into `DEVICE_JWT_TOKEN`.
5. Flash firmware to NodeMCU ESP8266.

---

## 5. Web App Deployment (Vercel)
1. Deploy `01_Frontend_Vercel` to Vercel.
2. Update `components/CurtainControl.js` with your production `wss://` Render URL.
