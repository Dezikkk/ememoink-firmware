#include "display_driver.h"

DisplayDriver::DisplayDriver() : display(GxEPD2_DRIVER_CLASS(/*CS=*/27, /*DC=*/14, /*RST=*/12, /*BUSY=*/13))
{
}

void DisplayDriver::init()
{
    Serial.println(F("[eINK] Initializing display"));

    SPI.begin(18, -1, 23, -1); // SCK=18, MISO=-1, MOSI=23, SS=-1 (unused)
    Serial.println(F("[eINK] SPI initialized (VSPI: MOSI=23, SCK=18)"));

    Serial.println(F("[eINK] select SPI"));
    display.epd2.selectSPI(
        SPI,
        SPISettings(10000000, // 10 MHz (if stability issues occur, use 4 MHz)
                    MSBFIRST,
                    SPI_MODE0));
    Serial.println(F("[eINK] SPI settings applied"));

    display.init(115200, true, 2, false);
    display.setRotation(0);
    Serial.println(F("[eINK] Ready!"));
}

void DisplayDriver::showBootScreen()
{
    Serial.println(F("[DISPLAY] Initializing boot screen..."));

    uint16_t x = ((800 - BOOTSCREEN_WIDTH) / 2);
    uint16_t y = ((480 - BOOTSCREEN_HEIGHT) / 2);

    display.setFullWindow();
    display.firstPage();

    do
    {
        display.fillScreen(GxEPD_WHITE);
        display.drawBitmap(x, y, epd_bitmap_bootscreen_234x285, BOOTSCREEN_WIDTH, BOOTSCREEN_HEIGHT, GxEPD_BLACK);
    } while (display.nextPage());

    Serial.println(F("[DISPLAY] Boot screen done"));
}

void DisplayDriver::displayNotification(const char *title, const char *subtitle, MessageType type)
{
    const uint16_t titleColor = (type == MessageType::ERROR) ? GxEPD_RED : GxEPD_BLACK;
    const uint16_t subtitleColor = GxEPD_BLACK;

    const uint16_t imgX = (800 - BOOTSCREEN_WIDTH) / 2;
    const uint16_t imgY = (480 - BOOTSCREEN_HEIGHT) / 2;
    const uint16_t imgBottom = imgY + BOOTSCREEN_HEIGHT;
    const uint16_t gap = (480 - imgBottom) / 3;
    const uint16_t titleY = imgBottom + gap;
    const uint16_t subtitleY = titleY + gap;

    display.setFullWindow();
    display.firstPage();
    do
    {
        display.fillScreen(GxEPD_WHITE);
        display.setFont(&FreeMonoBold9pt7b);
        display.setTextWrap(false);

        // bootscreen
        display.drawBitmap(imgX, imgY, epd_bitmap_bootscreen_234x285,
                           BOOTSCREEN_WIDTH, BOOTSCREEN_HEIGHT, GxEPD_BLACK);

        // title
        int16_t tbx, tby;
        uint16_t tbw, tbh;
        display.getTextBounds(title, 0, 0, &tbx, &tby, &tbw, &tbh);
        display.setTextColor(titleColor);
        display.setCursor((800 - tbw) / 2 - tbx, titleY);
        display.print(title);

        // subtitle
        display.getTextBounds(subtitle, 0, 0, &tbx, &tby, &tbw, &tbh);
        display.setTextColor(subtitleColor);
        display.setCursor((800 - tbw) / 2 - tbx, subtitleY);
        display.print(subtitle);

    } while (display.nextPage());
}

void DisplayDriver::displayCalendar(CalEvent *events, int count)
{
    time_t now;
    time(&now);
    struct tm *ti = gmtime(&now); // UTC

    char dateStr[40];
    strftime(dateStr, sizeof(dateStr), "%A, %d %B %Y  (UTC)", ti);

    display.setFullWindow();
    display.firstPage();
    do
    {
        display.fillScreen(GxEPD_WHITE);
        display.setFont(&FreeMonoBold9pt7b);

        // Naglowek z data z czerwonym tlem
        display.fillRect(0, 0, 800, 34, GxEPD_RED);
        display.setTextColor(GxEPD_WHITE);
        display.setCursor(10, 24);
        display.print(dateStr);

        // Lista eventow
        display.setTextColor(GxEPD_BLACK);
        display.setTextWrap(false);

        int y = 64;

        if (count == 0)
        {
            display.setCursor(10, y);
            display.print("No upcoming events");
        }

        for (int i = 0; i < count && y < 460; i++)
        {
            struct tm *st = gmtime(&events[i].start);
            char timeStr[6];
            strftime(timeStr, sizeof(timeStr), "%H:%M", st);
            char datePartStr[6];
            strftime(datePartStr, sizeof(datePartStr), "%d.%m", st);

            char line[64];
            snprintf(line, sizeof(line), "%s %s  %s", datePartStr, timeStr, events[i].title);

            display.setCursor(10, y);
            display.print(line);
            y += 26;
        }
    } while (display.nextPage());
}
