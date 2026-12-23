#include "CarIcons.h"
#include <math.h>

namespace CarIcons
{
    static inline int sx(int cx, int size, float x24)
    {
        return cx - size / 2 + (int)lroundf((x24 / 24.0f) * size);
    }

    static inline int sy(int cy, int size, float y24)
    {
        return cy - size / 2 + (int)lroundf((y24 / 24.0f) * size);
    }

    // Толстая линия со скруглёнными краями (hw — полуширина в пикселях; hw=1.5 -> ~4px, hw=2.0 -> ~5px)
    static void drawBoldLine(M5Canvas &canvas, int x0, int y0, int x1, int y1, float hw, uint16_t color)
    {
        float r = max(0.8f, hw);
        canvas.drawWideLine((float)x0, (float)y0, (float)x1, (float)y1, r, color);
    }

    // Сплошной Play / Pause
    void drawPlayPause(M5Canvas &canvas, int cx, int cy, int size, uint16_t color)
    {
        canvas.fillTriangle(
            sx(cx, size, 3.0f), sy(cy, size, 4.5f),
            sx(cx, size, 13.5f), sy(cy, size, 12.0f),
            sx(cx, size, 3.0f), sy(cy, size, 19.5f),
            color);

        int barW = max(3, (int)lroundf(size * 0.11f));
        int barH = sy(cy, size, 19.5f) - sy(cy, size, 4.5f);
        int topY = sy(cy, size, 4.5f);

        canvas.fillRoundRect(sx(cx, size, 15.5f), topY, barW, barH, 1, color);
        canvas.fillRoundRect(sx(cx, size, 19.5f), topY, barW, barH, 1, color);
    }

    // Сплошной Play
    void drawPlay(M5Canvas &canvas, int cx, int cy, int size, uint16_t color)
    {
        canvas.fillTriangle(
            sx(cx, size, 5.5f), sy(cy, size, 4.0f),
            sx(cx, size, 20.5f), sy(cy, size, 12.0f),
            sx(cx, size, 5.5f), sy(cy, size, 20.0f),
            color);
    }

    // Сплошной Pause
    void drawPause(M5Canvas &canvas, int cx, int cy, int size, uint16_t color)
    {
        int barW = max(4, (int)lroundf(size * 0.16f));
        int barH = sy(cy, size, 19.5f) - sy(cy, size, 4.5f);
        int topY = sy(cy, size, 4.5f);

        canvas.fillRoundRect(sx(cx, size, 6.5f), topY, barW, barH, 2, color);
        canvas.fillRoundRect(sx(cx, size, 14.0f), topY, barW, barH, 2, color);
    }

    // Сплошной динамик + жирный крестик Mute
    void drawMute(M5Canvas &canvas, int cx, int cy, int size, uint16_t color)
    {
        int x2 = sx(cx, size, 2.0f);
        int x6 = sx(cx, size, 6.5f);
        int x11 = sx(cx, size, 11.5f);
        int y5 = sy(cy, size, 4.5f);
        int y9 = sy(cy, size, 8.8f);
        int y15 = sy(cy, size, 15.2f);
        int y19 = sy(cy, size, 19.5f);

        canvas.fillRoundRect(x2, y9, x6 - x2 + 1, y15 - y9 + 1, 1, color);
        canvas.fillTriangle(x6, y9, x11, y5, x11, y19, color);
        canvas.fillTriangle(x6, y9, x11, y19, x6, y15, color);

        drawBoldLine(canvas, sx(cx, size, 15.5f), y9, sx(cx, size, 21.5f), y15, 1.5f, color);
        drawBoldLine(canvas, sx(cx, size, 21.5f), y9, sx(cx, size, 15.5f), y15, 1.5f, color);
    }

    // Сплошной Prev
    void drawPrev(M5Canvas &canvas, int cx, int cy, int size, uint16_t color)
    {
        int barW = max(3, (int)lroundf(size * 0.12f));
        int topY = sy(cy, size, 4.5f);
        int botY = sy(cy, size, 19.5f);

        canvas.fillRoundRect(sx(cx, size, 4.5f), topY, barW, botY - topY, 1, color);
        canvas.fillTriangle(
            sx(cx, size, 19.5f), topY,
            sx(cx, size, 8.5f), sy(cy, size, 12.0f),
            sx(cx, size, 19.5f), botY,
            color);
    }

    // Сплошной Next
    void drawNext(M5Canvas &canvas, int cx, int cy, int size, uint16_t color)
    {
        int barW = max(3, (int)lroundf(size * 0.12f));
        int topY = sy(cy, size, 4.5f);
        int botY = sy(cy, size, 19.5f);

        canvas.fillTriangle(
            sx(cx, size, 4.5f), topY,
            sx(cx, size, 15.5f), sy(cy, size, 12.0f),
            sx(cx, size, 4.5f), botY,
            color);
        canvas.fillRoundRect(sx(cx, size, 19.5f) - barW, topY, barW, botY - topY, 1, color);
    }

    // Кресло с волнами (обогрев) или горизонтальными потоками (обдув) и 3 шкалами уровня
    void drawSeatClimate(M5Canvas &canvas, int cx, int cy, int size, int level, bool isRight, uint16_t activeCol, uint16_t inactiveCol, bool isVentMode)
    {
        uint16_t seatCol = (level > 0) ? activeCol : inactiveCol;
        auto fx = [&](float x24)
        { return sx(cx, size, isRight ? (24.0f - x24) : x24); };
        auto fy = [&](float y24)
        { return sy(cy, size, y24); };

        float scale = (float)size / 36.0f;
        float seatHw = max(1.8f, 2.0f * scale);
        float waveHw = max(1.1f, 1.25f * scale);

        // Подголовник
        drawBoldLine(canvas, fx(5.5f), fy(2.0f), fx(7.0f), fy(5.2f), seatHw * 0.9f, seatCol);
        // Спинка кресла
        drawBoldLine(canvas, fx(6.8f), fy(6.5f), fx(9.5f), fy(14.5f), seatHw, seatCol);
        // Подушка сиденья
        drawBoldLine(canvas, fx(9.5f), fy(14.5f), fx(19.0f), fy(14.5f), seatHw, seatCol);

        uint16_t waveCol = (level > 0) ? activeCol : inactiveCol;
        if (isVentMode)
        {
            float ys[3] = {6.2f, 9.0f, 11.8f};
            for (int i = 0; i < 3; i++)
            {
                drawBoldLine(canvas, fx(11.2f), fy(ys[i]), fx(17.8f), fy(ys[i]), waveHw, waveCol);
                canvas.fillSmoothCircle((float)fx(19.2f), (float)fy(ys[i]), max(1.3f, waveHw * 1.15f), waveCol);
            }
        }
        else
        {
            float wx[2] = {13.0f, 17.0f};
            for (int i = 0; i < 2; i++)
            {
                drawBoldLine(canvas, fx(wx[i]), fy(11.0f), fx(wx[i] - 0.8f), fy(8.5f), waveHw, waveCol);
                drawBoldLine(canvas, fx(wx[i] - 0.8f), fy(8.5f), fx(wx[i] + 0.8f), fy(6.0f), waveHw, waveCol);
            }
        }

        // 3 крупных сегмента уровня под креслом
        int barW = max(6, size / 4);
        int barH = max(5, (int)lroundf(size * 0.12f));
        int gap = max(3, (int)lroundf(size * 0.065f));
        int totalW = barW * 3 + gap * 2;
        int startX = cx - totalW / 2;
        int barY = fy(18.5f);

        for (int i = 0; i < 3; i++)
        {
            uint16_t barCol = (i < level) ? activeCol : inactiveCol;
            canvas.fillRoundRect(startX + i * (barW + gap), barY, barW, barH, max(2, barH / 2), barCol);
        }
    }

    // Кондиционер (снежинка)
    void drawSnowflakeAC(M5Canvas &canvas, int cx, int cy, int size, uint16_t color)
    {
        drawBoldLine(canvas, sx(cx, size, 12), sy(cy, size, 2), sx(cx, size, 12), sy(cy, size, 22), 1.3f, color);
        drawBoldLine(canvas, sx(cx, size, 3.3f), sy(cy, size, 7), sx(cx, size, 20.7f), sy(cy, size, 17), 1.3f, color);
        drawBoldLine(canvas, sx(cx, size, 20.7f), sy(cy, size, 7), sx(cx, size, 3.3f), sy(cy, size, 17), 1.3f, color);
    }

    // Обогрев руля
    void drawSteeringHeat(M5Canvas &canvas, int cx, int cy, int size, uint16_t color)
    {
        int rOuter = (int)lroundf(size * 0.31f);
        int wheelX = sx(cx, size, 10.5f);
        int wheelY = sy(cy, size, 12.0f);

        canvas.drawArc(wheelX, wheelY, rOuter, rOuter - 3, 0.0f, 360.0f, color);
        canvas.fillSmoothCircle(wheelX, wheelY, max(2, (int)lroundf(size * 0.09f)), color);

        drawBoldLine(canvas, sx(cx, size, 3.5f), sy(cy, size, 11.0f), sx(cx, size, 17.5f), sy(cy, size, 11.0f), 1.3f, color);
        drawBoldLine(canvas, wheelX, sy(cy, size, 13.0f), wheelX, sy(cy, size, 19.5f), 1.3f, color);
    }

    static void drawWindshieldFrame(M5Canvas &canvas, int cx, int cy, int size, uint16_t color)
    {
        drawBoldLine(canvas, sx(cx, size, 3), sy(cy, size, 6.5f), sx(cx, size, 12), sy(cy, size, 5.5f), 1.3f, color);
        drawBoldLine(canvas, sx(cx, size, 12), sy(cy, size, 5.5f), sx(cx, size, 21), sy(cy, size, 6.5f), 1.3f, color);
        drawBoldLine(canvas, sx(cx, size, 21), sy(cy, size, 6.5f), sx(cx, size, 18), sy(cy, size, 16.0f), 1.3f, color);
        drawBoldLine(canvas, sx(cx, size, 18), sy(cy, size, 16.0f), sx(cx, size, 12), sy(cy, size, 15.0f), 1.3f, color);
        drawBoldLine(canvas, sx(cx, size, 12), sy(cy, size, 15.0f), sx(cx, size, 6), sy(cy, size, 16.0f), 1.3f, color);
        drawBoldLine(canvas, sx(cx, size, 6), sy(cy, size, 16.0f), sx(cx, size, 3), sy(cy, size, 6.5f), 1.3f, color);
    }

    void drawDefrostFront(M5Canvas &canvas, int cx, int cy, int size, uint16_t color)
    {
        drawWindshieldFrame(canvas, cx, cy, size, color);
        float xs[3] = {8.0f, 12.0f, 16.0f};
        for (int i = 0; i < 3; i++)
        {
            drawBoldLine(canvas, sx(cx, size, xs[i]), sy(cy, size, 19.5f), sx(cx, size, xs[i] - 0.6f), sy(cy, size, 16.0f), 1.2f, color);
            drawBoldLine(canvas, sx(cx, size, xs[i] - 0.6f), sy(cy, size, 16.0f), sx(cx, size, xs[i] + 0.6f), sy(cy, size, 12.5f), 1.2f, color);
        }
    }

    void drawWindshieldHeat(M5Canvas &canvas, int cx, int cy, int size, uint16_t color)
    {
        drawWindshieldFrame(canvas, cx, cy, size, color);
        float xs[3] = {8.5f, 12.2f, 15.8f};
        for (int i = 0; i < 3; i++)
        {
            drawBoldLine(canvas, sx(cx, size, xs[i]), sy(cy, size, 8.6f), sx(cx, size, xs[i] - 1.0f), sy(cy, size, 11.2f), 1.1f, color);
            drawBoldLine(canvas, sx(cx, size, xs[i] - 1.0f), sy(cy, size, 11.2f), sx(cx, size, xs[i] + 0.5f), sy(cy, size, 14.0f), 1.1f, color);
        }
    }

    void drawDefrostRear(M5Canvas &canvas, int cx, int cy, int size, uint16_t color)
    {
        int x = sx(cx, size, 3.0f);
        int y = sy(cy, size, 6.0f);
        int w = sx(cx, size, 21.0f) - x;
        int h = sy(cy, size, 16.0f) - y;
        canvas.fillRoundRect(x, y, w, h, 3, color);
        canvas.fillRoundRect(x + 2, y + 2, w - 4, h - 4, 2, TFT_BLACK);

        float xs[3] = {8.0f, 12.0f, 16.0f};
        for (int i = 0; i < 3; i++)
        {
            drawBoldLine(canvas, sx(cx, size, xs[i]), sy(cy, size, 19.5f), sx(cx, size, xs[i] - 0.6f), sy(cy, size, 16.0f), 1.2f, color);
            drawBoldLine(canvas, sx(cx, size, xs[i] - 0.6f), sy(cy, size, 16.0f), sx(cx, size, xs[i] + 0.6f), sy(cy, size, 12.5f), 1.2f, color);
        }
    }

    static void drawCrossoverBody(M5Canvas &canvas, int cx, int cy, int size, uint16_t color)
    {
        float hw = max(1.3f, size * 0.032f);
        // Крыша и рамка бокового окна: M3 6h12 / M13 6v5H3
        drawBoldLine(canvas, sx(cx, size, 3.0f), sy(cy, size, 6.0f), sx(cx, size, 15.0f), sy(cy, size, 6.0f), hw, color);
        drawBoldLine(canvas, sx(cx, size, 13.0f), sy(cy, size, 6.0f), sx(cx, size, 13.0f), sy(cy, size, 11.0f), hw * 0.85f, color);
        drawBoldLine(canvas, sx(cx, size, 13.0f), sy(cy, size, 11.0f), sx(cx, size, 3.0f), sy(cy, size, 11.0f), hw * 0.85f, color);

        // Задний бампер и порог: M19 13.5V18h-8.5 / M5.5 18H3
        drawBoldLine(canvas, sx(cx, size, 19.0f), sy(cy, size, 13.5f), sx(cx, size, 19.0f), sy(cy, size, 18.0f), hw, color);
        drawBoldLine(canvas, sx(cx, size, 19.0f), sy(cy, size, 18.0f), sx(cx, size, 10.5f), sy(cy, size, 18.0f), hw, color);
        drawBoldLine(canvas, sx(cx, size, 5.5f), sy(cy, size, 18.0f), sx(cx, size, 3.0f), sy(cy, size, 18.0f), hw, color);

        // Заднее колесо: circle cx="8" cy="18" r="2.5"
        float wheelR = (2.5f / 24.0f) * (float)size;
        float wx = (float)sx(cx, size, 8.0f);
        float wy = (float)sy(cy, size, 18.0f);
        canvas.fillSmoothCircle(wx, wy, wheelR + hw * 0.7f, color);
        canvas.fillSmoothCircle(wx, wy, max(1.0f, wheelR - hw * 0.8f), TFT_BLACK);
    }

    void drawTrunkOpen(M5Canvas &canvas, int cx, int cy, int size, uint16_t color)
    {
        float hw = max(1.3f, size * 0.032f);
        drawCrossoverBody(canvas, cx, cy, size, color);
        // Поднятая дверь: M15 6l6-2.5
        drawBoldLine(canvas, sx(cx, size, 15.0f), sy(cy, size, 6.0f), sx(cx, size, 21.0f), sy(cy, size, 3.5f), hw, color);
        // Стрелка вверх: M21.5 12.5v-5 / polyline 20 9 21.5 7.5 23 9
        drawBoldLine(canvas, sx(cx, size, 21.5f), sy(cy, size, 12.5f), sx(cx, size, 21.5f), sy(cy, size, 7.5f), hw * 0.85f, color);
        drawBoldLine(canvas, sx(cx, size, 20.0f), sy(cy, size, 9.0f), sx(cx, size, 21.5f), sy(cy, size, 7.5f), hw * 0.85f, color);
        drawBoldLine(canvas, sx(cx, size, 23.0f), sy(cy, size, 9.0f), sx(cx, size, 21.5f), sy(cy, size, 7.5f), hw * 0.85f, color);
    }

    void drawTrunkClosed(M5Canvas &canvas, int cx, int cy, int size, uint16_t color)
    {
        float hw = max(1.3f, size * 0.032f);
        drawCrossoverBody(canvas, cx, cy, size, color);
        // Закрытая дверь: M15 6l4 7.5
        drawBoldLine(canvas, sx(cx, size, 15.0f), sy(cy, size, 6.0f), sx(cx, size, 19.0f), sy(cy, size, 13.5f), hw, color);
        // Стрелка вниз: M21.5 7.5v5 / polyline 20 11 21.5 12.5 23 11
        drawBoldLine(canvas, sx(cx, size, 21.5f), sy(cy, size, 7.5f), sx(cx, size, 21.5f), sy(cy, size, 12.5f), hw * 0.85f, color);
        drawBoldLine(canvas, sx(cx, size, 20.0f), sy(cy, size, 11.0f), sx(cx, size, 21.5f), sy(cy, size, 12.5f), hw * 0.85f, color);
        drawBoldLine(canvas, sx(cx, size, 23.0f), sy(cy, size, 11.0f), sx(cx, size, 21.5f), sy(cy, size, 12.5f), hw * 0.85f, color);
    }

    void drawLockClosed(M5Canvas &canvas, int cx, int cy, int size, uint16_t color)
    {
        float hw = max(1.4f, size * 0.048f);
        auto fx = [&](float x24)
        { return (float)sx(cx, size, x24); };
        auto fy = [&](float y24)
        { return (float)sy(cy, size, y24); };

        // Дужка закрытого замка
        float arcCx = fx(12.0f);
        float arcCy = fy(9.5f);
        float rOut = size * 0.23f;
        float rIn = max(1.0f, rOut - hw * 1.8f);
        canvas.fillArc((int)arcCx, (int)arcCy, (int)rOut, (int)rIn, 180, 360, color);
        canvas.drawWideLine(fx(7.5f), fy(9.2f), fx(7.5f), fy(11.5f), hw * 0.9f, color);
        canvas.drawWideLine(fx(16.5f), fy(9.2f), fx(16.5f), fy(11.5f), hw * 0.9f, color);

        // Сплошной корпус замка
        int bx = (int)fx(5.0f);
        int by = (int)fy(11.0f);
        int bw = max(4, (int)(fx(19.0f) - fx(5.0f)));
        int bh = max(4, (int)(fy(20.5f) - fy(11.0f)));
        canvas.fillRoundRect(bx, by, bw, bh, max(2, size / 10), color);

        // Контрастная замочная скважина по центру
        canvas.fillSmoothCircle(fx(12.0f), fy(14.8f), max(1.2f, size * 0.065f), TFT_BLACK);
        canvas.drawWideLine(fx(12.0f), fy(15.0f), fx(12.0f), fy(17.8f), max(1.0f, size * 0.045f), TFT_BLACK);
    }

    void drawLockOpen(M5Canvas &canvas, int cx, int cy, int size, uint16_t color)
    {
        float hw = max(1.4f, size * 0.048f);
        auto fx = [&](float x24)
        { return (float)sx(cx, size, x24); };
        auto fy = [&](float y24)
        { return (float)sy(cy, size, y24); };

        // Приподнятая открытая дужка замка (смещена влево и вверх)
        float arcCx = fx(8.5f);
        float arcCy = fy(7.2f);
        float rOut = size * 0.22f;
        float rIn = max(1.0f, rOut - hw * 1.8f);
        canvas.fillArc((int)arcCx, (int)arcCy, (int)rOut, (int)rIn, 180, 360, color);
        // Левая стойка дужки входит в корпус, правая — висит в воздухе
        canvas.drawWideLine(fx(4.3f), fy(7.0f), fx(4.3f), fy(11.5f), hw * 0.9f, color);
        canvas.drawWideLine(fx(12.7f), fy(7.0f), fx(12.7f), fy(8.5f), hw * 0.9f, color);

        // Сплошной корпус замка (чуть правее для баланса)
        int bx = (int)fx(6.0f);
        int by = (int)fy(11.0f);
        int bw = max(4, (int)(fx(20.0f) - fx(6.0f)));
        int bh = max(4, (int)(fy(20.5f) - fy(11.0f)));
        canvas.fillRoundRect(bx, by, bw, bh, max(2, size / 10), color);

        // Контрастная замочная скважина
        canvas.fillSmoothCircle(fx(13.0f), fy(14.8f), max(1.2f, size * 0.065f), TFT_BLACK);
        canvas.drawWideLine(fx(13.0f), fy(15.0f), fx(13.0f), fy(17.8f), max(1.0f, size * 0.045f), TFT_BLACK);
    }

    void drawSpeaker(M5Canvas &canvas, int cx, int cy, int size, uint16_t color)
    {
        // Корпус и диффузор динамика по сетке 24x24
        canvas.fillRect(sx(cx, size, 3.0f), sy(cy, size, 9.0f), sx(cx, size, 7.5f) - sx(cx, size, 3.0f), sy(cy, size, 15.0f) - sy(cy, size, 9.0f), color);
        canvas.fillTriangle(
            sx(cx, size, 7.0f), sy(cy, size, 9.0f),
            sx(cx, size, 12.5f), sy(cy, size, 4.5f),
            sx(cx, size, 12.5f), sy(cy, size, 19.5f),
            color);
        canvas.fillTriangle(
            sx(cx, size, 7.0f), sy(cy, size, 9.0f),
            sx(cx, size, 7.0f), sy(cy, size, 15.0f),
            sx(cx, size, 12.5f), sy(cy, size, 19.5f),
            color);

        // Две звуковые волны справа от динамика
        float hw = max(1.6f, size * 0.032f);
        int waveCx = sx(cx, size, 12.0f);
        float r1 = (4.5f / 24.0f) * (float)size;
        float r2 = (8.5f / 24.0f) * (float)size;
        canvas.fillArc((float)waveCx, (float)cy, r1 + hw, max(1.0f, r1 - hw), 315.0f, 405.0f, color);
        canvas.fillArc((float)waveCx, (float)cy, r2 + hw, max(1.0f, r2 - hw), 315.0f, 405.0f, color);
    }

    void drawThermometer(M5Canvas &canvas, int cx, int cy, int size, uint16_t color)
    {
        int stemW = max(6, (int)lroundf(size * 0.19f));
        int stemTop = sy(cy, size, 2.5f);
        int bulbCy = sy(cy, size, 17.5f);
        float bulbR = max(5.0f, size * 0.165f);

        // Вертикальный корпус термометра и нижний резервуар
        canvas.fillRoundRect(cx - stemW / 2, stemTop, stemW, bulbCy - stemTop, stemW / 2, color);
        canvas.fillSmoothCircle((float)cx, (float)bulbCy, bulbR, color);

        // Внутренний просвет столбика (эффект полой трубки)
        int innerW = max(2, stemW / 3);
        int innerTop = stemTop + max(3, stemW / 2);
        canvas.fillRoundRect(cx - innerW / 2, innerTop, innerW, bulbCy - innerTop - (int)(bulbR * 0.45f), innerW / 2, TFT_BLACK);

        // Три горизонтальные риски шкалы справа от трубки
        float tickHw = max(1.2f, size * 0.022f);
        int tickX1 = cx + stemW / 2 + max(3, (int)lroundf(size * 0.04f));
        int tickX2 = tickX1 + max(4, (int)lroundf(size * 0.08f));
        float ys[3] = {5.5f, 8.8f, 12.1f};
        for (int i = 0; i < 3; i++)
        {
            int ty = sy(cy, size, ys[i]);
            drawBoldLine(canvas, tickX1, ty, tickX2, ty, tickHw, color);
        }
    }

    static void drawEyeSpiral(M5Canvas &canvas, float ex, float ey, float maxR, float phaseRad, float strokeHw, uint16_t eyeCol)
    {
        // Тёмная подложка глаза + тонкий контур век
        canvas.fillSmoothCircle(ex, ey, maxR + strokeHw, TFT_BLACK);

        const int steps = 44;
        const float turns = 2.35f;
        float prevX = ex;
        float prevY = ey;

        for (int i = 1; i <= steps; i++)
        {
            float t = (float)i / (float)steps;
            float r = t * (maxR - strokeHw * 0.6f);
            float ang = phaseRad + t * turns * 6.2831853f;
            float curX = ex + cosf(ang) * r;
            float curY = ey + sinf(ang) * r;
            canvas.drawWideLine(prevX, prevY, curX, curY, strokeHw * (0.65f + 0.35f * t), eyeCol);
            prevX = curX;
            prevY = curY;
        }
    }

    void drawHypnoToad(M5Canvas &canvas, int cx, int cy, int size, uint16_t bodyCol, uint16_t eyeCol, float phaseRad)
    {
        float hw = max(1.8f, size * 0.024f);
        auto fx = [&](float x24)
        { return (float)sx(cx, size, x24); };
        auto fy = [&](float y24)
        { return (float)sy(cy, size, y24); };

        // 1. Массивное туловище и спинной панцирь (сплошной эллипс + вырез снизу для посадки)
        float bodyCx = fx(13.2f);
        float bodyCy = fy(13.8f);
        float bodyRx = size * 0.27f;
        float bodyRy = size * 0.21f;

        canvas.fillEllipse((int)bodyCx, (int)bodyCy, (int)bodyRx, (int)bodyRy, bodyCol);
        canvas.fillEllipse((int)bodyCx, (int)bodyCy, (int)(bodyRx - hw * 1.4f), (int)(bodyRy - hw * 1.4f), TFT_BLACK);

        // Выхлопное сопло силового ранца WH40k на загривке
        canvas.fillRoundRect((int)fx(15.2f), (int)fy(6.8f), (int)(size * 0.13f), (int)(size * 0.10f), 3, bodyCol);
        canvas.drawWideLine(fx(15.0f), fy(8.8f), fx(18.5f), fy(12.5f), hw * 0.85f, bodyCol);

        // Задняя сложенная лапа (монолитное бедро + стопа)
        canvas.fillEllipse((int)fx(16.2f), (int)fy(16.4f), (int)(size * 0.12f), (int)(size * 0.08f), bodyCol);
        canvas.fillEllipse((int)fx(16.2f), (int)fy(16.4f), (int)(size * 0.085f), (int)(size * 0.045f), TFT_BLACK);
        canvas.drawWideLine(fx(13.5f), fy(18.8f), fx(18.8f), fy(18.8f), hw * 1.1f, bodyCol);

        // 2. Широкая голова и тяжёлая челюсть (перекрывает переднюю часть тела)
        float headCx = fx(9.2f);
        float headCy = fy(11.6f);
        float headRx = size * 0.24f;
        float headRy = size * 0.165f;

        canvas.fillEllipse((int)headCx, (int)headCy, (int)headRx, (int)headRy, TFT_BLACK);
        canvas.fillEllipse((int)headCx, (int)headCy, (int)headRx, (int)headRy, bodyCol);
        canvas.fillEllipse((int)headCx, (int)headCy, (int)(headRx - hw * 1.4f), (int)(headRy - hw * 1.4f), TFT_BLACK);

        // Характерная широкая угрюмая пасть жабы (дуга через всю морду)
        canvas.drawWideLine(fx(3.8f), fy(12.2f), fx(8.5f), fy(11.4f), hw, bodyCol);
        canvas.drawWideLine(fx(8.5f), fy(11.4f), fx(13.8f), fy(12.5f), hw, bodyCol);

        // Вокс-прорези на подбородке и ноздри
        canvas.drawWideLine(fx(6.4f), fy(12.8f), fx(6.4f), fy(14.1f), hw * 0.65f, bodyCol);
        canvas.drawWideLine(fx(8.0f), fy(12.7f), fx(8.0f), fy(14.0f), hw * 0.65f, bodyCol);
        canvas.drawWideLine(fx(9.6f), fy(12.8f), fx(9.6f), fy(14.1f), hw * 0.65f, bodyCol);
        canvas.fillSmoothCircle(fx(5.4f), fy(9.8f), hw * 0.75f, bodyCol);
        canvas.fillSmoothCircle(fx(7.0f), fy(9.9f), hw * 0.75f, bodyCol);

        // 3. Передняя опорная лапа
        canvas.drawWideLine(fx(7.4f), fy(15.2f), fx(8.2f), fy(19.0f), hw * 1.2f, bodyCol);
        canvas.drawWideLine(fx(6.2f), fy(19.2f), fx(9.8f), fy(19.2f), hw * 1.1f, bodyCol);

        // 4. Два крупных выпуклых глаза сверху головы
        float leftEyeX = fx(6.6f);
        float leftEyeY = fy(7.2f);
        float leftEyeR = size * 0.115f;

        float rightEyeX = fx(11.8f);
        float rightEyeY = fy(7.4f);
        float rightEyeR = size * 0.135f;

        // Левый глаз + нахмуренный бронещиток
        canvas.fillSmoothCircle(leftEyeX, leftEyeY, leftEyeR + hw * 1.3f, bodyCol);
        drawEyeSpiral(canvas, leftEyeX, leftEyeY, leftEyeR, phaseRad, hw * 0.8f, eyeCol);
        canvas.drawWideLine(fx(4.4f), fy(5.3f), fx(8.6f), fy(5.9f), hw * 1.1f, bodyCol);

        // Правый глаз — массивный аугметический окуляр WH40k + антенна
        canvas.fillSmoothCircle(rightEyeX, rightEyeY, rightEyeR + hw * 1.8f, bodyCol);
        drawEyeSpiral(canvas, rightEyeX, rightEyeY, rightEyeR, -phaseRad, hw * 0.85f, eyeCol);
        canvas.drawWideLine(fx(13.8f), fy(5.2f), fx(15.2f), fy(3.0f), hw * 0.8f, bodyCol);
        canvas.fillSmoothCircle(fx(15.2f), fy(3.0f), hw * 0.9f, eyeCol);
    }

}