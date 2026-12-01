# Backend API & WSS Gateway Testing

## 1. REST Health Check Test
```bash
curl -X GET https://YOUR-RENDER-BACKEND.onrender.com/health
```
Expected Output:
```json
{
  "status": "OK",
  "connectedDevices": 1,
  "connectedClients": 1
}
```

## 2. Generate Test Device JWT Token
```bash
curl -X GET https://YOUR-RENDER-BACKEND.onrender.com/api/token/generate-device-token
```

## 3. Mock NodeMCU Connection Test via `wscat`
Install `wscat`:
```bash
npm install -g wscat
```
Connect to gateway:
```bash
wscat -c wss://YOUR-RENDER-BACKEND.onrender.com/ws
```
Send Auth Payload:
```json
{"type":"AUTH", "token":"YOUR_GENERATED_DEVICE_TOKEN"}
```
Send Mock Telemetry:
```json
{"type":"STATUS", "position":50, "motorState":"stopped", "moving":false}
```
