#ifndef HTTPS_REQUESTER_H
#define HTTPS_REQUESTER_H

#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

#include "certs.h"
#include "endpoints.h"

class HttpsRequester
{
public:
    static bool post(const char *endpoint, JsonDocument &request, JsonDocument &respone);
    static bool post(const char *endpoint, JsonDocument &respone);
    static bool get(const char *endpoint);
    static bool get(const char *endpoint, JsonDocument &respone);
};

#endif