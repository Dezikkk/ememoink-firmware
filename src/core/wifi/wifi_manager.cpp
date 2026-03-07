#include "wifi_manager.h"
#include "html/wificonfig_html.h"

WiFiManager::WiFiManager() : _isConnected(false), _isAPMode(false), _webServer(80)
{
}

bool WiFiManager::isConnected()
{
    return _isConnected;
}

void WiFiManager::begin(const char *apName)
{
    WiFi.mode(WIFI_STA);
    WiFi.persistent(false);
    WiFi.setHostname("eMemo.ink");

    WiFi.disconnect();
    delay(100);

    _preferences.begin("wifi-config", false);
    String ssid = _preferences.getString("ssid", "");
    String passwd = _preferences.getString("password", "");
    _preferences.end();

    if (ssid.length() > 0)
    {
        Serial.printf("[WiFi] Found saved credentials for: %s, attepmting connection...\n", ssid.c_str());

        for (int retry = 0; retry < 2; retry++)
        {
            if (_connectWiFi(ssid, passwd))
            {
                _isConnected = true;
                return;
            }

            if (retry < 1)
            {
                Serial.println(F("[WiFi] Connection failed, retrying in 3 seconds..."));
                delay(3000);
            }
        }
    }

    Serial.println(F("\n[WiFi] Failed to connect or no credentials!"));
    _setupAP(apName);
}

bool WiFiManager::_connectWiFi(const String &ssid, const String &passwd)
{
    Serial.printf("[WiFi] Connecting to: %s\n", ssid.c_str());

    WiFi.begin(ssid.c_str(), passwd.c_str());

    int maxAttempts = 40; // 40 * 500ms = 20s
    int attempt = 0;

    while (WiFi.status() != WL_CONNECTED && attempt < maxAttempts)
    {
        delay(500);
        Serial.print(".");
        attempt++;

        // every 10 attempts check wifi status
        if (attempt % 10 == 0)
        {
            wl_status_t status = WiFi.status();
            Serial.printf("\n[WiFi] Status: %d (attempt %d/%d)\n", status, attempt, maxAttempts);

            if (status == WL_CONNECT_FAILED || status == WL_NO_SSID_AVAIL)
            {
                Serial.println(F("[WiFi] Connection failed, retrying..."));
                WiFi.disconnect();
                delay(1000);
                WiFi.begin(ssid, passwd);
            }
        }
    }

    bool connected = WiFi.status() == WL_CONNECTED;

    if (connected)
    {
        Serial.printf("\n[WiFi] Connected! IP: %s\n", WiFi.localIP().toString().c_str());
    }
    else
    {
        Serial.printf("\n[WiFi] Failed after %d attempts. Status: %d\n", attempt, WiFi.status());
    }

    return connected;
}

void WiFiManager::_setupAP(const char *apName)
{
    WiFi.disconnect();
    WiFi.mode(WIFI_AP);

    bool result = WiFi.softAP(apName);

    if (result)
    {
        Serial.println(F("[WiFi] Setting AP (Access Point)…"));
        Serial.printf("[WiFi] AP IP address: %s\n", WiFi.softAPIP().toString().c_str());

        // Captive portal - redirect all DNS queries to AP IP
        _dnsServer.start(53, "*", WiFi.softAPIP());
        _isAPMode = true;

        _webServer.on("/", [this]()
                      { this->_handleRoot(); });
        _webServer.on("/scan", [this]()
                      { this->_handleScan(); });
        _webServer.on("/save", HTTP_POST, [this]()
                      { this->_handleSave(); });

        // Captive portal detection endpoints (Android, iOS, Windows)
        auto redirectToPortal = [this]()
        {
            _webServer.sendHeader("Location", "http://192.168.4.1/");
            _webServer.send(302, "text/plain", "");
        };
        _webServer.on("/generate_204", redirectToPortal);
        _webServer.on("/hotspot-detect.html", redirectToPortal);
        _webServer.on("/connecttest.txt", redirectToPortal);
        _webServer.on("/ncsi.txt", redirectToPortal);
        _webServer.onNotFound(redirectToPortal);

        _webServer.begin();

        Serial.println(F("[WiFi] WebServer started"));
    }
    else
    {
        Serial.println(F("[WiFi] AP Setup Failed!"));
    }
}

void WiFiManager::clearCredentials()
{
    Serial.println(F("[WiFi] Clearing saved credentials..."));

    _preferences.begin("wifi-config", false);
    _preferences.remove("ssid");
    _preferences.remove("password");
    _preferences.end();

    Serial.println(F("[WiFi] Credentials cleared!"));
}

#pragma region handlers

void WiFiManager::handleClient()
{
    if (_isAPMode)
        _dnsServer.processNextRequest();
    _webServer.handleClient();
}

void WiFiManager::_handleRoot()
{
    _webServer.send(200, "text/html", WIFI_CONFIG_HTML);
}

void WiFiManager::_handleSave()
{
    String ssid = _webServer.arg("ssid");
    String password = _webServer.arg("password");

    _preferences.begin("wifi-config", false);
    _preferences.putString("ssid", ssid);
    _preferences.putString("password", password);
    _preferences.end();

    _webServer.send(200, "text/html",
                    "<html><body><h1>Saved!</h1><p>Restarting...</p></body></html>");

    delay(2000);
    ESP.restart();
}

void WiFiManager::_handleScan()
{
    Serial.println(F("[WiFi] Scanning networks..."));

    // CORS headers
    _webServer.sendHeader("Access-Control-Allow-Origin", "*");

    int n = WiFi.scanNetworks();
    Serial.printf("[WiFi] Found %d networks\n", n);

    if (n == 0)
    {
        _webServer.send(200, "application/json", "{\"networks\":[]}");
        return;
    }

    String json = "{\"networks\":[";

    for (int i = 0; i < n; i++)
    {
        if (i > 0)
            json += ",";

        String ssid = WiFi.SSID(i);
        ssid.replace("\"", "\\\"");

        json += "{";
        json += "\"ssid\":\"" + ssid + "\",";
        json += "\"rssi\":" + String(WiFi.RSSI(i)) + ",";
        json += "\"encryption\":" + String(WiFi.encryptionType(i) != WIFI_AUTH_OPEN ? "true" : "false");
        json += "}";
    }

    json += "]}";

    Serial.println(F("[WiFi] Sending JSON:"));
    Serial.println(json);

    WiFi.scanDelete();
    _webServer.send(200, "application/json", json);
}

#pragma endregion handlers