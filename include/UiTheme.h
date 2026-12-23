#pragma once
#include <M5Dial.h>
#include "AppConfig.h"

namespace UiTheme
{
    // Глубокий чёрный фон и нейтральные графитовые поверхности
    static const uint16_t COL_BG = M5Dial.Display.color565(0x00, 0x00, 0x00);
    static const uint16_t COL_CARD = M5Dial.Display.color565(0x00, 0x00, 0x00);
    static const uint16_t COL_BTN = M5Dial.Display.color565(0x00, 0x00, 0x00);
    static const uint16_t COL_BTN_HIT = M5Dial.Display.color565(0x00, 0x00, 0x00);
    static const uint16_t COL_BORDER = M5Dial.Display.color565(0x34, 0x34, 0x3a);

    // Мягкий белый для текста, значков и приглушённый серый для неактивных элементов
    static const uint16_t COL_TEXT = M5Dial.Display.color565(0xe6, 0xe4, 0xdf);
    static const uint16_t COL_MUTED = M5Dial.Display.color565(0x78, 0x77, 0x74);

    // Акценты индикации переведены в единый мягкий белый
    static const uint16_t COL_GREEN = M5Dial.Display.color565(0xe2, 0xe0, 0xdb);
    static const uint16_t COL_AMBER = M5Dial.Display.color565(0xe2, 0xe0, 0xdb);
    static const uint16_t COL_BLUE = M5Dial.Display.color565(0xe2, 0xe0, 0xdb);
    static const uint16_t COL_RED = M5Dial.Display.color565(0xe2, 0xe0, 0xdb);

    // Мягкие тёмно-серые заливки активных секторов
    static const uint16_t COL_GREEN_BG = M5Dial.Display.color565(0x00, 0x00, 0x00);
    static const uint16_t COL_AMBER_BG = M5Dial.Display.color565(0x00, 0x00, 0x00);
    static const uint16_t COL_BLUE_BG = M5Dial.Display.color565(0x00, 0x00, 0x00);
    static const uint16_t COL_RED_BG = M5Dial.Display.color565(0x00, 0x00, 0x00);

    // Отрисовка сектора с эффектом нажатия и разной толщиной контура для активного/неактивного состояния
    inline void drawHmiParallelSector(
        M5Canvas &canvas,
        int quad,
        int rOuter,
        int rInner,
        int halfGap,
        uint16_t bgCol,
        uint16_t borderCol,
        uint16_t glow1 = 0,
        uint16_t glow2 = 0,
        bool pressed = false)
    {
        (void)glow1;
        (void)glow2;

        if (pressed)
        {
            rOuter -= 3;
            if (rInner > 0)
                rInner += 2;
            halfGap += 1;
            if (bgCol == COL_BTN)
                bgCol = COL_BTN_HIT;
            if (borderCol == COL_BORDER)
                borderCol = COL_TEXT;
        }

        float strokeW = (borderCol == COL_BORDER) ? 1.0f : 2.5f;
        float halfW = strokeW * 0.5f;

        int xMin = 0, xMax = 240, yMin = 0, yMax = 240;
        if (quad == 0)
        {
            yMax = 120 - halfGap;
        }
        else if (quad == 1)
        {
            xMax = 120 - halfGap;
            yMax = 120 - halfGap;
        }
        else if (quad == 2)
        {
            xMin = 120 + halfGap;
            yMax = 120 - halfGap;
        }
        else if (quad == 3)
        {
            xMax = 120 - halfGap;
            yMin = 120 + halfGap;
        }
        else if (quad == 4)
        {
            xMin = 120 + halfGap;
            yMin = 120 + halfGap;
        }

        canvas.setClipRect(xMin, yMin, xMax - xMin, yMax - yMin);

        canvas.fillArc(120, 120, (float)rOuter, (float)rInner, 0.0f, 360.0f, bgCol);
        canvas.fillArc(120, 120, (float)rOuter, (float)rOuter - strokeW, 0.0f, 360.0f, borderCol);
        if (rInner > 2)
        {
            canvas.fillArc(120, 120, (float)rInner + strokeW, (float)rInner, 0.0f, 360.0f, borderCol);
        }

        if (quad == 0)
        {
            float yEdge = (float)yMax - halfW;
            canvas.drawWideLine((float)(120 - rOuter), yEdge, (float)(120 + rOuter), yEdge, halfW, borderCol);
        }
        else
        {
            bool leftSide = (quad == 1 || quad == 3);
            bool topSide = (quad == 1 || quad == 2);
            float xEdge = leftSide ? ((float)xMax - halfW) : ((float)xMin + halfW);
            float yEdge = topSide ? ((float)yMax - halfW) : ((float)yMin + halfW);

            float dx = xEdge - 120.0f;
            float dy = yEdge - 120.0f;
            float spanY = (fabsf(dx) < (float)rOuter) ? sqrtf((float)(rOuter * rOuter) - dx * dx) : 0.0f;
            float spanX = (fabsf(dy) < (float)rOuter) ? sqrtf((float)(rOuter * rOuter) - dy * dy) : 0.0f;

            float y1 = topSide ? (120.0f - spanY) : yEdge;
            float y2 = topSide ? yEdge : (120.0f + spanY);
            float x1 = leftSide ? (120.0f - spanX) : xEdge;
            float x2 = leftSide ? xEdge : (120.0f + spanX);

            if (y2 > y1)
                canvas.drawWideLine(xEdge, y1, xEdge, y2, halfW, borderCol);
            if (x2 > x1)
                canvas.drawWideLine(x1, yEdge, x2, yEdge, halfW, borderCol);
        }

        canvas.clearClipRect();
    }

    inline void drawHmiRing(
        M5Canvas &canvas,
        int deg,
        bool isActive,
        uint16_t bgCol,
        uint16_t borderCol,
        uint16_t glow1 = 0,
        uint16_t glow2 = 0)
    {
        (void)bgCol;
        (void)glow1;
        (void)glow2;

        if (isActive && deg > 0)
        {
            int clampedDeg = constrain(deg, 0, 360);
            float startDeg = 270.0f;
            float endDeg = startDeg + (float)clampedDeg;
            canvas.fillArc(120, 120, 118.0f, 110.0f, startDeg, endDeg, borderCol);

            if (clampedDeg < 360)
            {
                const float midR = 114.0f;
                const float capR = 4.0f;
                float sRad = startDeg * 0.01745329f;
                float eRad = endDeg * 0.01745329f;
                canvas.fillSmoothCircle(120.0f + cosf(sRad) * midR, 120.0f + sinf(sRad) * midR, capR, borderCol);
                canvas.fillSmoothCircle(120.0f + cosf(eRad) * midR, 120.0f + sinf(eRad) * midR, capR, borderCol);
            }
        }
    }

    inline void playSafeTone(uint16_t freq, uint32_t durationMs)
    {
        if (!AppConfig::ENABLE_BUZZER)
            return;

        static unsigned long lastToneMs = 0;
        unsigned long now = millis();
        if (now - lastToneMs < 120)
            return;
        if (M5Dial.Speaker.isPlaying())
            return;

        lastToneMs = now;
        M5Dial.Speaker.tone(freq, durationMs);
    }

    inline void beepClick()
    {
        playSafeTone(3200, 10);
    }

    inline void beepConfirm()
    {
        playSafeTone(750, 14);
    }

    inline void beepTrunkDone()
    {
        if (!AppConfig::ENABLE_BUZZER)
            return;
        M5Dial.Speaker.tone(740, 18);
        delay(35);
        M5Dial.Speaker.tone(1040, 24);
    }

    inline void beepError()
    {
        playSafeTone(320, 35);
    }

    inline void beepMode(int modeIdx)
    {
        static const uint16_t tones[] = {520, 740, 980};
        uint16_t freq = (modeIdx >= 0 && modeIdx < 3) ? tones[modeIdx] : 740;
        playSafeTone(freq, 14);
    }
}
