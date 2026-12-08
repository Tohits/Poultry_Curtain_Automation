# Smart Poultry Farm Curtain Automation System

## System Overview
An end-to-end IoT system designed to automate manual winch-operated poultry farm side curtains using a **1 HP 230V AC Single-Phase Geared Motor**, **Two Separate Single-Channel Relay Modules**, **Wi-Fi Captive Portal Access Point**, an **Incremental Rotary Encoder** for position feedback, **Limit Switches**, **Interlocked Reversing Contactors**, and a cloud-controlled **NodeMCU ESP8266** microcontroller connected via secure WebSocket (WSS) to a Node.js backend hosted on Render and a Next.js web application hosted on Vercel.

---

## Directory Structure
```text
Poultry_Curtain_Automation/
├── 01_Frontend_Vercel/          # Next.js + Tailwind CSS Web Dashboard (Vercel)
│   ├── app/                    # Next.js App Router page & layout
│   ├── components/             # React UI Components (Curtain Control, Status Cards)
│   ├── public/                 # Static assets
│   ├── package.json            # Frontend dependencies
│   └── README.md               # Vercel deployment guide
│
├── 02_Backend_Render/           # Node.js + Express + WebSocket Gateway (Render)
│   ├── server.js               # Central WSS server & REST API
│   ├── package.json            # Backend dependencies
│   ├── .env.example            # Environment variables template
│   └── README.md               # Render deployment guide
│
├── 03_NodeMCU_ESP8266/          # Microcontroller Firmware (Arduino C++)
│   ├── Poultry_Controller/     # Main Arduino sketch directory
│   │   ├── Poultry_Controller.ino # Final Firmware (Quadrature ISR, Relays D1/D2, Captive Portal)
│   │   ├── config.h            # Final Pin Config (D1 OPEN, D2 CLOSE, D5 ENC A, D6 ENC B)
│   │   └── README.md           # Flashing & setup instructions
│   └── libraries/              # Required libraries specification & notes
│
├── 04_Hardware_Design/          # Electrical & Mechanical Engineering Specs
│   ├── wiring_diagram/         # Electrical schematics & Encoder Signal Conditioning
│   ├── motor_control/          # 1 HP motor, reversing contactor & overload specs
│   ├── encoder/                # Rotary encoder mounting & pulse calibration
│   └── component_list/         # Complete Bill of Materials (BOM)
│
├── 05_Documentation/            # Technical Specifications & Manuals
│   ├── project_architecture.md # System architecture, data flow & security model
│   ├── installation_guide.md   # Physical & software setup guide
│   ├── configuration_guide.md # Calibration, homing & network setup
│   └── troubleshooting.md     # Error codes, fault diagnosis & maintenance
│
├── 06_Testing/                  # Test Procedures & Validation Specs
│   ├── frontend_tests/         # UI & WebSocket client test cases
│   ├── backend_tests/          # REST API & WSS mock testing
│   └── hardware_tests/         # Bench test procedure for motor, relays & encoder
│
├── .gitignore                   # Git exclusion rules
└── PROJECT_README.md            # Overall project roadmap and overview
```

---

## Final Hardware Pin Configuration
- **RELAY_OPEN_PIN**: NodeMCU **D1 / GPIO5**
- **RELAY_CLOSE_PIN**: NodeMCU **D2 / GPIO4**
- **ENCODER_A_PIN**: NodeMCU **D5 / GPIO14** (Hardware Interrupt)
- **ENCODER_B_PIN**: NodeMCU **D6 / GPIO12** (Hardware Interrupt)
- **PIN_OPEN_LIMIT**: NodeMCU **D7 / GPIO13**
- **PIN_CLOSE_LIMIT**: NodeMCU **D0 / GPIO16**
- **PIN_OVERLOAD_FAULT**: NodeMCU **D4 / GPIO2**
- **PIN_ESTOP**: NodeMCU **D3 / GPIO0**

---

## Encoder & Motor Control Specifications
1. **Interrupt-Based Quadrature Decoding**: Hardware interrupts on D5 and D6 with `ICACHE_RAM_ATTR`.
2. **Direction Tracking**: Clockwise (Opening) and Counter-Clockwise (Closing) movement decoding.
3. **Accurate Pulse Counter**: High-precision pulse count accumulator with software glitch suppression (`5us`).
4. **Target Calculation**: Target count mapped from the 0–100% mobile web slider.
5. **Auto Relay Cutoff**: De-energizes both relays (`OFF`/`OFF`) when target pulse count is reached.
6. **Dual Relay Protection**: Prevents simultaneous activation of D1 and D2 in software and hardware interlocks.
7. **Boot Safety**: Forces both relays `OFF` during boot and reset.
8. **Signal Conditioning**: `INPUT_PULLUP` and level shifting guide for 5V NPN / Push-Pull encoders.

---

## Development Progress
- [x] Final Hardware Pin Configuration Implemented (`D1`, `D2`, `D5`, `D6`)
- [x] Quadrature Interrupt Decoding (Clockwise & Counter-Clockwise) Added
- [x] Encoder Signal Conditioning & Glitch Filtering Configured
- [x] Target Position Calculation & Relay Auto-Cutoff Verified
- [x] Dual Relay Simultaneous Activation Prevention Verified
- [x] Boot Relay OFF Protection Verified
- [x] Updated `config.h`, `Poultry_Controller.ino`, `wiring_diagram.md`, `PROJECT_README.md`
