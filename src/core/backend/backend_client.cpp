#include "core/backend/backend_client.h"
#include "backend_client.h"

BackendClient::BackendClient() {}

bool BackendClient::requestApiHealth(JsonDocument &res)
{
    return HttpsRequester::get(EP_HEALTH, res);
}

bool BackendClient::requestAuthStart(JsonDocument &res)
{
    return HttpsRequester::post(EP_AUTH_START, res);
}

bool BackendClient::requestAuthPoll(JsonDocument &req, JsonDocument &res)
{
    return HttpsRequester::post(EP_AUTH_POLL, req, res);
}

bool BackendClient::requestAuthUnpair(JsonDocument &req, JsonDocument &res)
{
    return HttpsRequester::post(EP_AUTH_UNPAIR, req, res);
}

bool BackendClient::requestCalendarEvents(JsonDocument &req, JsonDocument &res)
{
    return HttpsRequester::post(EP_CAL_EVENTS, req, res);
}
