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
│   │   ├── Poultry_Controller.ino # Firmware (Captive Portal, Relays, Quadrature ISR, Safety)
│   │   ├── config.h            # Pin definitions (D1 OPEN, D2 CLOSE), AP config & calibration
│   │   └── README.md           # Captive portal instructions, board settings & flashing
│   └── libraries/              # Required libraries specification & notes
│
├── 04_Hardware_Design/          # Electrical & Mechanical Engineering Specs
│   ├── wiring_diagram/         # Electrical schematics for 2 Single-Channel Relays & Contactors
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

## Hardware Configuration Summary
- **Microcontroller**: NodeMCU ESP8266 (ESP-12E/12F)
- **Wi-Fi Provisioning**: **Built-in Captive Portal AP (`Poultry-Curtain-AP` / `192.168.4.1`)** with EEPROM storage
- **Relay Modules**: **Two Separate Single-Channel Relay Modules**
  - **Relay 1 (OPEN)**: NodeMCU D1 / GPIO5
  - **Relay 2 (CLOSE)**: NodeMCU D2 / GPIO4
- **Position Feedback**: Incremental Quadrature Rotary Encoder (D5/D6, 0-2000 count range)
- **Motor Switching**: Low-Voltage Signal Driving 230V AC Interlocked Reversing Contactor Panel (KM1/KM2)
- **Cloud Gateway**: Node.js + Express + `ws` WSS server on Render with JWT Device Authentication
- **User Interface**: Next.js 14 Responsive Web App with real-time WebSocket updates on Vercel

---

## Development Progress
- [x] Folder Structure Created on Desktop
- [x] Built-in Wi-Fi Captive Portal (`192.168.4.1`) & EEPROM Storage Implemented
- [x] Two Single-Channel Relay Modules Pin & Firmware Logic Implemented
- [x] Telemetry Update (ESP Status, Wi-Fi Name, IP Address) Added
- [x] Interlock & Dead-Time (1000ms) Direction Delay Enforced
- [x] Hardwired Emergency Stop & Safety Shutdown Logic Added
- [x] Homing Validation Requirement after Reset Implemented
- [x] Node.js + Express WebSocket Relay Gateway Implemented
- [x] Next.js Dashboard UI Implemented
- [x] Wiring & Contactor Schematics Updated
