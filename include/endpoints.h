#ifndef ENDPOINTS_H
#define ENDPOINTS_H

// Base address
#include "config.h"
constexpr const char *BASE_URL = BACKEND_BASE_URL;

// Auth endpoints
constexpr const char *EP_HEALTH = "/health";               // get
constexpr const char *EP_AUTH_START = "/api/auth/start";   // post
constexpr const char *EP_AUTH_POLL = "/api/auth/poll";     // post
constexpr const char *EP_AUTH_UNPAIR = "/api/auth/unpair"; // post

// Calendar endpoints
constexpr const char *EP_CAL_EVENTS = "/api/calendar/events"; // post

#endif