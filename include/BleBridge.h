#pragma once
#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <Preferences.h>
#include "AppConfig.h"
#include "CarModel.h"
#include "CarProtocol.h"

class BleBridge
{
public:
    void begin(CarModel *model, void (*onUpdated)());
    void loop();
    bool sendCommand(const char *cmd, int value = 1);
    bool enqueueDirectApi(const char *fn, const char *rawArgsJson = "[]");
    void confirmAuth(bool accept);
    void clearSavedCar();

private:
    static constexpr int TX_QUEUE_SIZE = AppConfig::TX_QUEUE_SIZE;
    static constexpr size_t ISR_BUF_SIZE = AppConfig::ISR_BUF_SIZE;

    struct TxItem
    {
        bool isDirectApi = false;
        char cmd[32] = {0};
        char args[96] = {0};
        int value = 0;
    };

    CarModel *_model = nullptr;
    void (*_onUpdated)() = nullptr;
    CarProtocol _protocol;
    Preferences _prefs;
    char _savedCarId[64] = {0};

    BLEServer *_server = nullptr;
    BLEService *_service = nullptr;
    BLECharacteristic *_char = nullptr;

    portMUX_TYPE _rxMux = portMUX_INITIALIZER_UNLOCKED;
    char _isrRxBuf[ISR_BUF_SIZE];
    volatile size_t _isrRxLen = 0;

    TxItem _txQueue[TX_QUEUE_SIZE];
    int _txHead = 0;
    int _txTail = 0;
    int _txCount = 0;
    unsigned long _lastTxSentMs = 0;

    volatile bool _clientConnected = false;
    volatile bool _clientDisconnected = false;
    volatile bool _needRestartAdv = false;

    int _initialSyncAttempts = 0;
    unsigned long _connectedAtMs = 0;
    unsigned long _authPromptStartedMs = 0;
    unsigned long _lastSyncReqMs = 0;
    unsigned long _lastActivityMs = 0;
    uint32_t _seq = 1;

    // Таймеры прямого режима JCarTools API
    unsigned long _lastBgPollMs = 0;
    unsigned long _volVerifyAtMs = 0;
    unsigned long _tempVerifyAtMs = 0;
    unsigned long _bodyVerifyAtMs = 0;
    unsigned long _playRetryAtMs = 0;

    void startAdvertising();
    void drainTxQueue();
    void enqueueInitialDirectSync();
    void tickDirectApiTimers(unsigned long now);
    void handleAuthPacket(const char *carId, const char *carName);
    void sendRawJson(const char *jsonLine);

    friend void onProtocolAuthReceived(const char *carId, const char *carName);
    friend class DialServerCallbacks;
    friend class DialCharCallbacks;
};
