#ifndef SCREEN_H
#define SCREEN_H

#include <U8g2lib.h>
#include <U8x8lib.h>
#include <MUIU8g2.h>

#define RESET U8X8_PIN_NONE // Reset pin
#define SDA 5
#define SCL 6

extern U8G2_SSD1306_72X40_ER_F_HW_I2C u8g2;

constexpr int width = 72;
constexpr int height = 40;
constexpr int xOffset = 0; // = (132-w)/2
constexpr int yOffset = 0; // = (64-h)/2

void initScreen();
void drawTest();
void drawString(const char* str, int x, int y);
void drawStr0(const char* str);
void drawStr1(const char* str);
void drawStr2(const char* str);
void updateScreen();

#endif // SCREEN_H