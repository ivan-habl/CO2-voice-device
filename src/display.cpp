#include "display.h"

LGFX lcd;
LGFX_Sprite sprite(&lcd);

void drawInterface(uint16_t co2, float temp, float hum, uint32_t remaining_sec) {
    sprite.fillScreen(TFT_BLACK);

    sprite.setTextColor((uint16_t)TFT_WHITE, (uint16_t)TFT_BLACK);

    // Draw "CO2 Level" centered at top
    sprite.setTextDatum(top_center);
    sprite.setFont(&fonts::lgfxJapanGothic_16);
    sprite.drawString("CO2 Level", 64, 10);

    sprite.setTextDatum(top_center);
    sprite.setFont(&fonts::FreeSansBold24pt7b);
    if (co2 == 0) {
        sprite.drawString("---", 64, 30);
    } else {
        if (co2 > 1500) {
            sprite.setTextColor((uint16_t)TFT_RED, (uint16_t)TFT_BLACK);
        } else if (co2 > 1000) {
            sprite.setTextColor((uint16_t)TFT_YELLOW, (uint16_t)TFT_BLACK);
        } else {
            sprite.setTextColor((uint16_t)TFT_GREEN, (uint16_t)TFT_BLACK);
        }
        sprite.drawString(String(co2), 64, 30);
    }

    sprite.setTextColor((uint16_t)TFT_WHITE, (uint16_t)TFT_BLACK);
    sprite.setFont(&fonts::lgfxJapanGothic_16);

    // Draw countdown (left) and PPM (right) on the same line
    char buf[10];
    sprintf(buf, "%02d:%02d", remaining_sec / 60, remaining_sec % 60);
    sprite.setTextDatum(top_left);
    sprite.setFont(&fonts::Font2);
    sprite.setTextColor((uint16_t)TFT_YELLOW, (uint16_t)TFT_BLACK);
    sprite.drawString(buf, 5, 85);

    sprite.setTextColor((uint16_t)TFT_WHITE, (uint16_t)TFT_BLACK);
    sprite.setTextDatum(top_right);
    sprite.setFont(&fonts::lgfxJapanGothic_16);
    sprite.setTextColor((uint16_t)TFT_PURPLE, (uint16_t)TFT_BLACK);
    sprite.drawString("PPM", 123, 85);

    sprite.drawLine(10, 110, 118, 110, (uint16_t)TFT_DARKGREY);

    sprite.setTextDatum(middle_left);
    sprite.setFont(&fonts::Font2);

    if (co2 == 0) {
        sprite.setTextColor((uint16_t)TFT_ORANGE, (uint16_t)TFT_BLACK);
        sprite.drawString("Temp: --.- C", 10, 125);
        sprite.setTextColor((uint16_t)TFT_CYAN, (uint16_t)TFT_BLACK);
        sprite.drawString("Hum:  --.- %", 10, 145);
    } else {
        sprite.setTextColor((uint16_t)TFT_ORANGE, (uint16_t)TFT_BLACK);
        sprite.drawString("Temp: " + String(temp, 1) + " C", 10, 125);
        sprite.setTextColor((uint16_t)TFT_CYAN, (uint16_t)TFT_BLACK);
        sprite.drawString("Hum:  " + String(hum, 1) + " %", 10, 145);
    }

    sprite.pushSprite(0, 0);
}
