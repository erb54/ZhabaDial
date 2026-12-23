#include "BleBridge.h"
#include "AppConfig.h"

using namespace AppConfig;

static BleBridge *g_bridgeInstance = nullptr;
static unsigned long s_lastRunMusicAppMs = 0;

void onProtocolAuthReceived(const char *carId, const char *carName)
{
    if (g_bridgeInstance)
    {
        g_bridgeInstance->handleAuthPacket(carId, carName);
    }
}

class DialServerCallbacks : public BLEServerCallbacks
{
    void onConnect(BLEServer *pServer) override
    {
        (void)pServer;
        if (!g_bridgeInstance)
            return;
        BLEDevice::stopAdvertising();
        g_bridgeInstance->_clientConnected = true;
        g_bridgeInstance->_clientDisconnected = false;
    }

    void onDisconnect(BLEServer *pServer) override
    {
        (void)pServer;
        if (!g_bridgeInstance)
            return;
        g_bridgeInstance->_clientDisconnected = true;
        g_bridgeInstance->_needRestartAdv = true;
    }
};

class DialCharCallbacks : public BLECharacteristicCallbacks
{
    void onWrite(BLECharacteristic *pCharacteristic) override
    {
        if (!g_bridgeInstance)
            return;

        String rxVal = pCharacteristic->getValue();
        size_t len = rxVal.length();
        if (len == 0)
            return;

        portENTER_CRITICAL(&g_bridgeInstance->_rxMux);
        size_t space = BleBridge::ISR_BUF_SIZE - g_bridgeInstance->_isrRxLen;
        size_t toCopy = (len < space) ? len : space;
        if (toCopy > 0)
        {
            memcpy(g_bridgeInstance->_isrRxBuf + g_bridgeInstance->_isrRxLen, rxVal.c_str(), toCopy);
            g_bridgeInstance->_isrRxLen += toCopy;
        }
        portEXIT_CRITICAL(&g_bridgeInstance->_rxMux);
    }
};

static DialServerCallbacks g_serverCallbacks;
static DialCharCallbacks g_charCallbacks;

static void bleWorkerTask(void *param)
{
    BleBridge *bridge = static_cast<BleBridge *>(param);
    for (;;)
    {
        bridge->loop();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void BleBridge::begin(CarModel *model, void (*onUpdated)())
{
    _model = model;
    _onUpdated = onUpdated;
    g_bridgeInstance = this;

    _prefs.begin("car_bridge", false);
    String saved = _prefs.getString("car_id", "");
    strncpy(_savedCarId, saved.c_str(), sizeof(_savedCarId) - 1);
    _savedCarId[sizeof(_savedCarId) - 1] = '\0';

    _protocol.begin(model, onUpdated, onProtocolAuthReceived);

    BLEDevice::init(DEVICE_NAME);
    BLEDevice::setMTU(BLE_MTU_SIZE);
    BLEDevice::setPower(ESP_PWR_LVL_P9);

    _server = BLEDevice::createServer();
    _server->setCallbacks(&g_serverCallbacks);

    _service = _server->createService(SERVICE_UUID);
    _char = _service->createCharacteristic(
        CHAR_UUID,
        BLECharacteristic::PROPERTY_WRITE |
            BLECharacteristic::PROPERTY_WRITE_NR |
            BLECharacteristic::PROPERTY_NOTIFY);
    _char->setCallbacks(&g_charCallbacks);

    _service->start();
    startAdvertising();

    xTaskCreatePinnedToCore(bleWorkerTask, "ble_worker", 6144, this, 1, nullptr, 0);
}

void BleBridge::startAdvertising()
{
    BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(SERVICE_UUID);
    pAdvertising->setScanResponse(true);
    pAdvertising->setMinPreferred(0x06);
    pAdvertising->setMaxPreferred(0x12);
    BLEDevice::startAdvertising();
}

void BleBridge::sendRawJson(const char *jsonLine)
{
    if (!_char || !jsonLine)
        return;
    _char->setValue((uint8_t *)jsonLine, strlen(jsonLine));
    _char->notify();
}

void BleBridge::enqueueInitialDirectSync()
{
    enqueueDirectApi("onJsReady", "[]");
    enqueueDirectApi("getvol", "[]");
    enqueueDirectApi("getMusicQueue", "[]");
    enqueueDirectApi("getCarData", "[\"all\"]");
    enqueueDirectApi("carCommand", "[{\"cmd\":\"climate_get_state\"}]");
    enqueueDirectApi("carCommand", "[{\"cmd\":\"get_trunk_state\"}]");
    enqueueDirectApi("carCommand", "[{\"cmd\":\"get_central_lock_state\"}]");
    _lastBgPollMs = millis();
}

void BleBridge::handleAuthPacket(const char *carId, const char *carName)
{
    if (!_model || !_model->bleConnected)
        return;

    if (strlen(_savedCarId) > 0 && strcmp(_savedCarId, carId) == 0)
    {
        _model->isAuthorized = true;
        _model->authPromptPending = false;
        _initialSyncAttempts = 1;
        _connectedAtMs = millis();
        _lastSyncReqMs = _connectedAtMs;
        sendRawJson("{\"auth\":\"ok\"}\n");
        if (USE_JCARTOOLS_DIRECT_API)
        {
            enqueueInitialDirectSync();
        }
        else
        {
            sendCommand("sync_state", 1);
        }
        if (_onUpdated)
            _onUpdated();
        return;
    }

    strncpy(_model->pendingCarId, carId, sizeof(_model->pendingCarId) - 1);
    _model->pendingCarId[sizeof(_model->pendingCarId) - 1] = '\0';
    strncpy(_model->pendingCarName, carName, sizeof(_model->pendingCarName) - 1);
    _model->pendingCarName[sizeof(_model->pendingCarName) - 1] = '\0';

    _model->isAuthorized = false;
    _model->authPromptPending = true;
    _authPromptStartedMs = millis();

    if (_onUpdated)
        _onUpdated();
}

void BleBridge::confirmAuth(bool accept)
{
    if (!_model || !_model->bleConnected)
        return;

    _model->authPromptPending = false;
    if (accept)
    {
        strncpy(_savedCarId, _model->pendingCarId, sizeof(_savedCarId) - 1);
        _savedCarId[sizeof(_savedCarId) - 1] = '\0';
        _prefs.putString("car_id", _savedCarId);

        _model->isAuthorized = true;
        _model->authPromptPending = false;
        _initialSyncAttempts = 1;
        _connectedAtMs = millis();
        _lastSyncReqMs = _connectedAtMs;
        sendRawJson("{\"auth\":\"ok\"}\n");
        if (USE_JCARTOOLS_DIRECT_API)
        {
            enqueueInitialDirectSync();
        }
        else
        {
            sendCommand("sync_state", 1);
        }
    }
    else
    {
        _model->isAuthorized = false;
        sendRawJson("{\"auth\":\"rejected\"}\n");
        vTaskDelay(pdMS_TO_TICKS(60));
        if (_server)
            _server->disconnect(_server->getConnId());
    }

    if (_onUpdated)
        _onUpdated();
}

void BleBridge::clearSavedCar()
{
    _savedCarId[0] = '\0';
    _prefs.remove("car_id");
}

void BleBridge::loop()
{
    if (xPortGetCoreID() != 0)
        return;

    unsigned long now = millis();

    // 1. Новое подключение
    if (_clientConnected)
    {
        _clientConnected = false;

        portENTER_CRITICAL(&_rxMux);
        _isrRxLen = 0;
        _txHead = 0;
        _txTail = 0;
        _txCount = 0;
        portEXIT_CRITICAL(&_rxMux);

        _protocol.reset();
        _model->bleConnected = true;
        _model->isAuthorized = false;
        _model->authPromptPending = false;
        _model->isSynced = false;
        _lastActivityMs = now;
        _connectedAtMs = now;
        _initialSyncAttempts = 0;
        _volVerifyAtMs = 0;
        _tempVerifyAtMs = 0;
        _bodyVerifyAtMs = 0;
        _playRetryAtMs = 0;

        if (_onUpdated)
            _onUpdated();
    }

    // 2. Отключение
    if (_clientDisconnected)
    {
        _clientDisconnected = false;
        _model->bleConnected = false;
        _model->isAuthorized = false;
        _model->authPromptPending = false;
        _model->isSynced = false;
        _volVerifyAtMs = 0;
        _tempVerifyAtMs = 0;
        _bodyVerifyAtMs = 0;
        _playRetryAtMs = 0;

        _protocol.reset();

        portENTER_CRITICAL(&_rxMux);
        _txHead = 0;
        _txTail = 0;
        _txCount = 0;
        portEXIT_CRITICAL(&_rxMux);

        if (_onUpdated)
            _onUpdated();
    }

    // 3. Перезапуск рекламы после отключения
    if (_needRestartAdv)
    {
        _needRestartAdv = false;
        vTaskDelay(pdMS_TO_TICKS(150));
        startAdvertising();
    }

    // 4. Разбор входящих данных
    static char localBuf[ISR_BUF_SIZE + 1];
    size_t localLen = 0;

    portENTER_CRITICAL(&_rxMux);
    if (_isrRxLen > 0)
    {
        localLen = _isrRxLen;
        memcpy(localBuf, _isrRxBuf, localLen);
        _isrRxLen = 0;
    }
    portEXIT_CRITICAL(&_rxMux);

    if (localLen > 0)
    {
        localBuf[localLen] = '\0';
        _lastActivityMs = now;
        _protocol.feedBytes(localBuf, localLen, now);
    }
    else
    {
        _protocol.tick(now);
    }

    // Защита: если клиент подключился, но за 6 сек не прислал пакет auth — отключаем
    if (_model->bleConnected && !_model->isAuthorized && !_model->authPromptPending)
    {
        if (now - _connectedAtMs > 6000)
        {
            if (_server)
                _server->disconnect(_server->getConnId());
            return;
        }
    }

    // Защита: если запрос на экране висит без ответа больше 20 сек — отклоняем
    if (_model->bleConnected && _model->authPromptPending)
    {
        if (now - _authPromptStartedMs > 20000)
        {
            confirmAuth(false);
            return;
        }
    }

    // 5. Отправка команд пульта (только после авторизации)
    drainTxQueue();

    // 6. Повторная попытка начальной синхронизации до получения первого ответа
    if (_model->bleConnected && _model->isAuthorized && !_model->isSynced)
    {
        if (_initialSyncAttempts == 0 && (now - _connectedAtMs >= 250))
        {
            _initialSyncAttempts = 1;
            _lastSyncReqMs = now;
            if (USE_JCARTOOLS_DIRECT_API)
                enqueueInitialDirectSync();
            else
                sendCommand("sync_state", 1);
        }
        else if (_initialSyncAttempts > 0 && _initialSyncAttempts < 6 && (now - _lastSyncReqMs >= 1500))
        {
            _initialSyncAttempts++;
            _lastSyncReqMs = now;
            if (USE_JCARTOOLS_DIRECT_API)
                enqueueInitialDirectSync();
            else
                sendCommand("sync_state", 1);
        }
    }

    // 7. Фоновый опрос и сверка состояния в прямом режиме JCarTools API
    if (USE_JCARTOOLS_DIRECT_API && _model->bleConnected && _model->isAuthorized && _model->isSynced)
    {
        tickDirectApiTimers(now);
    }

    // 8. Защита от зависшего соединения (12 сек без входящих ответов, событий или {"hb":1})
    if (_model->bleConnected && _lastActivityMs > 0 && (now - _lastActivityMs > 12000))
    {
        if (_server)
        {
            _server->disconnect(_server->getConnId());
        }
        _clientDisconnected = true;
        _needRestartAdv = true;
    }
}

void BleBridge::tickDirectApiTimers(unsigned long now)
{
    if (_volVerifyAtMs > 0 && (long)(now - _volVerifyAtMs) >= 0)
    {
        _volVerifyAtMs = 0;
        enqueueDirectApi("getvol", "[]");
    }

    if (_tempVerifyAtMs > 0 && (long)(now - _tempVerifyAtMs) >= 0)
    {
        _tempVerifyAtMs = 0;
        enqueueDirectApi("carCommand", "[{\"cmd\":\"climate_get_state\"}]");
    }

    if (_bodyVerifyAtMs > 0 && (long)(now - _bodyVerifyAtMs) >= 0)
    {
        _bodyVerifyAtMs = 0;
        enqueueDirectApi("carCommand", "[{\"cmd\":\"get_trunk_state\"}]");
        enqueueDirectApi("carCommand", "[{\"cmd\":\"get_central_lock_state\"}]");
    }

    if (_playRetryAtMs > 0 && (long)(now - _playRetryAtMs) >= 0)
    {
        _playRetryAtMs = 0;
        if (_model && _model->isPlaying)
        {
            char playArgs[64];
            snprintf(playArgs, sizeof(playArgs), "[\"%s\"]", getActiveCarProfile().cmdMediaPlay);
            enqueueDirectApi("runEnum", playArgs);
            enqueueDirectApi("getMusicQueue", "[]");
        }
    }

    if (now - _lastBgPollMs >= JCT_BG_POLL_MS)
    {
        _lastBgPollMs = now;
        enqueueDirectApi("getMusicQueue", "[]");
        enqueueDirectApi("getCarData", "[\"all\"]");
        enqueueDirectApi("carCommand", "[{\"cmd\":\"climate_get_state\"}]");
        enqueueDirectApi("carCommand", "[{\"cmd\":\"get_central_lock_state\"}]");
    }
}

bool BleBridge::enqueueDirectApi(const char *fn, const char *rawArgsJson)
{
    if (!_model || !_model->bleConnected || !_model->isAuthorized || !_char || !fn)
        return false;

    portENTER_CRITICAL(&_rxMux);
    if (_txCount >= TX_QUEUE_SIZE)
    {
        _txHead = (_txHead + 1) % TX_QUEUE_SIZE;
        _txCount--;
    }

    TxItem &slot = _txQueue[_txTail];
    slot.isDirectApi = true;
    strncpy(slot.cmd, fn, sizeof(slot.cmd) - 1);
    slot.cmd[sizeof(slot.cmd) - 1] = '\0';

    const char *args = (rawArgsJson && rawArgsJson[0] != '\0') ? rawArgsJson : "[]";
    strncpy(slot.args, args, sizeof(slot.args) - 1);
    slot.args[sizeof(slot.args) - 1] = '\0';
    slot.value = 0;

    _txTail = (_txTail + 1) % TX_QUEUE_SIZE;
    _txCount++;
    portEXIT_CRITICAL(&_rxMux);
    return true;
}

bool BleBridge::sendCommand(const char *cmd, int value)
{
    if (!_model || !_model->bleConnected || !_model->isAuthorized || !_char || !cmd)
        return false;

    unsigned long now = millis();

    // В прямом режиме JCarTools API планируем сверки и холодный старт плеера
    if (USE_JCARTOOLS_DIRECT_API)
    {
        if (strcmp(cmd, "vol_up") == 0 || strcmp(cmd, "vol_down") == 0 || strcmp(cmd, "vol_set") == 0 || strcmp(cmd, "mute_toggle") == 0)
        {
            _volVerifyAtMs = now + JCT_VOL_VERIFY_MS;
        }
        else if (strcmp(cmd, "temp_up") == 0 || strcmp(cmd, "temp_down") == 0 || strcmp(cmd, "temp_set") == 0)
        {
            _tempVerifyAtMs = now + JCT_TEMP_VERIFY_MS;
        }
        else if (strcmp(cmd, "trunk_action") == 0 || strcmp(cmd, "lock_toggle") == 0)
        {
            _bodyVerifyAtMs = now + JCT_BODY_VERIFY_MS;
        }
        else if (strcmp(cmd, "media_toggle") == 0 && _model->isPlaying && !_model->hasActiveTrack)
        {
            if (s_lastRunMusicAppMs == 0 || (now - s_lastRunMusicAppMs > 10000))
            {
                s_lastRunMusicAppMs = now;
                char appArgs[96];
                snprintf(appArgs, sizeof(appArgs), "[\"%s\"]", getActiveCarProfile().defaultMusicApp);
                enqueueDirectApi("runApp", appArgs);
                _playRetryAtMs = now + 1500;
            }
        }
    }

    portENTER_CRITICAL(&_rxMux);
    if (_txCount > 0)
    {
        int lastIdx = (_txTail - 1 + TX_QUEUE_SIZE) % TX_QUEUE_SIZE;
        if (!_txQueue[lastIdx].isDirectApi && strcmp(_txQueue[lastIdx].cmd, cmd) == 0)
        {
            if (strcmp(cmd, "vol_set") == 0 || strcmp(cmd, "temp_set") == 0)
                _txQueue[lastIdx].value = value;
            else
                _txQueue[lastIdx].value += value;
            portEXIT_CRITICAL(&_rxMux);
            return true;
        }
    }

    if (_txCount >= TX_QUEUE_SIZE)
    {
        _txHead = (_txHead + 1) % TX_QUEUE_SIZE;
        _txCount--;
    }

    TxItem &slot = _txQueue[_txTail];
    slot.isDirectApi = false;
    strncpy(slot.cmd, cmd, sizeof(slot.cmd) - 1);
    slot.cmd[sizeof(slot.cmd) - 1] = '\0';
    slot.args[0] = '\0';
    slot.value = value;

    _txTail = (_txTail + 1) % TX_QUEUE_SIZE;
    _txCount++;
    portEXIT_CRITICAL(&_rxMux);
    return true;
}

void BleBridge::drainTxQueue()
{
    if (!_model || !_model->bleConnected || !_model->isAuthorized || !_char)
        return;

    unsigned long now = millis();
    if (now - _lastTxSentMs < TX_MIN_GAP_MS)
        return;

    TxItem item;
    bool hasItem = false;
    portENTER_CRITICAL(&_rxMux);
    if (_txCount > 0)
    {
        item = _txQueue[_txHead];
        _txHead = (_txHead + 1) % TX_QUEUE_SIZE;
        _txCount--;
        hasItem = true;
    }
    portEXIT_CRITICAL(&_rxMux);
    if (!hasItem)
        return;

    _lastTxSentMs = now;
    static char payload[160];
    size_t len = 0;

    if (item.isDirectApi)
    {
        len = _protocol.formatDirectApi(payload, sizeof(payload), item.cmd, _seq++, item.args);
    }
    else
    {
        len = _protocol.formatCommand(payload, sizeof(payload), item.cmd, item.value, _seq++);
    }

    if (len > 0)
    {
        if (_model && (strcmp(item.cmd, "vol_up") == 0 || strcmp(item.cmd, "vol_down") == 0 || strcmp(item.cmd, "vol_set") == 0))
        {
            _model->lockVolumeUntil = now + ECHO_LOCK_MS;
        }
        _char->setValue((uint8_t *)payload, len);
        _char->notify();
    }
}
