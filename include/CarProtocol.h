#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include "CarModel.h"
#include "CarProfile.h"

class CarProtocol
{
public:
    void begin(CarModel *model, void (*onUpdated)(), void (*onAuthReceived)(const char *carId, const char *carName) = nullptr);
    void reset();
    void feedBytes(const char *data, size_t len, unsigned long now);
    void tick(unsigned long now);

    // Форматирование команды управления в текущий активный протокол (Direct JCarTools API или Legacy)
    size_t formatCommand(char *outBuf, size_t bufSize, const char *cmd, int value, uint32_t seq) const;

    // Прямой вызов метода JCarTools Web API: {"api":"<fn>","id":<id>,"args":<rawArgsJson>}
    size_t formatDirectApi(char *outBuf, size_t bufSize, const char *fn, uint32_t id, const char *rawArgsJson = "[]") const;

private:
    static constexpr size_t RX_BUF_CAP = 2048;
    bool _skippingAlbumPic = false;
    bool _picEscape = false;

    CarModel *_model = nullptr;
    void (*_onUpdated)() = nullptr;
    void (*_onAuthReceived)(const char *carId, const char *carName) = nullptr;

    char _notifyBuffer[RX_BUF_CAP];
    size_t _notifyLen = 0;
    unsigned long _lastRxByteMs = 0;

    void processBuffer();
    void parseJsonLine(char *line, size_t len);
    bool applyJctPayload(JsonVariantConst root, const char *hintType, unsigned long now);
    bool applyLegacyPayload(JsonVariantConst doc, unsigned long now);
};
