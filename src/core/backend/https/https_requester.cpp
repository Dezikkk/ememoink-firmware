#include "https_requester.h"

bool HttpsRequester::post(const char *endpoint, JsonDocument &req, JsonDocument &res)
{
    WiFiClientSecure wifiClient;
    wifiClient.setCACert(Certs::root_ca_gts);

    HTTPClient http;
    String url = BASE_URL + String(endpoint);

    if (!http.begin(wifiClient, url))
    {
        Serial.println(F("[HTTP] Failed to begin - invalid URL?"));
        return false;
    }

    http.setTimeout(15000);
    http.addHeader("Content-Type", "application/json");

    String jsonBody;
    if (serializeJson(req, jsonBody) == 0)
    {
        Serial.println(F("[HTTP] Failed to serialize request JSON"));
        return false;
    }

    Serial.printf("[HTTP] POST %s\n", url.c_str());
    Serial.printf("[HTTP] Body: %s\n", jsonBody.c_str());

    int httpCode = http.POST(jsonBody);

    if (httpCode <= 0)
    {
        Serial.printf("[HTTP] Connection error: %s\n", http.errorToString(httpCode).c_str());
        http.end();
        return false;
    }

    Serial.printf("[HTTP] Status: %d\n", httpCode);

    if (httpCode < 200 || httpCode >= 300)
    {
        Serial.printf("[HTTP] Request failed: %d\n", httpCode);
        // Parsuj JSON nawet przy bledach (np. reauth_required z 401)
        if (http.getSize() > 0)
            deserializeJson(res, http.getStream());
        http.end();
        return false;
    }

    if (http.getSize() != 0)
    {
        DeserializationError error = deserializeJson(res, http.getStream());

        if (error)
        {
            Serial.printf("[HTTP] JSON parse error: %s\n", error.c_str());
            http.end();
            return false;
        }
    }

    http.end();
    return true;
}

bool HttpsRequester::post(const char *endpoint, JsonDocument &res)
{
    WiFiClientSecure wifiClient;
    wifiClient.setCACert(Certs::root_ca_gts);

    HTTPClient http;
    String url = BASE_URL + String(endpoint);

    if (!http.begin(wifiClient, url))
    {
        Serial.println(F("[HTTP] Failed to begin"));
        return false;
    }

    http.setTimeout(15000);
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Content-Length", "0");

    Serial.printf("[HTTP] POST (Empty) %s\n", url.c_str());

    int httpCode = http.POST("");

    if (httpCode <= 0)
    {
        Serial.printf("[HTTP] Error: %s\n", http.errorToString(httpCode).c_str());
        http.end();
        return false;
    }

    Serial.printf("[HTTP] Status: %d\n", httpCode);

    if (httpCode < 200 || httpCode >= 300)
    {
        Serial.printf("[HTTP] Failed. Response: %s\n", http.getString().c_str());
        http.end();
        return false;
    }

    if (http.getSize() != 0)
    {
        DeserializationError error = deserializeJson(res, http.getStream());
        if (error)
        {
            Serial.printf("[HTTP] JSON parse error: %s\n", error.c_str());
            http.end();
            return false;
        }
    }

    http.end();
    return true;
}

bool HttpsRequester::get(const char *endpoint)
{
    WiFiClientSecure wifiClient;
    wifiClient.setCACert(Certs::root_ca_gts);

    HTTPClient http;
    String url = BASE_URL + String(endpoint);

    if (!http.begin(wifiClient, url))
    {
        Serial.println(F("[HTTP] Failed to begin - invalid URL?"));
        return false;
    }

    http.setTimeout(15000);

    Serial.printf("[HTTP] GET (No Response) %s\n", url.c_str());

    int httpCode = http.GET();

    if (httpCode <= 0)
    {
        Serial.printf("[HTTP] Connection error: %s\n", http.errorToString(httpCode).c_str());
        http.end();
        return false;
    }

    Serial.printf("[HTTP] Status: %d\n", httpCode);

    if (httpCode < 200 || httpCode >= 300)
    {
        Serial.printf("[HTTP] Request failed. Server response: %s\n", http.getString().c_str());
        http.end();
        return false;
    }

    http.end();
    return true;
}

bool HttpsRequester::get(const char *endpoint, JsonDocument &res)
{
    WiFiClientSecure wifiClient;
    wifiClient.setCACert(Certs::root_ca_gts);

    HTTPClient http;
    String url = BASE_URL + String(endpoint);

    if (!http.begin(wifiClient, url))
    {
        Serial.println(F("[HTTP] Failed to begin - invalid URL?"));
        return false;
    }

    http.setTimeout(15000);

    Serial.printf("[HTTP] GET %s\n", url.c_str());

    int httpCode = http.GET();

    if (httpCode <= 0)
    {
        Serial.printf("[HTTP] Connection error: %s\n", http.errorToString(httpCode).c_str());
        http.end();
        return false;
    }

    Serial.printf("[HTTP] Status: %d\n", httpCode);

    if (httpCode < 200 || httpCode >= 300)
    {
        Serial.printf("[HTTP] Request failed. Server response: %s\n", http.getString().c_str());
        http.end();
        return false;
    }

    if (http.getSize() != 0)
    {
        Stream &responseStream = http.getStream();
        DeserializationError error = deserializeJson(res, responseStream);

        if (error)
        {
            Serial.printf("[HTTP] JSON parse error: %s\n", error.c_str());
            http.end();
            return false;
        }
    }
    else
    {
        Serial.println(F("[HTTP] Warning: Empty response body"));
    }

    http.end();
    return true;
}
