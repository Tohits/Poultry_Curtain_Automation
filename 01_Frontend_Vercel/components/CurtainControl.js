'use client';

import React, { useState, useEffect, useRef } from 'react';

const DEFAULT_WS_URL = 'wss://poultry-curtain-automation.onrender.com/ws';

export default function CurtainControl() {
  const [wsUrl, setWsUrl] = useState(DEFAULT_WS_URL);
  const [connected, setConnected] = useState(false);
  const [deviceOnline, setDeviceOnline] = useState(false);
  const [targetSlider, setTargetSlider] = useState(50);
  const [deviceState, setDeviceState] = useState({
    position: 0,
    targetPosition: 0,
    encoderCount: 0,
    motorState: 'stopped',
    moving: false,
    calibrated: false,
    fault: false,
    faultReason: ''
  });
  const [logs, setLogs] = useState([]);

  const wsRef = useRef(null);

  const addLog = (msg) => {
    setLogs(prev => [`[${new Date().toLocaleTimeString()}] ${msg}`, ...prev.slice(0, 49)]);
  };

  const connectWebSocket = () => {
    if (wsRef.current) wsRef.current.close();

    addLog(`Connecting to WebSocket: ${wsUrl}`);
    const ws = new WebSocket(wsUrl);

    ws.onopen = () => {
      setConnected(true);
      addLog('WebSocket connection established. Sending Client AUTH...');
      ws.send(JSON.stringify({ type: 'AUTH', clientAuth: true }));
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
          addLog(`Result (${data.status}): ${data.message}`);
        } else if (data.type === 'AUTH_RESPONSE') {
          addLog(`Auth Response: ${data.success ? 'Authenticated' : 'Failed'}`);
        }
      } catch (err) {
        console.error(err);
      }
    };

    ws.onerror = (err) => {
      addLog('WebSocket Error');
      setConnected(false);
    };

    ws.onclose = () => {
      setConnected(false);
      setDeviceOnline(false);
      addLog('WebSocket disconnected. Retrying in 5 seconds...');
      setTimeout(connectWebSocket, 5000);
    };

    wsRef.current = ws;
  };

  useEffect(() => {
    connectWebSocket();
    return () => {
      if (wsRef.current) wsRef.current.close();
    };
  }, []);

  const sendCommand = (type, payload = {}) => {
    if (!wsRef.current || wsRef.current.readyState !== WebSocket.OPEN) {
      alert('WebSocket is not connected');
      return;
    }
    const msg = { type, deviceId: 'POULTRY_001', commandId: `cmd_${Date.now()}`, ...payload };
    wsRef.current.send(JSON.stringify(msg));
    addLog(`Sent command: ${type}`);
  };

  const handleSetPosition = () => {
    sendCommand('SET_POSITION', { target: Number(targetSlider) });
  };

  const handleStop = () => {
    sendCommand('STOP');
  };

  const handleHoming = () => {
    if (confirm('Start physical limit homing cycle? Motor will close curtain until closed limit switch is triggered.')) {
      sendCommand('START_HOMING');
    }
  };

  const handleClearFault = () => {
    sendCommand('CLEAR_FAULT');
  };

  return (
    <div className="max-w-4xl mx-auto p-4 space-y-6">
      {/* Top Header Card */}
      <div className="bg-slate-800 border border-slate-700 rounded-xl p-6 shadow-xl flex flex-col md:flex-row justify-between items-start md:items-center gap-4">
        <div>
          <h1 className="text-2xl font-bold text-emerald-400">Poultry Farm Curtain Controller</h1>
          <p className="text-sm text-slate-400">Device Identity: <span className="font-mono text-slate-200">POULTRY_001</span></p>
        </div>
        <div className="flex items-center gap-3">
          <div className="flex items-center gap-2">
            <span className={`w-3 h-3 rounded-full ${connected ? 'bg-emerald-500 animate-pulse' : 'bg-red-500'}`}></span>
            <span className="text-xs font-semibold uppercase tracking-wider">{connected ? 'Gateway Online' : 'Gateway Offline'}</span>
          </div>
          <div className="flex items-center gap-2 border-l border-slate-700 pl-3">
            <span className={`w-3 h-3 rounded-full ${deviceOnline ? 'bg-blue-500 animate-pulse' : 'bg-amber-500'}`}></span>
            <span className="text-xs font-semibold uppercase tracking-wider">{deviceOnline ? 'NodeMCU Active' : 'NodeMCU Offline'}</span>
          </div>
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

      {/* Fault Warning Banner if Active */}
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
            <button onClick={() => { setTargetSlider(0); sendCommand('SET_POSITION', { target: 0 }); }} className="bg-slate-700 hover:bg-slate-600 py-2 rounded text-sm font-medium">0% (Close)</button>
            <button onClick={() => { setTargetSlider(30); sendCommand('SET_POSITION', { target: 30 }); }} className="bg-slate-700 hover:bg-slate-600 py-2 rounded text-sm font-medium">30% Vent</button>
            <button onClick={() => { setTargetSlider(70); sendCommand('SET_POSITION', { target: 70 }); }} className="bg-slate-700 hover:bg-slate-600 py-2 rounded text-sm font-medium">70% Vent</button>
            <button onClick={() => { setTargetSlider(100); sendCommand('SET_POSITION', { target: 100 }); }} className="bg-slate-700 hover:bg-slate-600 py-2 rounded text-sm font-medium">100% (Open)</button>
          </div>
        </div>

        <div className="flex flex-col md:flex-row gap-4 pt-4 border-t border-slate-700">
          <button
            onClick={handleSetPosition}
            disabled={!connected || !deviceOnline || deviceState.fault}
            className="flex-1 bg-emerald-600 hover:bg-emerald-500 disabled:bg-slate-700 disabled:text-slate-500 text-white font-bold py-3 px-6 rounded-lg shadow-lg transition"
          >
            Apply Position Target
          </button>
          <button
            onClick={handleStop}
            className="flex-1 bg-red-600 hover:bg-red-500 text-white font-bold py-3 px-6 rounded-lg shadow-lg transition uppercase tracking-wider"
          >
            EMERGENCY STOP MOTOR
          </button>
        </div>
      </div>

      {/* Real-time Telemetry Activity Log */}
      <div className="bg-slate-800 border border-slate-700 rounded-xl p-5 shadow-xl">
        <h4 className="text-sm font-semibold text-slate-300 mb-3">Live Telemetry & Activity Console</h4>
        <div className="bg-slate-950 border border-slate-800 rounded-lg p-3 font-mono text-xs text-emerald-400 h-40 overflow-y-auto space-y-1">
          {logs.map((log, idx) => (
            <div key={idx}>{log}</div>
          ))}
        </div>
      </div>
    </div>
  );
}
