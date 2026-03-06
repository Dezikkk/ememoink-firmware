#ifndef BACKEND_CLIENT_H
#define BACKEND_CLIENT_H

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

#include "https/https_requester.h"

class BackendClient
{
public:
    BackendClient();

    bool requestApiHealth(JsonDocument &response);
    bool requestAuthStart(JsonDocument &response);
    bool requestAuthPoll(JsonDocument &request, JsonDocument &response);
    bool requestAuthUnpair(JsonDocument &request, JsonDocument &response);
    bool requestCalendarEvents(JsonDocument &request, JsonDocument &response);

private:
};

#endif