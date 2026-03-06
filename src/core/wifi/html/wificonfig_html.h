#ifndef WIFICONFIG_HTML_H
#define WIFICONFIG_HTML_H

#include <pgmspace.h>

const char WIFI_CONFIG_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pl">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>WiFi Configuration</title>
    <style>
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }
        body {
            font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Arial, sans-serif;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
            display: flex;
            justify-content: center;
            align-items: center;
            padding: 20px;
        }
        .container {
            background: white;
            border-radius: 16px;
            padding: 40px;
            box-shadow: 0 20px 60px rgba(0,0,0,0.3);
            max-width: 500px;
            width: 100%;
        }
        h1 {
            color: #333;
            margin-bottom: 10px;
            font-size: 28px;
        }
        .subtitle {
            color: #666;
            margin-bottom: 30px;
            font-size: 14px;
        }
        .icon {
            font-size: 48px;
            margin-bottom: 20px;
            text-align: center;
        }
        .network-list {
            margin-bottom: 20px;
            max-height: 300px;
            overflow-y: auto;
        }
        .network-item {
            display: flex;
            align-items: center;
            justify-content: space-between;
            padding: 15px;
            border: 2px solid #e0e0e0;
            border-radius: 8px;
            margin-bottom: 10px;
            transition: all 0.2s;
            cursor: pointer;
        }
        .network-item:hover {
            border-color: #667eea;
            background: #f8f9ff;
        }
        .network-info {
            flex: 1;
        }
        .network-name {
            font-weight: 600;
            color: #333;
            margin-bottom: 4px;
        }
        .network-signal {
            font-size: 12px;
            color: #666;
        }
        .signal-icon {
            margin-right: 10px;
            font-size: 20px;
        }
        .connect-btn {
            padding: 8px 16px;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
            border: none;
            border-radius: 6px;
            font-size: 14px;
            font-weight: 600;
            cursor: pointer;
            transition: transform 0.2s;
        }
        .connect-btn:hover {
            transform: scale(1.05);
        }
        #passwordModal {
            display: none;
            position: fixed;
            top: 0;
            left: 0;
            width: 100%;
            height: 100%;
            background: rgba(0,0,0,0.5);
            justify-content: center;
            align-items: center;
            z-index: 1000;
        }
        .modal-content {
            background: white;
            border-radius: 16px;
            padding: 30px;
            max-width: 400px;
            width: 90%;
            box-shadow: 0 20px 60px rgba(0,0,0,0.3);
        }
        .modal-header {
            margin-bottom: 20px;
        }
        .modal-title {
            font-size: 20px;
            color: #333;
            font-weight: 600;
        }
        .selected-network {
            color: #667eea;
            font-size: 14px;
        }
        .form-group {
            margin-bottom: 20px;
        }
        label {
            display: block;
            margin-bottom: 8px;
            color: #555;
            font-weight: 500;
            font-size: 14px;
        }
        input {
            width: 100%;
            padding: 12px 15px;
            border: 2px solid #e0e0e0;
            border-radius: 8px;
            font-size: 16px;
            transition: border-color 0.3s;
        }
        input:focus {
            outline: none;
            border-color: #667eea;
        }
        .modal-buttons {
            display: flex;
            gap: 10px;
        }
        button {
            flex: 1;
            padding: 12px;
            border: none;
            border-radius: 8px;
            font-size: 16px;
            font-weight: 600;
            cursor: pointer;
            transition: all 0.2s;
        }
        .btn-primary {
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
        }
        .btn-primary:hover {
            transform: translateY(-2px);
            box-shadow: 0 10px 20px rgba(102, 126, 234, 0.4);
        }
        .btn-secondary {
            background: #e0e0e0;
            color: #666;
        }
        .btn-secondary:hover {
            background: #d0d0d0;
        }
        .refresh-btn {
            width: 100%;
            padding: 12px;
            background: white;
            color: #667eea;
            border: 2px solid #667eea;
            border-radius: 8px;
            font-size: 16px;
            font-weight: 600;
            cursor: pointer;
            margin-bottom: 20px;
            transition: all 0.2s;
        }
        .refresh-btn:hover {
            background: #667eea;
            color: white;
        }
        .loading {
            text-align: center;
            padding: 20px;
            color: #666;
        }
    </style>
</head>
<body>
    <div class="container">
        <div class="icon">📶</div>
        <h1>WiFi Setup</h1>
        <p class="subtitle">Select a network to connect</p>
        
        <button class="refresh-btn" onclick="scanNetworks()">🔄 Scan Networks</button>
        
        <div class="network-list" id="networkList">
            <div class="loading">Click "Scan Networks" to find available WiFi</div>
        </div>
    </div>

    <div id="passwordModal">
        <div class="modal-content">
            <div class="modal-header">
                <div class="modal-title">Enter Password</div>
                <div class="selected-network" id="selectedNetwork"></div>
            </div>
            <form id="connectForm">
                <div class="form-group">
                    <label for="password">WiFi Password</label>
                    <input type="password" id="password" name="password" required placeholder="Enter password">
                </div>
                <div class="modal-buttons">
                    <button type="button" class="btn-secondary" onclick="closeModal()">Cancel</button>
                    <button type="submit" class="btn-primary">Connect</button>
                </div>
            </form>
        </div>
    </div>

    <script>
        let selectedSSID = '';

        function scanNetworks() {
            document.getElementById('networkList').innerHTML = '<div class="loading">Scanning networks...</div>';
            
            fetch('/scan')
                .then(response => {
                    console.log('Response status:', response.status);
                    if (!response.ok) {
                        throw new Error('Network response was not ok');
                    }
                    return response.json();
                })
                .then(data => {
                    console.log('Received data:', data);
                    displayNetworks(data.networks);
                })
                .catch(error => {
                    console.error('Error:', error);
                    document.getElementById('networkList').innerHTML = '<div class="loading">Error: ' + error.message + '</div>';
                });
        }

        function displayNetworks(networks) {
            const list = document.getElementById('networkList');
            
            if (networks.length === 0) {
                list.innerHTML = '<div class="loading">No networks found</div>';
                return;
            }

            list.innerHTML = '';
            networks.forEach(network => {
                const item = document.createElement('div');
                item.className = 'network-item';
                
                const signalIcon = getSignalIcon(network.rssi);
                const lockIcon = network.encryption ? '🔒' : '🔓';
                
                item.innerHTML = `
                    <span class="signal-icon">${signalIcon}</span>
                    <div class="network-info">
                        <div class="network-name">${lockIcon} ${network.ssid}</div>
                        <div class="network-signal">Signal: ${network.rssi} dBm</div>
                    </div>
                    <button class="connect-btn" onclick="connectToNetwork('${network.ssid}', ${network.encryption})">Connect</button>
                `;
                list.appendChild(item);
            });
        }

        function getSignalIcon(rssi) {
            if (rssi > -50) return '📶';
            if (rssi > -60) return '📶';
            if (rssi > -70) return '📡';
            return '📉';
        }

        function connectToNetwork(ssid, needsPassword) {
            selectedSSID = ssid;
            
            if (needsPassword) {
                document.getElementById('selectedNetwork').textContent = ssid;
                document.getElementById('passwordModal').style.display = 'flex';
                document.getElementById('password').focus();
            } else {
                submitConnection('');
            }
        }

        function closeModal() {
            document.getElementById('passwordModal').style.display = 'none';
            document.getElementById('password').value = '';
        }

        document.getElementById('connectForm').onsubmit = function(e) {
            e.preventDefault();
            const password = document.getElementById('password').value;
            submitConnection(password);
        };

        function submitConnection(password) {
            const formData = new URLSearchParams();
            formData.append('ssid', selectedSSID);
            formData.append('password', password);

            fetch('/save', {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/x-www-form-urlencoded',
                },
                body: formData
            })
            .then(response => response.text())
            .then(data => {
                alert('Connecting to ' + selectedSSID + '... Device will restart.');
                closeModal();
            })
            .catch(error => {
                alert('Error connecting to network');
            });
        }

        // Auto-scan on load
        window.onload = function() {
            scanNetworks();
        };
    </script>
</body>
</html>
)rawliteral";

#endif