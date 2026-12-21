/*
 * ======================================================================================
 * Poultry Farm Curtain Automation - Production Express & WebSocket Gateway
 * Features: JWT Authentication, Dashboard Login API, Secure WSS Endpoint,
 *           State Synchronization, Health Monitoring, 10-Minute Self-Keep-Alive
 * ======================================================================================
 */

const express = require('express');
const http = require('http');
const https = require('https');
const WebSocket = require('ws');
const jwt = require('jsonwebtoken');
const cors = require('cors');
require('dotenv').config();

const PORT = process.env.PORT || 10000;
const JWT_SECRET = process.env.JWT_SECRET;
const DASHBOARD_PASSWORD = process.env.DASHBOARD_PASSWORD || 'PoultryAdmin2025!';
const ADMIN_API_KEY = process.env.ADMIN_API_KEY;

if (!JWT_SECRET) {
    console.error('CRITICAL ERROR: JWT_SECRET environment variable is missing!');
    process.exit(1);
}

const app = express();
app.use(express.json());

// CORS Configuration
const allowedOrigins = process.env.ALLOWED_ORIGIN ? process.env.ALLOWED_ORIGIN.split(',') : ['*'];
app.use(cors({
    origin: allowedOrigins,
    methods: ['GET', 'POST'],
    allowedHeaders: ['Content-Type', 'Authorization', 'x-admin-key']
}));

const server = http.createServer(app);
const wss = new WebSocket.Server({ server, path: '/ws' });

// Global State Storage
const connectedDevices = new Map(); // deviceId -> ws
const connectedClients = new Set(); // ws
const lastTelemetryData = new Map(); // deviceId -> telemetry object

// Health Check Endpoint
app.get('/health', (req, res) => {
    res.status(200).json({
        status: 'OK',
        uptime: process.uptime(),
        timestamp: new Date().toISOString(),
        connectedDevices: connectedDevices.size,
        connectedClients: connectedClients.size
    });
});

// Dashboard Password Login Endpoint
app.post('/api/dashboard-login', (req, res) => {
    const { password } = req.body;

    if (!password) {
        return res.status(400).json({ success: false, message: 'Password is required' });
    }

    if (password !== DASHBOARD_PASSWORD) {
        return res.status(401).json({ success: false, message: 'Invalid dashboard password' });
    }

    // Generate 8-hour client JWT token for authenticated dashboard session
    const token = jwt.sign(
        { role: 'client', clientType: 'dashboard' },
        JWT_SECRET,
        { expiresIn: '8h' }
    );

    console.log('[HTTP AUTH SUCCESS] Issued dashboard client JWT token.');
    return res.status(200).json({
        success: true,
        token,
        message: 'Dashboard login successful'
    });
});

// Protected Device Token Generation Endpoint
app.get('/api/token/generate-device-token', (req, res) => {
    const reqAdminKey = req.headers['x-admin-key'];
    const isDev = process.env.NODE_ENV === 'development';

    if (!isDev && (!ADMIN_API_KEY || reqAdminKey !== ADMIN_API_KEY)) {
        return res.status(401).json({ success: false, message: 'Unauthorized: Valid x-admin-key required' });
    }

    const deviceId = req.query.deviceId || 'POULTRY_001';
    const token = jwt.sign(
        { role: 'device', deviceId },
        JWT_SECRET,
        { expiresIn: '3650d' } // 10 years
    );

    return res.status(200).json({
        success: true,
        deviceId,
        token
    });
});

// Protected Status API
app.get('/api/status', (req, res) => {
    const authHeader = req.headers.authorization;
    const tokenParam = req.query.token;
    const token = authHeader ? authHeader.split(' ')[1] : tokenParam;

    if (!token) {
        return res.status(401).json({ success: false, message: 'Authentication token required' });
    }

    try {
        const decoded = jwt.verify(token, JWT_SECRET);
        if (decoded.role !== 'client') {
            return res.status(403).json({ success: false, message: 'Forbidden: Invalid client role' });
        }

        const deviceId = 'POULTRY_001';
        const deviceWs = connectedDevices.get(deviceId);
        const isDeviceOnline = deviceWs && deviceWs.readyState === WebSocket.OPEN;

        return res.status(200).json({
            success: true,
            deviceOnline: isDeviceOnline,
            telemetry: lastTelemetryData.get(deviceId) || null
        });
    } catch (err) {
        return res.status(401).json({ success: false, message: 'Invalid or expired token' });
    }
});

// Broadcast Telemetry to Web Clients
function broadcastToClients(data) {
    const jsonStr = JSON.stringify(data);
    connectedClients.forEach(client => {
        if (client.readyState === WebSocket.OPEN) {
            client.send(jsonStr);
        }
    });
}

// WebSocket Connection Router
wss.on('connection', (ws, req) => {
    console.log(`[WSS CONNECTED] New client connection from: ${req.socket.remoteAddress}`);

    ws.isAuthenticated = false;
    ws.clientRole = null;
    ws.deviceId = null;

    ws.on('message', (message) => {
        try {
            const data = JSON.parse(message);

            if (data.type === 'AUTH') {
                if (!data.token) {
                    ws.send(JSON.stringify({ type: 'AUTH_RESPONSE', success: false, message: 'Token missing' }));
                    return ws.close(4001, 'Unauthorized');
                }

                jwt.verify(data.token, JWT_SECRET, (err, decoded) => {
                    if (err) {
                        console.error('[WSS AUTH FAILED] JWT verification error:', err.message);
                        ws.send(JSON.stringify({ type: 'AUTH_RESPONSE', success: false, message: 'Invalid JWT Token' }));
                        return ws.close(4001, 'Unauthorized');
                    }

                    ws.isAuthenticated = true;
                    ws.clientRole = decoded.role;

                    if (decoded.role === 'device') {
                        ws.deviceId = decoded.deviceId || 'POULTRY_001';
                        connectedDevices.set(ws.deviceId, ws);
                        console.log(`[AUTH OK] Device registered: ${ws.deviceId}`);

                        ws.send(JSON.stringify({ type: 'AUTH_RESPONSE', success: true, role: 'device' }));

                        broadcastToClients({
                            type: 'STATUS',
                            deviceId: ws.deviceId,
                            deviceOnline: true,
                            data: lastTelemetryData.get(ws.deviceId) || null
                        });
                    } else if (decoded.role === 'client') {
                        connectedClients.add(ws);
                        console.log('[AUTH OK] Web Dashboard Client registered.');

                        ws.send(JSON.stringify({ type: 'AUTH_RESPONSE', success: true, role: 'client' }));

                        const targetDeviceId = 'POULTRY_001';
                        const deviceWs = connectedDevices.get(targetDeviceId);
                        const isOnline = deviceWs && deviceWs.readyState === WebSocket.OPEN;

                        ws.send(JSON.stringify({
                            type: 'STATUS',
                            deviceId: targetDeviceId,
                            deviceOnline: isOnline,
                            data: lastTelemetryData.get(targetDeviceId) || null
                        }));
                    }
                });
            } else {
                if (!ws.isAuthenticated) {
                    return ws.send(JSON.stringify({ type: 'ERROR', message: 'Unauthenticated socket' }));
                }

                if (ws.clientRole === 'device' && data.type === 'STATUS') {
                    lastTelemetryData.set(ws.deviceId, data);
                    broadcastToClients({
                        type: 'STATUS',
                        deviceId: ws.deviceId,
                        deviceOnline: true,
                        data: data
                    });
                } else if (ws.clientRole === 'client') {
                    const targetDeviceId = data.deviceId || 'POULTRY_001';
                    const deviceWs = connectedDevices.get(targetDeviceId);

                    if (deviceWs && deviceWs.readyState === WebSocket.OPEN) {
                        deviceWs.send(JSON.stringify(data));
                        console.log(`[COMMAND FORWARDED] ${data.type} -> ${targetDeviceId}`);
                    } else {
                        ws.send(JSON.stringify({
                            type: 'COMMAND_RESULT',
                            commandId: data.commandId,
                            status: 'ERROR',
                            message: 'Device is offline or disconnected'
                        }));
                    }
                }
            }
        } catch (err) {
            console.error('[WSS MESSAGE ERROR]', err.message);
        }
    });

    ws.on('close', () => {
        if (ws.clientRole === 'device' && ws.deviceId) {
            connectedDevices.delete(ws.deviceId);
            console.log(`[WSS CLOSED] Device disconnected: ${ws.deviceId}`);

            broadcastToClients({
                type: 'STATUS',
                deviceId: ws.deviceId,
                deviceOnline: false
            });
        } else if (ws.clientRole === 'client') {
            connectedClients.delete(ws);
            console.log('[WSS CLOSED] Web Dashboard Client disconnected.');
        }
    });
});

// ==========================================
// AUTOMATED 10-MINUTE KEEP-ALIVE PING
// Keeps Render Free Tier Awake 24/7/365!
// ==========================================
const RENDER_EXTERNAL_URL = process.env.RENDER_EXTERNAL_URL || 'https://poultry-curtain-automation.onrender.com';
setInterval(() => {
    https.get(`${RENDER_EXTERNAL_URL}/health`, (res) => {
        console.log(`[KEEP-ALIVE PING] Server health ping status: ${res.statusCode}`);
    }).on('error', (err) => {
        console.error('[KEEP-ALIVE ERROR]', err.message);
    });
}, 10 * 60 * 1000); // Ping every 10 minutes

server.listen(PORT, () => {
    console.log(`==================================================`);
    console.log(`POULTRY GATEWAY BACKEND LISTENING ON PORT ${PORT}`);
    console.log(`10-Minute Automated Keep-Alive Enabled for Render!`);
    console.log(`==================================================`);
});
