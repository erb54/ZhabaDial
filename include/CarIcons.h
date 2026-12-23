#pragma once
#include <M5Dial.h>

namespace CarIcons
{
    // Мультимедиа (1-в-1 из icons.js)
    void drawPlayPause(M5Canvas &canvas, int cx, int cy, int size, uint16_t color);
    void drawPlay(M5Canvas &canvas, int cx, int cy, int size, uint16_t color);
    void drawPause(M5Canvas &canvas, int cx, int cy, int size, uint16_t color);
    void drawMute(M5Canvas &canvas, int cx, int cy, int size, uint16_t color);
    void drawSpeaker(M5Canvas &canvas, int cx, int cy, int size, uint16_t color);
    void drawThermometer(M5Canvas &canvas, int cx, int cy, int size, uint16_t color);
    void drawPrev(M5Canvas &canvas, int cx, int cy, int size, uint16_t color);
    void drawNext(M5Canvas &canvas, int cx, int cy, int size, uint16_t color);

    // Климат и обогревы (1-в-1 из icons.js)
    void drawSnowflakeAC(M5Canvas &canvas, int cx, int cy, int size, uint16_t color);
    void drawSteeringHeat(M5Canvas &canvas, int cx, int cy, int size, uint16_t color);
    void drawDefrostFront(M5Canvas &canvas, int cx, int cy, int size, uint16_t color);
    void drawWindshieldHeat(M5Canvas &canvas, int cx, int cy, int size, uint16_t color);
    void drawDefrostRear(M5Canvas &canvas, int cx, int cy, int size, uint16_t color);
    void drawSeatClimate(M5Canvas &canvas, int cx, int cy, int size, int level, bool isRight, uint16_t activeCol, uint16_t inactiveCol, bool isVentMode = false);

    // Кузов / Багажник (1-в-1 из icons.js)
    void drawTrunkOpen(M5Canvas &canvas, int cx, int cy, int size, uint16_t color);
    void drawTrunkClosed(M5Canvas &canvas, int cx, int cy, int size, uint16_t color);

    // ЦЗ
    void drawLockOpen(M5Canvas &canvas, int cx, int cy, int size, uint16_t color);
    void drawLockClosed(M5Canvas &canvas, int cx, int cy, int size, uint16_t color);

    // Гипножаба (экран подключения и синхронизации)
    void drawHypnoToad(M5Canvas &canvas, int cx, int cy, int size, uint16_t bodyCol, uint16_t eyeCol, float phaseRad);
}
