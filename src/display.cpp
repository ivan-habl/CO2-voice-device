#include "display.h"

LGFX lcd;
LGFX_Sprite sprite(&lcd);

void drawInterface(uint16_t co2, float temp, float hum) {
    sprite.fillScreen(TFT_BLACK);

    sprite.setTextColor(TFT_WHITE, TFT_BLACK);
    sprite.setTextDatum(top_center);

    sprite.setFont(&fonts::lgfxJapanGothic_16);
    sprite.drawString("CO2 Level", 64, 10);

    sprite.setFont(&fonts::FreeSansBold24pt7b);
    if (co2 == 0) {
        sprite.drawString("---", 64, 40);
    } else {
        if (co2 > 1500) {
            sprite.setTextColor(TFT_RED, TFT_BLACK);
        } else if (co2 > 1000) {
            sprite.setTextColor(TFT_YELLOW, TFT_BLACK);
        } else {
            sprite.setTextColor(TFT_GREEN, TFT_BLACK);
        }
        sprite.drawString(String(co2), 64, 40);
    }

    sprite.setTextColor(TFT_WHITE, TFT_BLACK);
    sprite.setFont(&fonts::lgfxJapanGothic_16);
    sprite.drawString("PPM", 64, 85);

    sprite.drawLine(10, 110, 118, 110, TFT_DARKGREY);

    sprite.setTextDatum(middle_left);
    sprite.setFont(&fonts::Font2);

    if (co2 == 0) {
        sprite.drawString("Temp: --.- C", 10, 125);
        sprite.drawString("Hum:  --.- %", 10, 145);
    } else {
        sprite.drawString("Temp: " + String(temp, 1) + " C", 10, 125);
        sprite.drawString("Hum:  " + String(hum, 1) + " %", 10, 145);
    }

    sprite.pushSprite(0, 0);
}
