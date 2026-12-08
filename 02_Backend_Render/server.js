const express = require('express');
const http = require('http');
const WebSocket = require('ws');
const jwt = require('jsonwebtoken');
const cors = require('cors');
require('dotenv').config();

const PORT = process.env.PORT || 10000;
const JWT_SECRET = process.env.JWT_SECRET;
const ADMIN_API_KEY = process.env.ADMIN_API_KEY;

// SECURITY CHECK: Require JWT_SECRET from environment
if (!JWT_SECRET) {
    console.error('CRITICAL SECURITY ERROR: JWT_SECRET environment variable is not defined!');
    console.error('Please configure JWT_SECRET in your .env or Render dashboard environment settings.');
    process.exit(1);
}

const app = express();
app.use(express.json());
app.use(cors());

const server = http.createServer(app);
const wss = new WebSocket.Server({ server, path: '/ws' });

// Active connections storage
const devices = new Map(); // deviceId -> ws
const clients = new Set(); // client ws set

let latestDeviceState = {
    deviceId: 'POULTRY_001',
    position: 0,
    targetPosition: 0,
    encoderCount: 0,
    motorState: 'stopped',
    moving: false,
    calibrated: false,
    fault: false,
    faultReason: '',
    wifiSsid: 'Not Connected',
    ipAddress: '0.0.0.0',
    lastUpdated: new Date().toISOString()
};

// ==========================================
// REST API ENDPOINTS
// ==========================================
app.get('/health', (req, res) => {
    res.status(200).json({
        status: 'OK',
        uptime: process.uptime(),
        timestamp: new Date().toISOString(),
        connectedDevices: devices.size,
        connectedClients: clients.size
    });
});

app.get('/api/status', (req, res) => {
    res.json({
        success: true,
        data: latestDeviceState,
        deviceOnline: devices.has('POULTRY_001')
    });
});

app.post('/api/control', (req, res) => {
    const { command, target, deviceId = 'POULTRY_001' } = req.body;

    const deviceWs = devices.get(deviceId);
    if (!deviceWs || deviceWs.readyState !== WebSocket.OPEN) {
        return res.status(503).json({ success: false, message: 'Device POULTRY_001 is offline' });
    }

    const commandId = `cmd_${Date.now()}_${Math.random().toString(36).substr(2, 5)}`;

    let payload = {};
    if (command === 'SET_POSITION') {
        if (target === undefined || target < 0 || target > 100) {
            return res.status(400).json({ success: false, message: 'Invalid target position (0-100)' });
        }
        payload = { type: 'SET_POSITION', deviceId, target, commandId };
    } else if (command === 'STOP') {
        payload = { type: 'STOP', deviceId, commandId };
    } else if (command === 'START_HOMING') {
        payload = { type: 'START_HOMING', deviceId, commandId };
    } else if (command === 'CLEAR_FAULT') {
        payload = { type: 'CLEAR_FAULT', deviceId, commandId };
    } else {
        return res.status(400).json({ success: false, message: 'Unknown command' });
    }

    deviceWs.send(JSON.stringify(payload));
    res.json({ success: true, message: `Command ${command} sent to ${deviceId}`, commandId });
});

// SECURED Device Token Generation Endpoint (Admin Key or Development Mode Only)
app.get('/api/token/generate-device-token', (req, res) => {
    const reqAdminKey = req.headers['x-admin-key'];
    const isDev = process.env.NODE_ENV === 'development';

    if (!isDev && (!ADMIN_API_KEY || reqAdminKey !== ADMIN_API_KEY)) {
        return res.status(401).json({ success: false, message: 'Unauthorized: Valid x-admin-key required' });
    }

    const token = jwt.sign(
        { role: 'device', deviceId: 'POULTRY_001' },
        JWT_SECRET,
        { expiresIn: '365d' }
    );
    res.json({ success: true, deviceId: 'POULTRY_001', token });
});
app.get('/api/token/generate-client-token', (req, res) => {
  const adminKey = req.headers['x-admin-key'];

  if (!ADMIN_API_KEY || adminKey !== ADMIN_API_KEY) {
    return res.status(401).json({
      success: false,
      message: 'Unauthorized'
    });
  }

  const token = jwt.sign(
    { role: 'client', clientId: 'POULTRY_DASHBOARD' },
    JWT_SECRET,
    { expiresIn: '8h' }
  );

  res.json({
    success: true,
    token,
    expiresIn: '8h'
  });
});
// Dashboard login: exchange password for a temporary token
app.post('/api/dashboard-login', (req, res) => {
  const { password } = req.body;

  if (
    !process.env.DASHBOARD_PASSWORD ||
    password !== process.env.DASHBOARD_PASSWORD
  ) {
    return res.status(401).json({
      success: false,
      message: 'Incorrect dashboard password'
    });
  }

  const token = jwt.sign(
    { role: 'client', clientId: 'POULTRY_DASHBOARD' },
    JWT_SECRET,
    { expiresIn: '8h' }
  );

  res.json({
    success: true,
    token,
    expiresIn: '8h'
  });
});
// ==========================================
// WEBSOCKET GATEWAY & ROUTING
// ==========================================
wss.on('connection', (ws, req) => {
    const ip = req.headers['x-forwarded-for'] || req.socket.remoteAddress;
    console.log(`[WSS CONNECT] Incoming connection from IP: ${ip}`);

    let socketType = 'UNKNOWN';
    let assignedDeviceId = null;

    ws.on('message', (message) => {
        try {
            const data = JSON.parse(message.toString());

            if (data.type === 'AUTH') {
                const { token } = data;
                if (!token) {
                    ws.send(JSON.stringify({ type: 'AUTH_RESPONSE', success: false, message: 'Missing token' }));
                    ws.close();
                    return;
                }

                try {
                    const decoded = jwt.verify(token, JWT_SECRET);

                    if (decoded.role === 'device') {
                        socketType = 'DEVICE';
                        assignedDeviceId = decoded.deviceId || 'POULTRY_001';
                        devices.set(assignedDeviceId, ws);
                        console.log(`[AUTH OK] Device registered: ${assignedDeviceId}`);

                        ws.send(JSON.stringify({
                            type: 'AUTH_RESPONSE',
                            success: true,
                            role: 'device',
                            deviceId: assignedDeviceId
                        }));
                    } else if (decoded.role === 'client' || data.clientAuth === true) {
                        socketType = 'CLIENT';
                        clients.add(ws);
                        console.log(`[AUTH OK] Web App Client connected.`);

                        ws.send(JSON.stringify({
                            type: 'AUTH_RESPONSE',
                            success: true,
                            role: 'client'
                        }));

                        ws.send(JSON.stringify({
                            type: 'STATUS',
                            data: latestDeviceState,
                            deviceOnline: devices.has('POULTRY_001')
                        }));
                    }
                } catch (err) {
                    console.error(`[AUTH FAILED] JWT verification failed: ${err.message}`);
                    ws.send(JSON.stringify({ type: 'AUTH_RESPONSE', success: false, message: 'Invalid JWT Token' }));
                    ws.close();
                }
                return;
            }

            if (socketType === 'UNKNOWN') {
                ws.send(JSON.stringify({ type: 'ERROR', message: 'Send AUTH message first' }));
                return;
            }

            if (socketType === 'DEVICE' && data.type === 'STATUS') {
                latestDeviceState = {
                    ...latestDeviceState,
                    ...data,
                    lastUpdated: new Date().toISOString()
                };

                const broadcastPayload = JSON.stringify({
                    type: 'STATUS',
                    data: latestDeviceState,
                    deviceOnline: true
                });

                clients.forEach(client => {
                    if (client.readyState === WebSocket.OPEN) {
                        client.send(broadcastPayload);
                    }
                });
            }

            if (socketType === 'DEVICE' && data.type === 'COMMAND_RESULT') {
                const broadcastPayload = JSON.stringify(data);
                clients.forEach(client => {
                    if (client.readyState === WebSocket.OPEN) {
                        client.send(broadcastPayload);
                    }
                });
            }

            if (socketType === 'CLIENT' && (data.type === 'SET_POSITION' || data.type === 'STOP' || data.type === 'START_HOMING' || data.type === 'CLEAR_FAULT')) {
                const targetDevice = data.deviceId || 'POULTRY_001';
                const deviceWs = devices.get(targetDevice);

                if (deviceWs && deviceWs.readyState === WebSocket.OPEN) {
                    deviceWs.send(JSON.stringify(data));
                    console.log(`[ROUTED] Command ${data.type} routed to ${targetDevice}`);
                } else {
                    ws.send(JSON.stringify({
                        type: 'COMMAND_RESULT',
                        status: 'ERROR',
                        message: `Device ${targetDevice} is currently offline`
                    }));
                }
            }

        } catch (err) {
            console.error(`[WS ERROR] Invalid message format: ${err.message}`);
        }
    });

    ws.on('close', () => {
        if (socketType === 'DEVICE' && assignedDeviceId) {
            devices.delete(assignedDeviceId);
            console.log(`[DISCONNECT] Device ${assignedDeviceId} offline.`);

            const offlinePayload = JSON.stringify({
                type: 'STATUS',
                data: { ...latestDeviceState, moving: false, motorState: 'offline' },
                deviceOnline: false
            });

            clients.forEach(client => {
                if (client.readyState === WebSocket.OPEN) {
                    client.send(offlinePayload);
                }
            });
        } else if (socketType === 'CLIENT') {
            clients.delete(ws);
            console.log(`[DISCONNECT] Web App Client disconnected.`);
        }
    });
});

server.listen(PORT, () => {
    console.log(`==================================================`);
    console.log(`POULTRY AUTOMATION BACKEND SERVER ACTIVE ON PORT ${PORT}`);
    console.log(`WebSocket Gateway: wss://0.0.0.0:${PORT}/ws`);
    console.log(`==================================================`);
});
