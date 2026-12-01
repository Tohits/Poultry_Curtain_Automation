# Render Backend Gateway - Poultry Curtain Automation

## Overview
This backend service runs on **Render** (Node.js runtime) and acts as the secure WebSocket gateway and REST API mediator between the **NodeMCU ESP8266 microcontroller** on the farm and the **Next.js Web Dashboard** on Vercel.

---

## Features
- **Secure WebSockets (`wss://`)**: Handles real-time bi-directional telemetry and motor commands.
- **JWT Authentication**: Validates device authentication token on connection.
- **Bi-directional Command Routing**: Seamlessly routes client `SET_POSITION`, `STOP`, and `START_HOMING` commands to NodeMCU.
- **Live Telemetry Broadcasting**: Pushes high-frequency position, encoder count, and fault status updates to all web clients.

---

## Local Development & Testing

### 1. Install Dependencies
```bash
npm install
```

### 2. Configure Environment Variables
Copy `.env.example` to `.env`:
```bash
cp .env.example .env
```

### 3. Start Local Server
```bash
npm run dev
```
The server will start on `http://localhost:10000` (WebSocket endpoint: `ws://localhost:10000/ws`).

---

## Render Deployment Instructions

1. Push code to your GitHub repository.
2. Log into [Render Dashboard](https://dashboard.render.com).
3. Click **New +** -> **Web Service**.
4. Connect your GitHub repository and select the `02_Backend_Render` directory as root directory.
5. Set the following build settings:
   - **Environment**: `Node`
   - **Build Command**: `npm install`
   - **Start Command**: `node server.js`
6. Add Environment Variables:
   - `JWT_SECRET`: (Your secure JWT secret phrase)
   - `NODE_ENV`: `production`
7. Click **Create Web Service**.

Your backend URL will be: `https://YOUR-RENDER-BACKEND.onrender.com`
Your WebSocket URL will be: `wss://YOUR-RENDER-BACKEND.onrender.com/ws`
