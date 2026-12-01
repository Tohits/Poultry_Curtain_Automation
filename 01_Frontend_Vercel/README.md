# Vercel Frontend Dashboard - Poultry Curtain Automation

## Overview
This web application is built with **Next.js 14** and **Tailwind CSS** to provide a responsive, real-time control interface for poultry farm operators on mobile phones, tablets, and desktop browsers.

---

## Key Capabilities
- **Real-time Position Monitoring**: Displays live curtain opening percentage (0-100%) and encoder raw pulse counts.
- **Motor Control Slider**: Allows operators to set smooth target positions or quick pre-set percentages (0%, 30%, 70%, 100%).
- **Instant Emergency Stop**: Hardware-priority immediate stop trigger button.
- **Homing & Calibration Routine**: One-click homing trigger to calibrate zero position against the physical closed limit switch.
- **Fault Diagnostics**: Clear visual alerts for thermal overload, e-stop trips, stall detection, or direction mismatch.

---

## Local Development Instructions

### 1. Install Dependencies
```bash
npm install
```

### 2. Run Local Development Server
```bash
npm run dev
```
Open `http://localhost:3000` in your browser.

---

## Deployment to Vercel

1. Push your repository to GitHub.
2. Go to [Vercel Dashboard](https://vercel.com/new).
3. Import your repository and choose `01_Frontend_Vercel` as the project root.
4. Click **Deploy**.

After deployment, update `components/CurtainControl.js` to point `DEFAULT_WS_URL` to your production Render WebSocket server (`wss://YOUR-RENDER-BACKEND.onrender.com/ws`).
