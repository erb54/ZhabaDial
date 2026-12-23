#include "MediaScreen.h"
#include "AppConfig.h"
#include "UiTheme.h"
#include "CarIcons.h"

using namespace AppConfig;
using namespace UiTheme;

static constexpr int HW_VOL_MAX = 32;

static inline int percentToHwStep(int pct)
{
    int clamped = constrain(pct, 0, 100);
    return (int)lroundf((clamped * (float)HW_VOL_MAX) / 100.0f);
}

static inline int hwStepToPercent(int step)
{
    int clamped = constrain(step, 0, HW_VOL_MAX);
    return (int)lroundf((clamped * 100.0f) / (float)HW_VOL_MAX);
}

int MediaScreen::hitTestQuad(int x, int y) const
{
    long dx = (long)x - 120;
    long dy = (long)y - 120;
    if ((dx * dx + dy * dy) > (118L * 118L))
        return -1;

    if (y < 115)
        return 0;

    if (y > 125)
    {
        if (x < 114)
            return 3;
        if (x > 126)
            return 4;
    }

    return -1;
}

void MediaScreen::tick(const CarModel &car, unsigned long now, bool &needRedraw)
{
    (void)car;

    if (_pressedQuad >= 0 && _touchStartQuad == -1 && (long)(now - _pressUntilMs) >= 0)
    {
        _pressedQuad = -1;
        needRedraw = true;
    }

    if (_hudUntilMs > 0 && (long)(now - _hudUntilMs) >= 0)
    {
        _hudUntilMs = 0;
        needRedraw = true;
    }
}

void MediaScreen::draw(M5Canvas &canvas, const CarModel &car)
{
    int deg = 0;
    if (car.bleConnected && !car.muted)
    {
        int clampedVol = constrain(car.volume, VOLUME_MIN, VOLUME_MAX);
        deg = map(clampedVol, VOLUME_MIN, VOLUME_MAX, 0, 360);
    }

    uint16_t ringCol = car.muted ? COL_RED : COL_GREEN;
    uint16_t ringBg = car.muted ? COL_RED_BG : COL_GREEN_BG;
    drawHmiRing(canvas, deg, car.bleConnected, ringBg, ringCol);

    bool volBoost = car.bleConnected && (_hudUntilMs > 0);

    if (volBoost)
    {
        CarIcons::drawSpeaker(canvas, 120, 120, 188, COL_BORDER);

        int volStep = car.muted ? 0 : percentToHwStep(car.volume);
        char volBuf[4];
        snprintf(volBuf, sizeof(volBuf), "%02d", volStep);

        canvas.setTextDatum(MC_DATUM);
        canvas.setTextFont(7);
        canvas.setTextSize(1.65f);
        canvas.setTextColor(car.muted ? COL_RED : COL_TEXT);
        canvas.drawString(volBuf, 120, 122);
        canvas.setTextSize(1.0f);

        return;
    }

    const int rOut = 100;
    const int rIn = 0;
    const int halfGap = 3;

    bool hitTop = car.bleConnected && (_pressedQuad == 0);
    bool hitLeft = car.bleConnected && (_pressedQuad == 3);
    bool hitRight = car.bleConnected && (_pressedQuad == 4);

    int topOffsetY = hitTop ? 2 : 0;
    if (!car.bleConnected)
    {
        drawHmiParallelSector(canvas, 0, rOut, rIn, halfGap, COL_BTN, COL_TEXT, (uint16_t)0, (uint16_t)0, hitTop);
        CarIcons::drawPlay(canvas, 124, 70, 52, COL_TEXT);
    }
    else if (!car.isSynced)
    {
        drawHmiParallelSector(canvas, 0, rOut, rIn, halfGap, COL_BTN, COL_TEXT, (uint16_t)0, (uint16_t)0, hitTop);
        canvas.setTextFont(2);
        canvas.setTextColor(COL_TEXT);
        canvas.drawString("SYNC...", 120, 70 + topOffsetY);
    }
    else if (car.muted)
    {
        drawHmiParallelSector(canvas, 0, rOut, rIn, halfGap, COL_RED_BG, COL_TEXT, (uint16_t)0, (uint16_t)0, hitTop);
        CarIcons::drawMute(canvas, 120, 70 + topOffsetY, 52, COL_TEXT);
    }
    else
    {
        drawHmiParallelSector(canvas, 0, rOut, rIn, halfGap, COL_BTN, COL_TEXT, (uint16_t)0, (uint16_t)0, hitTop);
        if (car.isPlaying)
        {
            CarIcons::drawPause(canvas, 120, 70 + topOffsetY, 52, COL_TEXT);
        }
        else
        {
            CarIcons::drawPlay(canvas, 124, 70 + topOffsetY, 52, COL_TEXT);
        }
    }

    drawHmiParallelSector(canvas, 3, rOut, rIn, halfGap, COL_BTN, COL_TEXT, (uint16_t)0, (uint16_t)0, hitLeft);
    CarIcons::drawPrev(canvas, hitLeft ? 80 : 78, hitLeft ? 158 : 160, 40, COL_TEXT);

    drawHmiParallelSector(canvas, 4, rOut, rIn, halfGap, COL_BTN, COL_TEXT, (uint16_t)0, (uint16_t)0, hitRight);
    CarIcons::drawNext(canvas, hitRight ? 160 : 162, hitRight ? 158 : 160, 40, COL_TEXT);
}

int MediaScreen::onEncoder(CarModel &car, int diff, unsigned long now, bool &needRedraw)
{
    if (diff == 0)
        return 0;

    int oldVol = car.volume;
    int currentStep = percentToHwStep(oldVol);
    int nextStep = constrain(currentStep + diff, 0, HW_VOL_MAX);
    int actualSteps = nextStep - currentStep;

    _hudUntilMs = now + 900;
    needRedraw = true;

    if (actualSteps != 0 || car.muted)
    {
        car.volume = hwStepToPercent(nextStep);
        car.muted = false;
        car.lockVolumeUntil = now + ECHO_LOCK_MS;
        beepClick();
    }

    if ((nextStep == HW_VOL_MAX && diff > 0) || (nextStep == 0 && diff < 0))
    {
        car.lockVolumeUntil = now + ECHO_LOCK_MS;
        beepClick();
        return diff;
    }

    return actualSteps;
}

void MediaScreen::triggerQuadAction(int quad, CarModel &car, BleBridge &bridge, bool &needRedraw)
{
    if (!car.bleConnected || quad < 0)
        return;

    if (quad == 3)
    {
        bridge.sendCommand("media_prev", 1);
    }
    else if (quad == 4)
    {
        bridge.sendCommand("media_next", 1);
    }
    else if (quad == 0)
    {
        car.isPlaying = !car.isPlaying;
        bridge.sendCommand("media_toggle", 1);
    }
    beepConfirm();
    needRedraw = true;
}

void MediaScreen::onTouch(CarModel &car, BleBridge &bridge, bool isPressed, bool wasPressed, int x, int y, unsigned long now, bool &needRedraw)
{
    if (isPressed && wasPressed)
    {
        _touchStartX = x;
        _touchStartY = y;
        _touchStartQuad = hitTestQuad(x, y);
        _pressedQuad = _touchStartQuad;
        _holdHandled = false;
        if (_pressedQuad >= 0)
        {
            needRedraw = true;
        }
        return;
    }

    if (isPressed && _touchStartQuad != -1)
    {
        if (abs(x - _touchStartX) > 24 || abs(y - _touchStartY) > 24)
        {
            _touchStartQuad = -1;
            _pressedQuad = -1;
            needRedraw = true;
        }
        return;
    }

    if (!isPressed && _touchStartQuad != -1)
    {
        int releasedQuad = _touchStartQuad;
        _touchStartQuad = -1;
        _pressUntilMs = now + 110;

        if (!_holdHandled)
        {
            triggerQuadAction(releasedQuad, car, bridge, needRedraw);
        }
        _holdHandled = false;
        needRedraw = true;
    }
}

void MediaScreen::onClick(CarModel &car, BleBridge &bridge, int x, int y, bool &needRedraw)
{
    (void)car;
    (void)bridge;
    (void)x;
    (void)y;
    (void)needRedraw;
}

void MediaScreen::onHold(CarModel &car, BleBridge &bridge, unsigned long now, bool &needRedraw)
{
    auto t = M5Dial.Touch.getDetail();
    if (hitTestQuad(t.x, t.y) == 0 && car.bleConnected)
    {
        _holdHandled = true;
        _touchStartQuad = -1;
        _pressedQuad = 0;
        _pressUntilMs = now + 130;

        car.muted = !car.muted;
        car.lockVolumeUntil = now + ECHO_LOCK_MS;
        bridge.sendCommand("mute_toggle", 1);
        beepConfirm();
        needRedraw = true;
    }
}
