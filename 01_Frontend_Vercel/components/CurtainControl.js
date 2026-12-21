'use client';

import React, { useState, useEffect, useRef } from 'react';

const DEFAULT_WS_HOST = 'poultry-curtain-automation.onrender.com';

export default function CurtainControl() {
  const [wsHost, setWsHost] = useState(DEFAULT_WS_HOST);
  const [passwordInput, setPasswordInput] = useState('');
  const [clientToken, setClientToken] = useState('');
  const [authenticated, setAuthenticated] = useState(false);
  const [loginError, setLoginError] = useState('');
  const [loggingIn, setLoggingIn] = useState(false);

  const [connected, setConnected] = useState(false);
  const [deviceOnline, setDeviceOnline] = useState(false);
  const [targetSlider, setTargetSlider] = useState(50);
  const [deviceState, setDeviceState] = useState({
    position: 0,
    targetPosition: 0,
    encoderCount: 0,
    motorState: 'stopped',
    moving: false,
    calibrated: true,
    fault: false,
    faultReason: '',
    wifiSsid: 'Connected',
    ipAddress: '0.0.0.0'
  });
  const [logs, setLogs] = useState([]);

  const wsRef = useRef(null);

  const addLog = (msg) => {
    setLogs(prev => [`[${new Date().toLocaleTimeString()}] ${msg}`, ...prev.slice(0, 49)]);
  };

  // Login handler
  const handleLogin = async (e) => {
    e.preventDefault();
    if (!passwordInput) {
      setLoginError('Please enter dashboard password');
      return;
    }

    setLoggingIn(true);
    setLoginError('');

    try {
      const res = await fetch(`https://${wsHost}/api/dashboard-login`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ password: passwordInput })
      });

      const data = await res.json();
      if (data.success && data.token) {
        setClientToken(data.token);
        sessionStorage.setItem('poultry_dashboard_token', data.token);
        addLog('Dashboard authenticated successfully via HTTPS.');
        connectWebSocket(data.token);
      } else {
        setLoginError(data.message || 'Invalid password');
      }
    } catch (err) {
      setLoginError('Backend server was waking up from sleep. Please click "Log In to Dashboard" again now.');
    } finally {
      setLoggingIn(false);
    }
  };

  const handleLogout = () => {
    setClientToken('');
    setAuthenticated(false);
    sessionStorage.removeItem('poultry_dashboard_token');
    if (wsRef.current) wsRef.current.close();
    addLog('Logged out of dashboard.');
  };

  const connectWebSocket = (tokenToUse) => {
    const activeToken = tokenToUse || clientToken || sessionStorage.getItem('poultry_dashboard_token');
    if (!activeToken) return;

    if (wsRef.current) wsRef.current.close();

    const wsUrl = `wss://${wsHost}/ws`;
    addLog(`Connecting to WebSocket Gateway: ${wsUrl}`);
    const ws = new WebSocket(wsUrl);

    ws.onopen = () => {
      setConnected(true);
      addLog('WebSocket connected. Transmitting JWT Auth Token...');
      ws.send(JSON.stringify({ type: 'AUTH', token: activeToken }));
    };

    ws.onmessage = (event) => {
      try {
        const data = JSON.parse(event.data);
        if (data.type === 'STATUS') {
          if (data.data) {
            setDeviceState(data.data);
          }
          if (data.deviceOnline !== undefined) {
            setDeviceOnline(data.deviceOnline);
          }
        } else if (data.type === 'COMMAND_RESULT') {
          addLog(`Command Result (${data.status}): ${data.message}`);
        } else if (data.type === 'AUTH_RESPONSE') {
          if (data.success) {
            setAuthenticated(true);
            addLog('WebSocket Client Authenticated Successfully.');
          } else {
            setAuthenticated(false);
            setLoginError('Session expired. Please log in again.');
            sessionStorage.removeItem('poultry_dashboard_token');
            addLog(`WebSocket Auth Failed: ${data.message}`);
          }
        }
      } catch (err) {
        console.error(err);
      }
    };

    ws.onerror = (err) => {
      addLog('WebSocket Connection Error');
      setConnected(false);
    };

    ws.onclose = () => {
      setConnected(false);
      setDeviceOnline(false);
      addLog('WebSocket disconnected.');
    };

    wsRef.current = ws;
  };

  useEffect(() => {
    const savedToken = sessionStorage.getItem('poultry_dashboard_token');
    if (savedToken) {
      setClientToken(savedToken);
      connectWebSocket(savedToken);
    }
    return () => {
      if (wsRef.current) wsRef.current.close();
    };
  }, []);

  const sendCommand = (type, payload = {}) => {
    if (!wsRef.current || wsRef.current.readyState !== WebSocket.OPEN || !authenticated) {
      alert('WebSocket is not authenticated or connected.');
      return;
    }
    const msg = { type, deviceId: 'POULTRY_001', commandId: `cmd_${Date.now()}`, ...payload };
    wsRef.current.send(JSON.stringify(msg));
    addLog(`Sent command: ${type} ${payload.target !== undefined ? 'Target: ' + payload.target + '%' : ''}`);
  };

  const handleSetPosition = () => {
    sendCommand('SET_POSITION', { target: Number(targetSlider) });
  };

  const handleStop = () => {
    sendCommand('STOP');
  };

  const handleHoming = () => {
    sendCommand('START_HOMING');
  };

  const handleClearFault = () => {
    sendCommand('CLEAR_FAULT');
  };

  // Render Login Card if not authenticated
  if (!authenticated) {
    return (
      <div className="max-w-md mx-auto my-12 p-6 bg-slate-800 border border-slate-700 rounded-xl shadow-2xl space-y-6">
        <div className="text-center">
          <h2 className="text-2xl font-bold text-emerald-400">Poultry Farm Dashboard Login</h2>
          <p className="text-sm text-slate-400 mt-1">Enter dashboard password to control house curtains</p>
        </div>

        <form onSubmit={handleLogin} className="space-y-4">
          <div>
            <label className="block text-xs font-medium text-slate-300 mb-1">Backend Server Host:</label>
            <input
              type="text"
              value={wsHost}
              onChange={(e) => setWsHost(e.target.value)}
              className="w-full p-2 bg-slate-900 border border-slate-700 rounded text-slate-200 text-sm font-mono"
            />
          </div>

          <div>
            <label className="block text-xs font-medium text-slate-300 mb-1">Dashboard Password:</label>
            <input
              type="password"
              value={passwordInput}
              onChange={(e) => setPasswordInput(e.target.value)}
              placeholder="Enter password"
              className="w-full p-2 bg-slate-900 border border-slate-700 rounded text-slate-200 text-sm"
            />
          </div>

          {loginError && (
            <div className="bg-red-950/80 border border-red-700 text-red-300 text-xs p-3 rounded">
              {loginError}
            </div>
          )}

          <button
            type="submit"
            disabled={loggingIn}
            className="w-full bg-emerald-600 hover:bg-emerald-500 disabled:bg-slate-700 text-white font-bold py-2.5 rounded transition shadow-lg"
          >
            {loggingIn ? 'Authenticating...' : 'Log In to Dashboard'}
          </button>
        </form>
      </div>
    );
  }

  return (
    <div className="max-w-4xl mx-auto p-4 space-y-6">
      {/* Top Header Card */}
      <div className="bg-slate-800 border border-slate-700 rounded-xl p-6 shadow-xl flex flex-col md:flex-row justify-between items-start md:items-center gap-4">
        <div>
          <h1 className="text-2xl font-bold text-emerald-400">Poultry Farm Curtain Controller</h1>
          <p className="text-sm text-slate-400">Device ID: <span className="font-mono text-slate-200">POULTRY_001</span> | Network: <span className="font-mono text-slate-200">{deviceState.wifiSsid} ({deviceState.ipAddress})</span></p>
        </div>
        <div className="flex items-center gap-3">
          <div className="flex items-center gap-2">
            <span className={`w-3 h-3 rounded-full ${connected ? 'bg-emerald-500 animate-pulse' : 'bg-red-500'}`}></span>
            <span className="text-xs font-semibold uppercase tracking-wider">{connected ? 'Gateway Online' : 'Gateway Offline'}</span>
          </div>
          <div className="flex items-center gap-2 border-l border-slate-700 pl-3">
            <span className={`w-3 h-3 rounded-full ${deviceOnline ? 'bg-blue-500 animate-pulse' : 'bg-amber-500'}`}></span>
            <span className="text-xs font-semibold uppercase tracking-wider">{deviceOnline ? 'ESP Active' : 'ESP Offline'}</span>
          </div>
          <button
            onClick={handleLogout}
            className="ml-2 text-xs bg-slate-700 hover:bg-slate-600 text-slate-300 py-1.5 px-3 rounded transition"
          >
            Logout
          </button>
        </div>
      </div>

      {/* Main Status & Quick Metrics Grid */}
      <div className="grid grid-cols-1 md:grid-cols-4 gap-4">
        {/* Position Gauge */}
        <div className="bg-slate-800 border border-slate-700 rounded-xl p-5 text-center flex flex-col justify-center">
          <span className="text-xs font-medium text-slate-400 uppercase tracking-wider">Curtain Opening</span>
          <span className="text-4xl font-extrabold text-emerald-400 my-2">{deviceState.position}%</span>
          <span className="text-xs text-slate-400 font-mono">Encoder: {deviceState.encoderCount} / 2000</span>
        </div>

        {/* Motor Movement State */}
        <div className="bg-slate-800 border border-slate-700 rounded-xl p-5 text-center flex flex-col justify-center">
          <span className="text-xs font-medium text-slate-400 uppercase tracking-wider">Motor Status</span>
          <span className={`text-xl font-bold my-2 uppercase ${
            deviceState.motorState === 'opening' ? 'text-blue-400 animate-bounce' :
            deviceState.motorState === 'closing' ? 'text-indigo-400 animate-bounce' :
            deviceState.motorState === 'fault' ? 'text-red-500' : 'text-slate-300'
          }`}>
            {deviceState.motorState}
          </span>
          <span className="text-xs text-slate-400">Target: {deviceState.targetPosition}%</span>
        </div>

        {/* Calibration State */}
        <div className="bg-slate-800 border border-slate-700 rounded-xl p-5 text-center flex flex-col justify-center">
          <span className="text-xs font-medium text-slate-400 uppercase tracking-wider">Calibration</span>
          <span className={`text-xl font-bold my-2 ${deviceState.calibrated ? 'text-emerald-400' : 'text-amber-400'}`}>
            {deviceState.calibrated ? 'CALIBRATED' : 'UNCALIBRATED'}
          </span>
          <button
            onClick={handleHoming}
            className="text-xs bg-slate-700 hover:bg-slate-600 text-slate-200 py-1 px-3 rounded transition"
          >
            Run Homing Cycle
          </button>
        </div>

        {/* System Fault Indicator */}
        <div className="bg-slate-800 border border-slate-700 rounded-xl p-5 text-center flex flex-col justify-center">
          <span className="text-xs font-medium text-slate-400 uppercase tracking-wider">Fault Status</span>
          <span className={`text-xl font-bold my-2 ${deviceState.fault ? 'text-red-500' : 'text-emerald-400'}`}>
            {deviceState.fault ? 'FAULT' : 'NORMAL'}
          </span>
          {deviceState.fault ? (
            <button
              onClick={handleClearFault}
              className="text-xs bg-red-600 hover:bg-red-500 text-white py-1 px-3 rounded transition font-semibold"
            >
              Clear Fault
            </button>
          ) : (
            <span className="text-xs text-slate-500">No active errors</span>
          )}
        </div>
      </div>

      {/* Fault Warning Banner */}
      {deviceState.fault && (
        <div className="bg-red-950/80 border border-red-600 rounded-xl p-4 text-red-200 flex justify-between items-center">
          <div>
            <h4 className="font-bold text-red-400">SAFETY SHUTDOWN ACTIVE</h4>
            <p className="text-sm">Reason: {deviceState.faultReason || 'Hardware exception detected'}</p>
          </div>
          <button
            onClick={handleClearFault}
            className="bg-red-600 hover:bg-red-500 text-white font-bold py-2 px-4 rounded-lg transition"
          >
            Reset Fault
          </button>
        </div>
      )}

      {/* Position Slider & Control Panel */}
      <div className="bg-slate-800 border border-slate-700 rounded-xl p-6 shadow-xl space-y-6">
        <h3 className="text-lg font-semibold text-slate-200 border-b border-slate-700 pb-3">Curtain Position Control</h3>

        <div className="space-y-4">
          <div className="flex justify-between items-center">
            <label className="text-sm font-medium text-slate-300">Set Desired Position Target:</label>
            <span className="text-2xl font-bold text-emerald-400 font-mono">{targetSlider}%</span>
          </div>

          <input
            type="range"
            min="0"
            max="100"
            value={targetSlider}
            onChange={(e) => setTargetSlider(e.target.value)}
            className="w-full h-3 bg-slate-700 rounded-lg appearance-none cursor-pointer accent-emerald-500"
          />

          <div className="flex justify-between text-xs text-slate-400 font-mono">
            <span>0% (Fully Closed)</span>
            <span>25%</span>
            <span>50%</span>
            <span>75%</span>
            <span>100% (Fully Open)</span>
          </div>

          <div className="grid grid-cols-2 md:grid-cols-4 gap-3 pt-2">
            <button onClick={() => { setTargetSlider(0); sendCommand('SET_POSITION', { target: 0 }); }} className="bg-slate-700 hover:bg-slate-600 py-2.5 rounded text-sm font-medium transition active:scale-95">0% (Close)</button>
            <button onClick={() => { setTargetSlider(30); sendCommand('SET_POSITION', { target: 30 }); }} className="bg-slate-700 hover:bg-slate-600 py-2.5 rounded text-sm font-medium transition active:scale-95">30% Vent</button>
            <button onClick={() => { setTargetSlider(70); sendCommand('SET_POSITION', { target: 70 }); }} className="bg-slate-700 hover:bg-slate-600 py-2.5 rounded text-sm font-medium transition active:scale-95">70% Vent</button>
            <button onClick={() => { setTargetSlider(100); sendCommand('SET_POSITION', { target: 100 }); }} className="bg-slate-700 hover:bg-slate-600 py-2.5 rounded text-sm font-medium transition active:scale-95">100% (Open)</button>
          </div>
        </div>

        <div className="flex flex-col md:flex-row gap-4 pt-4 border-t border-slate-700">
          <button
            onClick={handleSetPosition}
            disabled={!connected || !deviceOnline}
            className="flex-1 bg-emerald-600 hover:bg-emerald-500 disabled:bg-slate-700 disabled:text-slate-500 text-white font-bold py-3 px-6 rounded-lg shadow-lg transition active:scale-98"
          >
            Apply Position Target ({targetSlider}%)
          </button>
          <button
            onClick={handleStop}
            className="flex-1 bg-red-600 hover:bg-red-500 text-white font-bold py-3 px-6 rounded-lg shadow-lg transition uppercase tracking-wider active:scale-98"
          >
            EMERGENCY STOP MOTOR
          </button>
        </div>
      </div>

      {/* Real-time Console */}
      <div className="bg-slate-800 border border-slate-700 rounded-xl p-5 shadow-xl">
        <h4 className="text-sm font-semibold text-slate-300 mb-3">Live Telemetry Console</h4>
        <div className="bg-slate-950 border border-slate-800 rounded-lg p-3 font-mono text-xs text-emerald-400 h-40 overflow-y-auto space-y-1">
          {logs.map((log, idx) => (
            <div key={idx}>{log}</div>
          ))}
        </div>
      </div>
    </div>
  );
}
