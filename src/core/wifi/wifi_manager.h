#ifndef WIFIMANAGER_H
#define WIFIMANAGER_H

#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>

class WiFiManager
{
private:
    bool _isConnected;

    WebServer _webServer;
    Preferences _preferences;

    bool _connectWiFi(const String &ssid, const String &passwd);
    void _setupAP(const char *apName);
    void _handleRoot();
    void _handleScan();
    void _handleSave();

public:
    WiFiManager();
    bool isConnected();
    void begin(const char *apName);
    void handleClient();
    void clearCredentials();
};

#endif