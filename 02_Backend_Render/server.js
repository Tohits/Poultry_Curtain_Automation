
const express = require('express');
const http = require('http');
const WebSocket = require('ws');
const jwt = require('jsonwebtoken');
const cors = require('cors');
const crypto = require('crypto');
require('dotenv').config();

const PORT = process.env.PORT || 10000;
const JWT_SECRET = process.env.JWT_SECRET;
const ADMIN_API_KEY = process.env.ADMIN_API_KEY;
const DASHBOARD_PASSWORD = process.env.DASHBOARD_PASSWORD;

const DEVICE_ID = 'POULTRY_001';
const FRONTEND_ORIGIN = 'https://poultry-curtain-automation.vercel.app';
const JWT_ALGORITHM = 'HS256';

// Required private settings must exist in Render.
if (!JWT_SECRET || !ADMIN_API_KEY || !DASHBOARD_PASSWORD) {
    console.error('CRITICAL: Set JWT_SECRET, ADMIN_API_KEY and DASHBOARD_PASSWORD in Render.');
    process.exit(1);
}

const app = express();
app.disable('x-powered-by');
app.use(express.json({ limit: '10kb' }));

// Allow the deployed dashboard, plus non-browser requests such as PowerShell.
const allowedOrigins = new Set([FRONTEND_ORIGIN]);

app.use(cors({
    origin: (origin, callback) => {
        if (!origin || allowedOrigins.has(origin)) {
            return callback(null, true);
        }
        return callback(new Error('Origin not allowed'));
    },
    methods: ['GET', 'POST'],
    allowedHeaders: ['Content-Type', 'Authorization', 'x-admin-key']
}));

const server = http.createServer(app);
const wss = new WebSocket.Server({ server, path: '/ws' });

const devices = new Map();
const clients = new Set();

let latestDeviceState = {
    deviceId: DEVICE_ID,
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
// AUTHENTICATION HELPERS
// ==========================================

function authenticateDashboard(req, res, next) {
    const authHeader = req.headers.authorization || '';

    if (!authHeader.startsWith('Bearer ')) {
        return res.status(401).json({
            success: false,
            message: 'Dashboard login required'
        });
    }

    const token = authHeader.slice(7);

    try {
        const decoded = jwt.verify(token, JWT_SECRET, {
            algorithms: [JWT_ALGORITHM]
        });

        if (
            decoded.role !== 'client' ||
            decoded.clientId !== 'POULTRY_DASHBOARD'
        ) {
            return res.status(403).json({
                success: false,
                message: 'Dashboard access denied'
            });
        }

        req.dashboard = decoded;
        next();

    } catch (error) {
        return res.status(401).json({
            success: false,
            message: 'Invalid or expired dashboard token'
        });
    }
}

function safePasswordCompare(input, expected) {
    if (typeof input !== 'string' || typeof expected !== 'string') {
        return false;
    }

    const inputBuffer = Buffer.from(input);
    const expectedBuffer = Buffer.from(expected);

    if (inputBuffer.length !== expectedBuffer.length) {
        return false;
    }

    return crypto.timingSafeEqual(inputBuffer, expectedBuffer);
}

// Simple in-memory login attempt limit.
const loginAttempts = new Map();
const LOGIN_WINDOW_MS = 15 * 60 * 1000;
const LOGIN_MAX_ATTEMPTS = 10;

function isLoginRateLimited(ip) {
    const now = Date.now();
    const record = loginAttempts.get(ip);

    if (!record || now - record.windowStart >= LOGIN_WINDOW_MS) {
        loginAttempts.set(ip, {
            windowStart: now,
            count: 1
        });
        return false;
    }

    if (record.count >= LOGIN_MAX_ATTEMPTS) {
        return true;
    }

    record.count += 1;
    return false;
}

// ==========================================
// COMMAND VALIDATION
// ==========================================

function buildCommandPayload(command, target, commandId) {
    if (command === 'SET_POSITION') {
        if (
            typeof target !== 'number' ||
            !Number.isFinite(target) ||
            target < 0 ||
            target > 100
        ) {
            return {
                error: 'Invalid target position. Enter a number from 0 to 100.'
            };
        }

        return {
            payload: {
                type: 'SET_POSITION',
                deviceId: DEVICE_ID,
                target,
                commandId
            }
        };
    }

    if (
        command === 'STOP' ||
        command === 'START_HOMING' ||
        command === 'CLEAR_FAULT'
    ) {
        return {
            payload: {
                type: command,
                deviceId: DEVICE_ID,
                commandId
            }
        };
    }

    return {
        error: 'Unknown command'
    };
}

function makeCommandId() {
    return `cmd_${Date.now()}_${crypto.randomBytes(4).toString('hex')}`;
}

function sendToClients(payload) {
    const message = JSON.stringify(payload);

    clients.forEach(client => {
        if (client.readyState === WebSocket.OPEN) {
            client.send(message);
        }
    });
}

// ==========================================
// REST API ENDPOINTS
// ==========================================

// Public health check. Does not expose device network details.
app.get('/health', (req, res) => {
    res.status(200).json({
        status: 'OK',
        uptime: process.uptime(),
        timestamp: new Date().toISOString()
    });
});

// Dashboard login: password exchanged for an 8-hour token.
app.post('/api/dashboard-login', (req, res) => {
    const ip = req.ip || req.socket.remoteAddress || 'unknown';

    if (isLoginRateLimited(ip)) {
        return res.status(429).json({
            success: false,
            message: 'Too many login attempts. Try again later.'
        });
    }

    const password = req.body && req.body.password;

    if (!safePasswordCompare(password, DASHBOARD_PASSWORD)) {
        return res.status(401).json({
            success: false,
            message: 'Incorrect dashboard password'
        });
    }

    const token = jwt.sign(
        {
            role: 'client',
            clientId: 'POULTRY_DASHBOARD'
        },
        JWT_SECRET,
        {
            algorithm: JWT_ALGORITHM,
            expiresIn: '8h'
        }
    );

    res.set('Cache-Control', 'no-store');

    return res.json({
        success: true,
        token,
        expiresIn: '8h'
    });
});

// Device token generation: admin key required.
app.get('/api/token/generate-device-token', (req, res) => {
    const suppliedAdminKey = req.headers['x-admin-key'];

    if (
        !ADMIN_API_KEY ||
        suppliedAdminKey !== ADMIN_API_KEY
    ) {
        return res.status(401).json({
            success: false,
            message: 'Unauthorized'
        });
    }

    const token = jwt.sign(
        {
            role: 'device',
            deviceId: DEVICE_ID
        },
        JWT_SECRET,
        {
            algorithm: JWT_ALGORITHM,
            expiresIn: '365d'
        }
    );

    res.set('Cache-Control', 'no-store');

    return res.json({
        success: true,
        deviceId: DEVICE_ID,
        token
    });
});

// Device status is only available to an authenticated dashboard.
app.get('/api/status', authenticateDashboard, (req, res) => {
    return res.json({
        success: true,
        data: latestDeviceState,
        deviceOnline: devices.has(DEVICE_ID)
    });
});

// HTTP motor commands require an authenticated dashboard.
app.post('/api/control', authenticateDashboard, (req, res) => {
    const { command, target } = req.body || {};

    const commandId = makeCommandId();
    const result = buildCommandPayload(command, target, commandId);

    if (result.error) {
        return res.status(400).json({
            success: false,
            message: result.error
        });
    }

    const deviceWs = devices.get(DEVICE_ID);

    if (!deviceWs || deviceWs.readyState !== WebSocket.OPEN) {
        return res.status(503).json({
            success: false,
            message: 'NodeMCU device is offline'
        });
    }

    try {
        deviceWs.send(JSON.stringify(result.payload));

        return res.json({
            success: true,
            message: `Command ${command} sent`,
            commandId
        });

    } catch (error) {
        console.error('[CONTROL ERROR]', error.message);

        return res.status(503).json({
            success: false,
            message: 'Could not send command to device'
        });
    }
});

// ==========================================
// WEBSOCKET GATEWAY
// ==========================================

wss.on('connection', (ws, req) => {
    const origin = req.headers.origin;

    // Browsers must come from the deployed dashboard.
    // NodeMCU connections normally have no Origin header.
    if (origin && !allowedOrigins.has(origin)) {
        ws.close(1008, 'Origin not allowed');
        return;
    }

    const ip = req.headers['x-forwarded-for'] || req.socket.remoteAddress;
    console.log(`[WSS CONNECT] Connection from ${ip}`);

    let socketType = 'UNKNOWN';
    let assignedDeviceId = null;

    ws.on('message', (message) => {
        let data;

        try {
            data = JSON.parse(message.toString());

            if (!data || typeof data !== 'object' || Array.isArray(data)) {
                throw new Error('Message must be a JSON object');
            }

        } catch (error) {
            ws.send(JSON.stringify({
                type: 'ERROR',
                message: 'Invalid JSON message'
            }));
            return;
        }

        // ------------------------------
        // AUTHENTICATION
        // ------------------------------

        if (data.type === 'AUTH') {
            if (socketType !== 'UNKNOWN') {
                ws.close(1008, 'Already authenticated');
                return;
            }

            if (typeof data.token !== 'string' || !data.token) {
                ws.send(JSON.stringify({
                    type: 'AUTH_RESPONSE',
                    success: false,
                    message: 'Missing token'
                }));
                ws.close();
                return;
            }

            let decoded;

            try {
                decoded = jwt.verify(data.token, JWT_SECRET, {
                    algorithms: [JWT_ALGORITHM]
                });

            } catch (error) {
                console.error('[AUTH FAILED]', error.message);

                ws.send(JSON.stringify({
                    type: 'AUTH_RESPONSE',
                    success: false,
                    message: 'Invalid or expired token'
                }));
                ws.close();
                return;
            }

            // NodeMCU device authentication.
            if (
                decoded.role === 'device' &&
                decoded.deviceId === DEVICE_ID
            ) {
                socketType = 'DEVICE';
                assignedDeviceId = DEVICE_ID;

                const previousDevice = devices.get(DEVICE_ID);

                if (previousDevice && previousDevice !== ws) {
                    previousDevice.close(4001, 'Device reconnected');
                }

                devices.set(DEVICE_ID, ws);

                console.log(`[AUTH OK] Device registered: ${DEVICE_ID}`);

                ws.send(JSON.stringify({
                    type: 'AUTH_RESPONSE',
                    success: true,
                    role: 'device',
                    deviceId: DEVICE_ID
                }));

                sendToClients({
                    type: 'STATUS',
                    data: latestDeviceState,
                    deviceOnline: true
                });

                return;
            }

            // Dashboard authentication.
            if (
                decoded.role === 'client' &&
                decoded.clientId === 'POULTRY_DASHBOARD'
            ) {
                socketType = 'CLIENT';
                clients.add(ws);

                console.log('[AUTH OK] Dashboard connected');

                ws.send(JSON.stringify({
                    type: 'AUTH_RESPONSE',
                    success: true,
                    role: 'client'
                }));

                ws.send(JSON.stringify({
                    type: 'STATUS',
                    data: latestDeviceState,
                    deviceOnline: devices.has(DEVICE_ID)
                }));

                return;
            }

            ws.send(JSON.stringify({
                type: 'AUTH_RESPONSE',
                success: false,
                message: 'Access denied'
            }));

            ws.close();
            return;
        }

        // No other messages are accepted before authentication.
        if (socketType === 'UNKNOWN') {
            ws.send(JSON.stringify({
                type: 'ERROR',
                message: 'Authentication required'
            }));
            return;
        }

        // ------------------------------
        // DEVICE STATUS UPDATES
        // ------------------------------

        if (socketType === 'DEVICE' && data.type === 'STATUS') {
            latestDeviceState = {
                ...latestDeviceState,
                ...data,
                deviceId: assignedDeviceId,
                lastUpdated: new Date().toISOString()
            };

            sendToClients({
                type: 'STATUS',
                data: latestDeviceState,
                deviceOnline: true
            });

            return;
        }

        // ------------------------------
        // DEVICE COMMAND RESULTS
        // ------------------------------

        if (socketType === 'DEVICE' && data.type === 'COMMAND_RESULT') {
            sendToClients(data);
            return;
        }

        // ------------------------------
        // AUTHENTICATED DASHBOARD COMMANDS
        // ------------------------------

        if (
            socketType === 'CLIENT' &&
            (
                data.type === 'SET_POSITION' ||
                data.type === 'STOP' ||
                data.type === 'START_HOMING' ||
                data.type === 'CLEAR_FAULT'
            )
        ) {
            if (data.deviceId && data.deviceId !== DEVICE_ID) {
                ws.send(JSON.stringify({
                    type: 'COMMAND_RESULT',
                    status: 'ERROR',
                    message: 'Unknown device'
                }));
                return;
            }

            const deviceWs = devices.get(DEVICE_ID);

            if (!deviceWs || deviceWs.readyState !== WebSocket.OPEN) {
                ws.send(JSON.stringify({
                    type: 'COMMAND_RESULT',
                    status: 'ERROR',
                    message: 'NodeMCU device is offline'
                }));
                return;
            }

            const commandId = makeCommandId();
            const result = buildCommandPayload(
                data.type,
                data.target,
                commandId
            );

            if (result.error) {
                ws.send(JSON.stringify({
                    type: 'COMMAND_RESULT',
                    status: 'ERROR',
                    message: result.error
                }));
                return;
            }

            try {
                deviceWs.send(JSON.stringify(result.payload));

                console.log(
                    `[ROUTED] ${data.type} sent to ${DEVICE_ID}`
                );

            } catch (error) {
                console.error('[ROUTING ERROR]', error.message);

                ws.send(JSON.stringify({
                    type: 'COMMAND_RESULT',
                    status: 'ERROR',
                    message: 'Could not send command to device'
                }));
            }
        }
    });

    ws.on('close', () => {
        if (socketType === 'DEVICE' && assignedDeviceId) {
            // Do not let an old connection remove a newer connection.
            if (devices.get(assignedDeviceId) === ws) {
                devices.delete(assignedDeviceId);

                console.log(`[DISCONNECT] Device ${assignedDeviceId} offline.`);

                sendToClients({
                    type: 'STATUS',
                    data: {
                        ...latestDeviceState,
                        moving: false,
                        motorState: 'offline'
                    },
                    deviceOnline: false
                });
            }

        } else if (socketType === 'CLIENT') {
            clients.delete(ws);
            console.log('[DISCONNECT] Dashboard disconnected.');
        }
    });

    ws.on('error', (error) => {
        console.error('[WS ERROR]', error.message);
    });
});

// ==========================================
// START SERVER
// ==========================================

server.listen(PORT, () => {
    console.log('==================================================');
    console.log(`POULTRY AUTOMATION BACKEND ACTIVE ON PORT ${PORT}`);
    console.log('WebSocket endpoint: /ws');
    console.log('Dashboard authentication: enabled');
    console.log('Device authentication: enabled');
    console.log('==================================================');
});
