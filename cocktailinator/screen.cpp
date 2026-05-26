#include "screen.h"
#include <Wire.h>
#include <stdio.h>

U8G2_SSD1306_72X40_ER_F_HW_I2C u8g2(U8G2_R0, /* reset=*/RESET);

namespace {

char line0[32] = "";
char line1[96] = "";
char line2[24] = "";
uint32_t line1StartMillis = 0;

void copyText(char* dst, size_t dstSize, const char* src) {
    if (dstSize == 0) return;
    if (src == nullptr) {
        dst[0] = '\0';
        return;
    }
    snprintf(dst, dstSize, "%s", src);
}

void renderScreen() {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tr);

    if (line0[0] != '\0') {
        u8g2.drawStr(xOffset, yOffset + 9, line0);
    }

    if (line1[0] != '\0') {
        u8g2.setFont(u8g2_font_8x13_tr);
        const int textWidth = u8g2.getStrWidth(line1);
        int x = xOffset;
        if (textWidth > width) {
            const uint16_t cycle = static_cast<uint16_t>(textWidth + width);
            const uint16_t phase = static_cast<uint16_t>(((millis() - line1StartMillis) / 40) % cycle);
            x = xOffset + width - phase;
        }
        u8g2.drawStr(x, yOffset + 23, line1);
        u8g2.setFont(u8g2_font_6x10_tr);
    }

    if (line2[0] != '\0') {
        u8g2.drawStr(xOffset, yOffset + 36, line2);
    }

    u8g2.sendBuffer();
}

}

void drawTest() {
    copyText(line0, sizeof(line0), " Cocktail");
    copyText(line1, sizeof(line1), "Maker MK3");
    copyText(line2, sizeof(line2), "");
    renderScreen();
}

void initScreen() {
    Wire.begin(SDA, SCL);
    u8g2.begin();
    u8g2.setContrast(255);    // set contrast to maximum
    u8g2.setBusClock(400000); // 400kHz I2C
    drawTest();
}

void drawString(const char* str, int x, int y) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawStr(xOffset + x, yOffset + y, str);
    u8g2.sendBuffer();
}

void drawStr0(const char* str) {
    copyText(line0, sizeof(line0), str);
    renderScreen();
}
void drawStr1(const char* str) {
    if (str == nullptr) {
        str = "";
    }
    if (strncmp(line1, str, sizeof(line1)) != 0) {
        copyText(line1, sizeof(line1), str);
        line1StartMillis = millis();
    }
    renderScreen();
}
void drawStr2(const char* str) {
    copyText(line2, sizeof(line2), str);
    renderScreen();
}

void updateScreen() {
    renderScreen();
}