#ifndef APPLICATION_H
#define APPLICATION_H

#include <Preferences.h>
#include <time.h>
#include "core/auth/auth_manager.h"
#include "core/backend/backend_client.h"
#include "core/wifi/wifi_manager.h"
#include "core/display/display_driver.h"

enum class AppState
{
    INITIALIZING,
    CONNECTING_WIFI,
    CHECKING_API_HEALTH,
    CHECKING_AUTH,
    PAIRING,
    FETCHING_DATA,
    DISPLAYING,
    SLEEPING,
    ERROR
};

class Application
{
public:
    Application();

    void begin();
    void update();

private:
    bool _isApiAlive;
    AppState _state;

    WiFiManager *_wifi;
    BackendClient *_backend;
    DisplayDriver *_display;

    // pairing state
    String _encryptedDeviceCode;
    unsigned long _pairingInterval;  // ms
    unsigned long _pairingExpiry;    // millis() kiedy wygasa
    unsigned long _lastPollTime;

    // fetching state
    bool _ntpSynced;
    CalEvent _events[MAX_EVENTS];
    int _eventCount;

    // helpful stronka do obliczania wielkosci jsondocument
    // https://arduinojson.org/v6/assistant/#/step1
    void _handleConnectingWifi();
    void _handleCheckingApiHealth();
    void _handleCheckingAuth();
    void _handlePairing();
    void _handleFetchingData();
    void _handleDisplaying();
    void _handleSleeping();
    void _switchAppState(AppState newState);
};

#endif