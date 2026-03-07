#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <GxEPD2_BW.h>
#include <GxEPD2_3C.h>
#include <time.h>
#include "img/bootscreen_234x285.h"
#include <Fonts/FreeMonoBold9pt7b.h>
#include "config.h"

// #define GxEPD2_DISPLAY_CLASS GxEPD2_BW
#define GxEPD2_DISPLAY_CLASS GxEPD2_3C
#define GxEPD2_DRIVER_CLASS GxEPD2_750c_Z08 // GDEW075Z08  800x480, EK79655 (GD7965), (WFT0583CZ61)

#define MAX_DISPLAY_BUFFER_SIZE 65536ul
#define MAX_HEIGHT(EPD) \
    (EPD::HEIGHT <= (MAX_DISPLAY_BUFFER_SIZE / 2) / (EPD::WIDTH / 8) ? EPD::HEIGHT : (MAX_DISPLAY_BUFFER_SIZE / 2) / (EPD::WIDTH / 8))

enum class MessageType
{
    INFO,
    ERROR
};

struct CalEvent
{
    char title[31];
    time_t start;
    time_t end;
};

class DisplayDriver
{
private:
    GxEPD2_DISPLAY_CLASS<GxEPD2_DRIVER_CLASS, MAX_HEIGHT(GxEPD2_DRIVER_CLASS)> display;

public:
    DisplayDriver();
    void init();
    void showBootScreen();
    void displayNotification(const char *title, const char *subtitle, MessageType type);
    void displayCalendar(CalEvent *events, int count);
};

#endif