#pragma once
#include <M5Dial.h>
#include "CarModel.h"
#include "BleBridge.h"
#include "DualButtons.h"
#include "IScreen.h"
#include "MediaScreen.h"
#include "ClimateScreen.h"

class AppController
{
public:
    void begin();
    void tick();
    void requestRedraw();

private:
    static constexpr int SCREEN_COUNT = 2;

    enum ToastType
    {
        TOAST_NONE = 0,
        TOAST_PLAY,
        TOAST_PAUSE,
        TOAST_MUTE,
        TOAST_UNMUTE,
        TOAST_LOCK_OPEN,
        TOAST_LOCK_CLOSED,
        TOAST_DRV_SEAT,
        TOAST_PASS_SEAT,
        TOAST_TRUNK_OPEN,
        TOAST_TRUNK_CLOSED
    };

    CarModel _car;
    BleBridge _bridge;
    DualButtons _extButtons;
    M5Canvas _canvas{&M5Dial.Display};

    MediaScreen _mediaScreen;
    ClimateScreen _climateScreen;
    IScreen *_screens[SCREEN_COUNT] = {&_mediaScreen, &_climateScreen};

    DialMode _currentMode = MODE_MEDIA;
    bool _needRedraw = true;
    long _lastEncoderPos = 0;
    bool _wasBleConnected = false;
    bool _wasSynced = false;
    unsigned long _syncSuccessUntilMs = 0;

    bool _lastAppliedNightTheme = true;
    uint8_t getTargetBrightness(bool dimmed) const;

    // Накопитель шагов энкодера
    int _pendingEncoderSteps = 0;
    DialMode _pendingEncoderMode = MODE_MEDIA;
    unsigned long _encoderBatchStartMs = 0;
    unsigned long _lastEncoderStepMs = 0;

    // Распознавание свайпов по экрану
    bool _touchTracking = false;
    bool _swipeConsumed = false;
    int _touchStartX = 0;
    int _touchStartY = 0;
    unsigned long _touchStartMs = 0;

    // Всплывающий индикатор глобальной команды
    ToastType _toastType = TOAST_NONE;
    unsigned long _toastUntilMs = 0;

    // Энергосбережение и автовозврат
    unsigned long _lastUserActivityMs = 0;
    unsigned long _bleLostSinceMs = 0;
    unsigned long _lastRenderMs = 0;
    bool _screenDimmed = false;
    bool _idleClockMode = false;

    IScreen *activeScreen() const { return _screens[(int)_currentMode]; }
    void showToast(ToastType type, unsigned long now);
    void switchMode(DialMode nextMode);
    bool wakeScreen();
    void flushEncoderBatch();
    void handleBleConnectionState(unsigned long now);
    void handleOfflineState(unsigned long now);
    void handleExtButtons(unsigned long now);
    void handleButtons(unsigned long now);
    void handleEncoder(unsigned long now);
    void handleTouch(unsigned long now);
    void drawHeader();
    void drawToastOverlay();
    void drawAuthOverlay();
    void drawPageDots();
    void drawHypnoToadOverlay();
    void drawIdleClockOverlay();
    void renderUi();
};
