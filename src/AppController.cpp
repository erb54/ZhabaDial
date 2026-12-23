#include "AppController.h"
#include "AppConfig.h"
#include "UiTheme.h"
#include "CarIcons.h"
#include "ScreenBackgrounds.h"

using namespace AppConfig;
using namespace UiTheme;

static AppController *g_appInstance = nullptr;

static void onBleStateUpdated()
{
    if (g_appInstance)
    {
        g_appInstance->requestRedraw();
    }
}

void AppController::requestRedraw()
{
    _needRedraw = true;
}

void AppController::showToast(ToastType type, unsigned long now)
{
    _toastType = type;
    _toastUntilMs = now + 950;
    _needRedraw = true;
}

void AppController::begin()
{
    g_appInstance = this;

    M5Dial.Speaker.begin();
    M5Dial.Speaker.setVolume(45);

    M5Dial.Display.setBrightness(getTargetBrightness(false));
    _screenDimmed = false;

    _canvas.setColorDepth(16);
    _canvas.createSprite(240, 240);

    _extButtons.begin();

    _lastEncoderPos = M5Dial.Encoder.read();
    _lastUserActivityMs = millis();

    renderUi();
    delay(150);
    _bridge.begin(&_car, onBleStateUpdated);
}

void AppController::switchMode(DialMode nextMode)
{
    if (_currentMode == nextMode)
        return;

    flushEncoderBatch();
    activeScreen()->onLeave();
    _currentMode = nextMode;
    _needRedraw = true;
}

bool AppController::wakeScreen()
{
    if (!_car.bleConnected)
        return false;

    _lastUserActivityMs = millis();
    bool wasHidden = _screenDimmed || _idleClockMode;
    _idleClockMode = false;
    if (_screenDimmed)
    {
        _screenDimmed = false;
        M5Dial.Display.setBrightness(getTargetBrightness(false));
    }
    if (wasHidden)
    {
        _needRedraw = true;
        return true;
    }
    return false;
}

void AppController::flushEncoderBatch()
{
    if (_pendingEncoderSteps == 0)
        return;

    int count = abs(_pendingEncoderSteps);
    bool up = (_pendingEncoderSteps > 0);

    if (_pendingEncoderMode == MODE_MEDIA)
    {
        if (USE_JCARTOOLS_DIRECT_API)
            _bridge.sendCommand("vol_set", _car.volume);
        else
            _bridge.sendCommand(up ? "vol_up" : "vol_down", count);
    }
    else if (_pendingEncoderMode == MODE_CLIMATE)
    {
        if (USE_JCARTOOLS_DIRECT_API)
            _bridge.sendCommand("temp_set", _car.driverTemp);
        else
            _bridge.sendCommand(up ? "temp_up" : "temp_down", count);
    }

    _pendingEncoderSteps = 0;
}

void AppController::tick()
{
    unsigned long now = millis();

    handleBleConnectionState(now);

    if (_car.isNightTheme != _lastAppliedNightTheme)
    {
        _lastAppliedNightTheme = _car.isNightTheme;
        M5Dial.Display.setBrightness(getTargetBrightness(_screenDimmed));
        _needRedraw = true;
    }

    if (_car.authPromptPending)
    {
        wakeScreen();
        auto t = M5Dial.Touch.getDetail();
        if (t.wasClicked() && t.y > 120)
        {
            bool accept = (t.x >= 120);
            _bridge.confirmAuth(accept);
            if (accept)
                beepConfirm();
            else
                beepError();
            _needRedraw = true;
        }
        else if (M5Dial.BtnA.wasSingleClicked())
        {
            _bridge.confirmAuth(true);
            beepConfirm();
            _needRedraw = true;
        }

        if (now - _lastRenderMs >= UI_FRAME_INTERVAL_MS)
        {
            _lastRenderMs = now;
            renderUi();
        }
        return;
    }

    if (_car.bleConnected && _car.isSynced && !_wasSynced)
    {
        _wasSynced = true;
        _syncSuccessUntilMs = now + 950;
        _lastUserActivityMs = now;
        _needRedraw = true;
    }
    else if (!_car.bleConnected || !_car.isSynced)
    {
        _wasSynced = false;
        _syncSuccessUntilMs = 0;
    }

    if (!_car.bleConnected || !_car.isSynced)
    {
        handleOfflineState(now);
        return;
    }

    if (_syncSuccessUntilMs > 0)
    {
        if ((long)(now - _syncSuccessUntilMs) < 0)
        {
            if (now - _lastRenderMs >= UI_FRAME_INTERVAL_MS)
            {
                _lastRenderMs = now;
                renderUi();
            }
            return;
        }
        _syncSuccessUntilMs = 0;
        _lastUserActivityMs = now;
        _needRedraw = true;
    }

    if (!_screenDimmed && (now - _lastUserActivityMs > DIM_TIMEOUT_MS))
    {
        _screenDimmed = true;
        M5Dial.Display.setBrightness(getTargetBrightness(true));
    }

    if (_currentMode != MODE_MEDIA && !activeScreen()->isBusy() && !_extButtons.isTrunkHolding() && (now - _lastUserActivityMs > AUTO_RETURN_MEDIA_MS))
    {
        switchMode(MODE_MEDIA);
    }

    bool nextIdleClock = (!_extButtons.isTrunkHolding() && _toastType == TOAST_NONE && (now - _lastUserActivityMs >= IDLE_CLOCK_TIMEOUT_MS));
    if (nextIdleClock != _idleClockMode)
    {
        _idleClockMode = nextIdleClock;
        _needRedraw = true;
    }

    if (_idleClockMode)
    {
        static unsigned long lastClockTickMs = 0;
        if (now - lastClockTickMs >= 1000)
        {
            lastClockTickMs = now;
            _needRedraw = true;
        }
    }

    // Автоскрытие всплывающего бейджа команды
    if (_toastType != TOAST_NONE && (long)(now - _toastUntilMs) >= 0)
    {
        _toastType = TOAST_NONE;
        _needRedraw = true;
    }

    handleExtButtons(now);
    handleButtons(now);
    handleEncoder(now);
    handleTouch(now);

    activeScreen()->tick(_car, now, _needRedraw);

    if (_needRedraw && (now - _lastRenderMs >= UI_FRAME_INTERVAL_MS))
    {
        _lastRenderMs = now;
        renderUi();
    }
}

void AppController::handleBleConnectionState(unsigned long now)
{
    if (_car.bleConnected == _wasBleConnected)
        return;

    _wasBleConnected = _car.bleConnected;
    if (_car.bleConnected)
    {
        _bleLostSinceMs = 0;
        _lastEncoderPos = M5Dial.Encoder.read();
        wakeScreen();
    }
    else
    {
        _bleLostSinceMs = now;
        activeScreen()->onLeave();
        _pendingEncoderSteps = 0;
        _touchTracking = false;
        _swipeConsumed = false;
        _toastType = TOAST_NONE;
        _screenDimmed = true;
        M5Dial.Display.setBrightness(getTargetBrightness(false));
    }
    _needRedraw = true;
}

void AppController::handleOfflineState(unsigned long now)
{
    long newPos = M5Dial.Encoder.read();
    long diff = (newPos - _lastEncoderPos) / 4;
    if (diff != 0)
    {
        _lastEncoderPos = newPos;
    }

    // Сбрасываем буфер кликов кнопки и тача, пока пульт не синхронизирован
    M5Dial.BtnA.wasSingleClicked();
    M5Dial.BtnA.wasDoubleClicked();
    M5Dial.BtnA.wasHold();
    if (!_car.authPromptPending)
    {
        M5Dial.Touch.getDetail();
    }

    if (now - _lastRenderMs >= UI_FRAME_INTERVAL_MS)
    {
        _lastRenderMs = now;
        renderUi();
    }
}

void AppController::handleExtButtons(unsigned long now)
{
    ExtBtnEvent evt = _extButtons.tick(_car, _bridge, now, _needRedraw);
    if (_extButtons.isTrunkHolding())
    {
        if (!_idleClockMode)
            wakeScreen();
        if (_toastType != TOAST_NONE)
        {
            _toastType = TOAST_NONE;
        }
    }

    if (evt == EXT_EVT_NONE)
        return;

    if (!_idleClockMode)
        wakeScreen();
    flushEncoderBatch();

    if (evt == EXT_EVT_DRV_SEAT)
        showToast(TOAST_DRV_SEAT, now);
    else if (evt == EXT_EVT_PASS_SEAT)
        showToast(TOAST_PASS_SEAT, now);
    else if (evt == EXT_EVT_LOCK_OPEN)
        showToast(TOAST_LOCK_OPEN, now);
    else if (evt == EXT_EVT_LOCK_CLOSED)
        showToast(TOAST_LOCK_CLOSED, now);
    else if (evt == EXT_EVT_TRUNK_OPEN)
        showToast(TOAST_TRUNK_OPEN, now);
    else if (evt == EXT_EVT_TRUNK_CLOSED)
        showToast(TOAST_TRUNK_CLOSED, now);
}

void AppController::handleButtons(unsigned long now)
{
    if (M5Dial.BtnA.wasDoubleClicked())
    {
        wakeScreen();
        flushEncoderBatch();
        _car.isPlaying = !_car.isPlaying;
        _bridge.sendCommand("media_toggle", 1);
        showToast((_car.isPlaying) ? TOAST_PLAY : TOAST_PAUSE, now);
        beepConfirm();
    }
    else if (M5Dial.BtnA.wasSingleClicked())
    {
        bool wasClock = _idleClockMode;
        wakeScreen();
        _toastType = TOAST_NONE;
        if (!wasClock)
        {
            DialMode next = (DialMode)(((int)_currentMode + 1) % SCREEN_COUNT);
            switchMode(next);
            beepMode((int)next);
        }
        else
        {
            beepConfirm();
        }
    }
}

void AppController::handleEncoder(unsigned long now)
{
    long newPos = M5Dial.Encoder.read();
    long rawDiff = newPos - _lastEncoderPos;

    bool isFirstTurn = _screenDimmed || (now - _lastEncoderStepMs > 350);
    long stepDiv = isFirstTurn ? 3 : 4;
    long diff = rawDiff / stepDiv;

    if (diff != 0)
    {
        wakeScreen();

        if (isFirstTurn)
        {
            _lastEncoderPos = newPos;
        }
        else
        {
            _lastEncoderPos += diff * 4;
        }

        if (_toastType != TOAST_NONE)
        {
            _toastType = TOAST_NONE;
            _needRedraw = true;
        }

        unsigned long dt = now - _lastEncoderStepMs;
        _lastEncoderStepMs = now;

        int accel = 1;
        if (!isFirstTurn)
        {
            if (_currentMode == MODE_MEDIA && dt < 30)
            {
                accel = 2;
            }
            else if (_currentMode == MODE_CLIMATE && dt < 30)
            {
                accel = 2;
            }
        }

        int scaledDiff = (int)diff * accel;
        int actualSteps = activeScreen()->onEncoder(_car, scaledDiff, now, _needRedraw);
        if (actualSteps != 0)
        {
            if (_pendingEncoderSteps != 0 && _pendingEncoderMode != _currentMode)
            {
                flushEncoderBatch();
            }
            if (_pendingEncoderSteps == 0)
            {
                _encoderBatchStartMs = now;
                _pendingEncoderMode = _currentMode;
            }
            _pendingEncoderSteps += actualSteps;

            // Первый щелчок после паузы или пробуждения отправляем в машину мгновенно
            if (isFirstTurn)
            {
                flushEncoderBatch();
            }
        }
    }

    if (_pendingEncoderSteps != 0 && (now - _encoderBatchStartMs >= ENCODER_BATCH_MS))
    {
        flushEncoderBatch();
    }
}

void AppController::handleTouch(unsigned long now)
{
    auto t = M5Dial.Touch.getDetail();

    if (t.wasPressed())
    {
        if (_toastType != TOAST_NONE)
        {
            _toastType = TOAST_NONE;
            _needRedraw = true;
        }

        if (_idleClockMode)
        {
            _idleClockMode = false;
            if (_currentMode != MODE_MEDIA)
            {
                activeScreen()->onLeave();
                _currentMode = MODE_MEDIA;
            }
            _needRedraw = true;
        }

        wakeScreen();

        _touchTracking = true;
        _swipeConsumed = false;
        _touchStartX = t.x;
        _touchStartY = t.y;
        _touchStartMs = now;
    }

    if (_touchTracking && t.isPressed() && !_swipeConsumed)
    {
        int dx = t.x - _touchStartX;
        int dy = t.y - _touchStartY;
        unsigned long dt = now - _touchStartMs;

        if (dt <= 650 && abs(dx) >= 50 && abs(dx) > (int)(abs(dy) * 1.3f))
        {
            _swipeConsumed = true;
            activeScreen()->onLeave();
            int dir = (dx < 0) ? 1 : -1;
            int nextIdx = ((int)_currentMode + dir + SCREEN_COUNT) % SCREEN_COUNT;
            switchMode((DialMode)nextIdx);
            beepMode(nextIdx);
            return;
        }
    }

    if (_swipeConsumed)
    {
        if (!t.isPressed())
        {
            _touchTracking = false;
            _swipeConsumed = false;
        }
        return;
    }

    activeScreen()->onTouch(_car, _bridge, t.isPressed(), t.wasPressed(), t.x, t.y, now, _needRedraw);
    if (t.wasClicked())
    {
        activeScreen()->onClick(_car, _bridge, t.x, t.y, _needRedraw);
    }
    else if (t.wasHold())
    {
        activeScreen()->onHold(_car, _bridge, now, _needRedraw);
    }
    if (!t.isPressed())
    {
        _touchTracking = false;
    }
}
void AppController::drawHeader()
{
    const char *hdr = activeScreen()->title();
    if (hdr)
    {
        _canvas.setTextFont(2);
        _canvas.setTextDatum(MC_DATUM);
        _canvas.setTextSize(1);
        _canvas.setTextColor(_car.bleConnected ? COL_MUTED : COL_CARD, COL_BG);
        _canvas.drawString(hdr, 120, 32);
    }
}
void AppController::drawToastOverlay()
{
    if (_toastType == TOAST_NONE || !_car.bleConnected)
        return;

    _canvas.fillSprite(COL_BG);

    if (_toastType == TOAST_PLAY)
    {
        CarIcons::drawPlay(_canvas, 126, 120, 136, COL_TEXT);
    }
    else if (_toastType == TOAST_PAUSE)
    {
        CarIcons::drawPause(_canvas, 120, 120, 136, COL_TEXT);
    }
    else if (_toastType == TOAST_MUTE)
    {
        CarIcons::drawMute(_canvas, 120, 120, 136, COL_TEXT);
    }
    else if (_toastType == TOAST_UNMUTE)
    {
        CarIcons::drawPlayPause(_canvas, 120, 120, 136, COL_TEXT);
    }
    else if (_toastType == TOAST_LOCK_OPEN)
    {
        CarIcons::drawLockOpen(_canvas, 120, 120, 136, COL_TEXT);
    }
    else if (_toastType == TOAST_LOCK_CLOSED)
    {
        CarIcons::drawLockClosed(_canvas, 120, 120, 136, COL_TEXT);
    }
    else if (_toastType == TOAST_TRUNK_OPEN)
    {
        CarIcons::drawTrunkOpen(_canvas, 120, 120, 144, COL_TEXT);
    }
    else if (_toastType == TOAST_TRUNK_CLOSED)
    {
        CarIcons::drawTrunkClosed(_canvas, 120, 120, 144, COL_TEXT);
    }
    else if (_toastType == TOAST_DRV_SEAT || _toastType == TOAST_PASS_SEAT)
    {
        bool isRight = (_toastType == TOAST_PASS_SEAT);
        bool isVentMode = (_car.outTemp >= 18);
        int level = isRight
                        ? (isVentMode ? _car.passengerSeatVent : _car.passengerSeatHeat)
                        : (isVentMode ? _car.driverSeatVent : _car.driverSeatHeat);
        CarIcons::drawSeatClimate(_canvas, 120, 120, 132, level, isRight, COL_TEXT, COL_MUTED, isVentMode);
    }
}

void AppController::drawAuthOverlay()
{
    drawHmiRing(_canvas, 360, true, COL_AMBER_BG, COL_AMBER);
    // Верхний сектор: название автомобиля
    drawHmiParallelSector(_canvas, 0, 92, 0, 3, COL_CARD, COL_BORDER);
    _canvas.setTextDatum(MC_DATUM);
    _canvas.setTextFont(2);
    _canvas.setTextColor(COL_AMBER);
    _canvas.drawString("CONNECT CAR?", 120, 62);
    _canvas.setTextFont(4);
    _canvas.setTextColor(COL_TEXT);
    _canvas.drawString(_car.pendingCarName, 120, 88);
    // Нижний левый сектор: NO
    drawHmiParallelSector(_canvas, 3, 92, 0, 3, COL_RED_BG, COL_RED);
    _canvas.setTextColor(COL_RED);
    _canvas.drawString("NO", 82, 156);
    // Нижний правый сектор: YES
    drawHmiParallelSector(_canvas, 4, 92, 0, 3, COL_GREEN_BG, COL_GREEN);
    _canvas.setTextColor(COL_GREEN);
    _canvas.drawString("YES", 158, 156);
}

void AppController::drawPageDots()
{
    if (!_car.bleConnected || !_car.isSynced)
        return;

    const float dotR = 104.0f;
    const float angles[SCREEN_COUNT] = {95.0f, 85.0f};
    for (int i = 0; i < SCREEN_COUNT; i++)
    {
        float rad = angles[i] * 0.01745329f;
        float x = 120.0f + cosf(rad) * dotR;
        float y = 120.0f + sinf(rad) * dotR;
        bool active = (i == (int)_currentMode);
        _canvas.fillSmoothCircle(x, y, active ? 3.0f : 1.8f, active ? COL_TEXT : COL_BORDER);
    }
}

void AppController::drawHypnoToadOverlay()
{
    _canvas.fillSprite(COL_BG);

    uint16_t eyeCol = M5Dial.Display.color565(235, 45, 45); // Красный: ожидание BLE
    float radPerSec = 4.5f;

    if (_car.bleConnected && !_car.isSynced)
    {
        eyeCol = M5Dial.Display.color565(45, 145, 255); // Синий: синхронизация
        radPerSec = 6.6f;
    }
    else if (_car.bleConnected && _car.isSynced)
    {
        eyeCol = M5Dial.Display.color565(45, 230, 95); // Зелёный: успешно!
        radPerSec = 9.5f;
    }

    static float s_phaseRad = 0.0f;
    static unsigned long s_lastMs = 0;
    unsigned long now = millis();
    if (s_lastMs != 0)
    {
        unsigned long dt = now - s_lastMs;
        if (dt > 0 && dt < 500)
        {
            s_phaseRad += ((float)dt / 1000.0f) * radPerSec;
            if (s_phaseRad >= 62.831853f) // сброс раз в 10 полных оборотов (кратно 2*PI)
            {
                s_phaseRad -= 62.831853f;
            }
        }
    }
    s_lastMs = now;

    CarIcons::drawHypnoToad(_canvas, 120, 122, 184, COL_TEXT, eyeCol, s_phaseRad);
}

void AppController::drawIdleClockOverlay()
{
    _canvas.fillSprite(COL_BG);

    int curH = -1;
    int curM = -1;
    if (_car.timeHour >= 0 && _car.timeMin >= 0)
    {
        unsigned long elapsedMin = (millis() - _car.timeSyncedAtMs) / 60000UL;
        unsigned long totalMin = (unsigned long)_car.timeHour * 60UL + (unsigned long)_car.timeMin + elapsedMin;
        curH = (int)((totalMin / 60UL) % 24UL);
        curM = (int)(totalMin % 60UL);
    }

    char hBuf[4] = "--";
    char mBuf[4] = "--";
    if (curH >= 0 && curM >= 0)
    {
        snprintf(hBuf, sizeof(hBuf), "%02d", curH);
        snprintf(mBuf, sizeof(mBuf), "%02d", curM);
    }

    // 1. Время в верхней половине (чуть выше, чтобы освободить место внизу под иконки)
    const int timeY = 80;
    _canvas.setTextFont(7);
    _canvas.setTextSize(1.0f);
    _canvas.setTextColor(COL_TEXT);

    _canvas.setTextDatum(MR_DATUM);
    _canvas.drawString(hBuf, 111, timeY);

    _canvas.setTextDatum(ML_DATUM);
    _canvas.drawString(mBuf, 129, timeY);

    _canvas.fillSmoothCircle(120, timeY - 10, 3.0f, COL_TEXT);
    _canvas.fillSmoothCircle(120, timeY + 10, 3.0f, COL_TEXT);

    // 2. Разделительная линия
    _canvas.drawFastHLine(68, 116, 104, COL_BORDER);

    // 3. Внешняя температура по центру
    const int tempY = 154;
    char outDigits[4];
    int absTemp = constrain(abs(_car.outTemp), 0, 99);
    snprintf(outDigits, sizeof(outDigits), "%02d", absTemp);

    _canvas.setTextDatum(MC_DATUM);
    _canvas.setTextSize(1.0f);
    _canvas.setTextColor(COL_MUTED);
    _canvas.drawString(outDigits, 120, tempY);

    int digitsW = _canvas.textWidth(outDigits);
    if (_car.outTemp < 0)
    {
        int minusX2 = 120 - digitsW / 2 - 7;
        int minusX1 = minusX2 - 12;
        _canvas.drawWideLine((float)minusX1, (float)tempY, (float)minusX2, (float)tempY, 2.2f, COL_MUTED);
    }

    int degX = 120 + digitsW / 2 + 9;
    int degY = tempY - 17;
    _canvas.fillSmoothCircle(degX, degY, 4.5f, COL_MUTED);
    _canvas.fillSmoothCircle(degX, degY, 2.0f, COL_BG);

    // 4. Нижняя полоска активных мини-иконок (автоматическое центрирование по x = 120)
    enum MiniBadgeType
    {
        BADGE_LOCK_OPEN,
        BADGE_MUTE,
        BADGE_CLIMATE,
        BADGE_DRV_SEAT,
        BADGE_PASS_SEAT
    };

    MiniBadgeType badges[5];
    int badgeCount = 0;

    if (_car.centralLockOpen)
        badges[badgeCount++] = BADGE_LOCK_OPEN;
    if (_car.muted)
        badges[badgeCount++] = BADGE_MUTE;
    if (_car.climateOn)
        badges[badgeCount++] = BADGE_CLIMATE;
    if (_car.driverSeatHeat > 0 || _car.driverSeatVent > 0)
        badges[badgeCount++] = BADGE_DRV_SEAT;
    if (_car.passengerSeatHeat > 0 || _car.passengerSeatVent > 0)
        badges[badgeCount++] = BADGE_PASS_SEAT;

    if (badgeCount > 0)
    {
        const int iconSize = 22;
        const int stepX = 28;
        const int badgeY = 202;
        int startX = 120 - ((badgeCount - 1) * stepX) / 2;

        for (int i = 0; i < badgeCount; i++)
        {
            int bx = startX + i * stepX;
            switch (badges[i])
            {
            case BADGE_LOCK_OPEN:
                CarIcons::drawLockOpen(_canvas, bx, badgeY, iconSize, COL_AMBER);
                break;
            case BADGE_MUTE:
                CarIcons::drawMute(_canvas, bx, badgeY, iconSize, COL_RED);
                break;
            case BADGE_CLIMATE:
                CarIcons::drawThermometer(_canvas, bx, badgeY, iconSize, COL_TEXT);
                break;
            case BADGE_DRV_SEAT:
            {
                bool isVent = (_car.driverSeatVent > 0 && _car.driverSeatHeat == 0);
                int lvl = isVent ? _car.driverSeatVent : _car.driverSeatHeat;
                uint16_t col = isVent ? M5Dial.Display.color565(56, 189, 248) : COL_AMBER;
                CarIcons::drawSeatClimate(_canvas, bx, badgeY, iconSize, lvl, false, col, COL_BORDER, isVent);
                break;
            }
            case BADGE_PASS_SEAT:
            {
                bool isVent = (_car.passengerSeatVent > 0 && _car.passengerSeatHeat == 0);
                int lvl = isVent ? _car.passengerSeatVent : _car.passengerSeatHeat;
                uint16_t col = isVent ? M5Dial.Display.color565(56, 189, 248) : COL_AMBER;
                CarIcons::drawSeatClimate(_canvas, bx, badgeY, iconSize, lvl, true, col, COL_BORDER, isVent);
                break;
            }
            }
        }
    }

    _canvas.setTextSize(1.0f);
}

void AppController::renderUi()
{
    if (_car.bleConnected && _car.authPromptPending)
    {
        _canvas.fillSprite(COL_BG);
        drawAuthOverlay();
    }
    else if (!_car.bleConnected || !_car.isSynced || (_syncSuccessUntilMs > 0 && (long)(millis() - _syncSuccessUntilMs) < 0))
    {
        drawHypnoToadOverlay();
    }
    else if (_car.bleConnected && _toastType != TOAST_NONE)
    {
        drawToastOverlay();
    }
    else if (_car.bleConnected && _car.isSynced && _extButtons.isTrunkHolding())
    {
        _canvas.fillSprite(COL_BG);
        if (_car.trunkOpen)
            CarIcons::drawTrunkOpen(_canvas, 120, 120, 132, COL_TEXT);
        else
            CarIcons::drawTrunkClosed(_canvas, 120, 120, 132, COL_TEXT);

        int holdDeg = (int)lroundf(_extButtons.getTrunkHoldProgress(millis()) * 360.0f);
        drawHmiRing(_canvas, holdDeg, true, COL_BG, COL_TEXT);
    }
    else if (_car.bleConnected && _car.isSynced && _idleClockMode)
    {
        drawIdleClockOverlay();
    }
    else
    {
        ScreenBackgrounds::draw(_canvas, (int)_currentMode);
        drawHeader();
        activeScreen()->draw(_canvas, _car);
        drawPageDots();
    }
    _canvas.pushSprite(0, 0);
    _needRedraw = false;
}

uint8_t AppController::getTargetBrightness(bool dimmed) const
{
    if (_car.isNightTheme)
    {
        return dimmed ? BRIGHT_NIGHT_DIM : BRIGHT_NIGHT_ACTIVE;
    }
    return dimmed ? BRIGHT_DAY_DIM : BRIGHT_DAY_ACTIVE;
}