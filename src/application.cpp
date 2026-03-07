#include "application.h"
#include "config.h"

Application::Application() : _isApiAlive(false), _state(AppState::INITIALIZING),
                             _pairingInterval(0), _pairingExpiry(0), _lastPollTime(0),
                             _ntpSynced(false), _eventCount(0)
{
    _wifi = nullptr;
    _backend = nullptr;
    _display = nullptr;
}

void Application::begin()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println(F("[APP] === ESP32 eMemo.ink Client ==="));
    Serial.printf("[APP] Version: %s\n\n", APP_VERSION);
    Serial.println(F("[APP] Initializing..."));

    _display = new DisplayDriver();
    _display->init();

    bool wakeFromSleep = (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER);
    if (!wakeFromSleep)
        _display->showBootScreen();

    _wifi = new WiFiManager();
    _wifi->begin(WIFI_AP_SSID);

    if (!_wifi->isConnected())
    {
        char msg[128];
        snprintf(msg, sizeof(msg),
            "No WiFi configured.\n\nConnect to:\n  %s\n\nThen open:\n  http://192.168.4.1",
            WIFI_AP_SSID);
        _display->displayMessage(msg);
    }

    _backend = new BackendClient();

    _switchAppState(AppState::CONNECTING_WIFI);
}

void Application::update()
{
    _wifi->handleClient();

    switch (_state)
    {
    case AppState::CONNECTING_WIFI:
        _handleConnectingWifi();
        break;

    case AppState::CHECKING_API_HEALTH:
        _handleCheckingApiHealth();
        break;

    case AppState::CHECKING_AUTH:
        _handleCheckingAuth();
        break;

    case AppState::PAIRING:
        _handlePairing();
        break;

        case AppState::FETCHING_DATA:
            _handleFetchingData();
            break;

        case AppState::DISPLAYING:
            _handleDisplaying();
            break;

        case AppState::SLEEPING:
            _handleSleeping();
            break;

        // case AppState::ERROR:
        //     _handleError();
        //     break;
    }
}

void Application::_handleConnectingWifi()
{
    if (_wifi->isConnected())
        _switchAppState(AppState::CHECKING_API_HEALTH);
    // else: AP mode active, handleClient() in update() keeps serving config portal
}

void Application::_handleCheckingApiHealth()
{
    StaticJsonDocument<64> response;
    if (!_backend->requestApiHealth(response))
    {
        Serial.println(F("[APP] Health check failed, retrying..."));
        delay(5000);
        return;
    }

    //{"status":"ok","timestamp":1768951166863}
    const char *status = response["status"] | "";
    unsigned long long timestamp = response["timestamp"];

    Serial.printf("[APP] /health: status=%s timestamp=%llu\n", status, timestamp);

    if (strcmp(status, "ok") == 0)
    {
        _isApiAlive = true;
        _switchAppState(AppState::CHECKING_AUTH);
    }
    else
    {
        Serial.printf("[APP] Unexpected health status: %s, retrying...\n", status);
        delay(5000);
    }
}

void Application::_handleCheckingAuth()
{
    // Sprawdz NVS czy mamy zapisany auth_blob z poprzedniej sesji
    Preferences prefs;
    prefs.begin("ememo", true);
    String savedBlob = prefs.getString("auth_blob", "");
    prefs.end();

    if (savedBlob.length() > 0)
    {
        Serial.println(F("[APP] Found auth_blob in NVS, skipping pairing"));
        _switchAppState(AppState::FETCHING_DATA);
        return;
    }

    // Brak tokenu - startujemy device flow
    Serial.println(F("[APP] No auth_blob in NVS, starting device flow..."));

    StaticJsonDocument<512> response;
    if (!_backend->requestAuthStart(response))
    {
        Serial.println(F("[APP] Auth start failed, retrying..."));
        return;
    }

    const char *encrypted_device_code = response["encrypted_device_code"];
    const char *user_code = response["user_code"];
    const char *verification_url = response["verification_url"];
    int expires_in = response["expires_in"] | 1800;
    int interval = response["interval"] | 5;

    Serial.printf("[APP] Auth start OK - code: %s  url: %s\n", user_code, verification_url);

    // Zapisz stan potrzebny do pollowania
    _encryptedDeviceCode = String(encrypted_device_code);
    _pairingInterval = interval * 1000UL;
    _pairingExpiry = millis() + (expires_in * 1000UL);
    _lastPollTime = 0;

    // Wyswietl instrukcje na ekranie
    String msg = "Idz na: " + String(verification_url) + "\n\nKod: " + String(user_code);
    _display->displayMessage(msg.c_str());

    _switchAppState(AppState::PAIRING);
}

void Application::_handlePairing()
{
    //  curl -X POST https://ememoinkbackend-406611334154.us-central1.run.app/api/auth/poll \
    //  -v \
    //  -H "Content-Type: application/json" \
    //  -d "{\"encrypted_device_code\":\"$DEVICE_CODE\"}"

    // Sprawdz timeout - device_code wygas
    if (millis() > _pairingExpiry)
    {
        Serial.println(F("[APP] Pairing timed out, restarting auth flow"));
        _switchAppState(AppState::CHECKING_AUTH);
        return;
    }

    // Non-blocking interval miedzy pollami
    if (millis() - _lastPollTime < _pairingInterval)
        return;

    _lastPollTime = millis();

    // Wyslij poll z encrypted_device_code
    StaticJsonDocument<256> request;
    request["encrypted_device_code"] = _encryptedDeviceCode.c_str();

    DynamicJsonDocument response(1536);
    if (!_backend->requestAuthPoll(request, response))
    {
        Serial.println(F("[APP] Poll request failed, retrying..."));
        return;
    }

    const char *status = response["status"];
    Serial.printf("[APP] Poll status: %s\n", status);

    if (strcmp(status, "success") == 0)
    {
        const char *auth_blob = response["auth_blob"];
        const char *device_id = response["device_id"];

        // Zapisz do NVS
        Preferences prefs;
        prefs.begin("ememo", false);
        prefs.putString("auth_blob", auth_blob);
        prefs.putString("device_id", device_id);
        prefs.end();

        Serial.printf("[APP] Paired! device_id: %s\n", device_id);
        _switchAppState(AppState::FETCHING_DATA);
    }
    else if (strcmp(status, "slow_down") == 0)
    {
        _pairingInterval += 5000;
        Serial.printf("[APP] Slow down, interval: %lu ms\n", _pairingInterval);
    }
    else if (strcmp(status, "authorization_pending") == 0)
    {
        Serial.println(F("[APP] Waiting for user to authorize..."));
    }
    else
    {
        // access_denied lub inny blad
        Serial.printf("[APP] Pairing error: %s, restarting\n", status);
        _switchAppState(AppState::CHECKING_AUTH);
    }
}

void Application::_handleFetchingData()
{
    // NTP sync - wywolujemy raz, potem czekamy az czas bedzie wazny
    if (!_ntpSynced)
    {
        configTime(0, 0, NTP_SERVER_1, NTP_SERVER_2);
        _ntpSynced = true;
    }

    time_t now;
    time(&now);
    if (now < 1000000000L) // czas nie zsynchronizowany (przed 2001 rokiem)
    {
        static unsigned long lastNtpLog = 0;
        if (millis() - lastNtpLog >= 2000)
        {
            Serial.println(F("[APP] Waiting for NTP sync..."));
            lastNtpLog = millis();
        }
        return;
    }

    // Wczytaj auth_blob z NVS
    Preferences prefs;
    prefs.begin("ememo", true);
    String authBlob = prefs.getString("auth_blob", "");
    prefs.end();

    // Zbuduj request: { auth_blob, timestamp (ms UTC) }
    DynamicJsonDocument request(1024);
    request["auth_blob"] = authBlob.c_str();
    request["timestamp"] = (uint64_t)now * 1000ULL;

    DynamicJsonDocument response(2048);
    if (!_backend->requestCalendarEvents(request, response))
    {
        // Sprawdz czy blad dotyczy autoryzacji (backend zwrocil JSON z error)
        const char *error = response["error"];
        if (error)
        {
            Serial.printf("[APP] Calendar error: %s\n", error);
            if (strcmp(error, "reauth_required") == 0 || strcmp(error, "outdated_version") == 0)
            {
                Serial.println(F("[APP] Clearing auth_blob, re-pairing"));
                Preferences p;
                p.begin("ememo", false);
                p.remove("auth_blob");
                p.remove("device_id");
                p.end();
                _switchAppState(AppState::CHECKING_AUTH);
            }
            // inne bledy - retry w nastepnym looopie
        }
        else
        {
            Serial.println(F("[APP] Calendar fetch failed, retrying..."));
        }
        return;
    }

    // Jezeli backend odswiez token - zaktualizuj NVS
    const char *newBlob = response["new_auth_blob"];
    if (newBlob && strlen(newBlob) > 0)
    {
        Serial.println(F("[APP] Received new auth_blob, updating NVS"));
        Preferences p;
        p.begin("ememo", false);
        p.putString("auth_blob", newBlob);
        p.end();
    }

    // Parsuj eventy
    _eventCount = 0;
    JsonArray events = response["events"].as<JsonArray>();
    for (JsonObject ev : events)
    {
        if (_eventCount >= MAX_EVENTS)
            break;
        const char *title = ev["t"] | "No title";
        strncpy(_events[_eventCount].title, title, 30);
        _events[_eventCount].title[30] = '\0';
        _events[_eventCount].start = ev["s"] | (time_t)0;
        _events[_eventCount].end = ev["e"] | (time_t)0;
        _eventCount++;
    }

    Serial.printf("[APP] Fetched %d events\n", _eventCount);
    _switchAppState(AppState::DISPLAYING);
}

void Application::_handleDisplaying()
{
    _display->displayCalendar(_events, _eventCount);
    _switchAppState(AppState::SLEEPING);
}

void Application::_handleSleeping()
{
    Serial.printf("[APP] Going to deep sleep for %llu min\n", SLEEP_DURATION_MIN);
    Serial.flush();

    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);

    esp_sleep_enable_timer_wakeup(SLEEP_DURATION_US);
    esp_deep_sleep_start();
}

void Application::_switchAppState(AppState newState)
{
    Serial.printf("[APP] State: %d -> %d\n", _state, newState);
    _state = newState;
}
