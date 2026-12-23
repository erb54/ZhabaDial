#include "CarProtocol.h"
#include "AppConfig.h"
#include <string.h>

using namespace AppConfig;

void CarProtocol::begin(CarModel *model, void (*onUpdated)(), void (*onAuthReceived)(const char *carId, const char *carName))
{
    _model = model;
    _onUpdated = onUpdated;
    _onAuthReceived = onAuthReceived;
    reset();
}

void CarProtocol::reset()
{
    _notifyLen = 0;
    _notifyBuffer[0] = '\0';
    _lastRxByteMs = 0;
    _skippingAlbumPic = false;
    _picEscape = false;
}

void CarProtocol::feedBytes(const char *data, size_t len, unsigned long now)
{
    if (!data || len == 0)
        return;

    _lastRxByteMs = now;

    static const char TARGET_KEY[] = "\"SongAlbumPicture\":\"";
    static constexpr size_t TARGET_LEN = sizeof(TARGET_KEY) - 1;

    for (size_t i = 0; i < len; i++)
    {
        char c = data[i];

        if (_skippingAlbumPic)
        {
            if (_picEscape)
            {
                _picEscape = false;
                continue;
            }
            if (c == '\\')
            {
                _picEscape = true;
                continue;
            }
            if (c == '"')
            {
                if (_notifyLen + 1 < RX_BUF_CAP)
                {
                    _notifyBuffer[_notifyLen++] = '"';
                    _notifyBuffer[_notifyLen] = '\0';
                }
                _skippingAlbumPic = false;
            }
            continue;
        }

        if (_notifyLen + 1 >= RX_BUF_CAP)
        {
            // При переполнении сбрасываем буфер до последнего открытого объекта '{'
            char *lastBrace = (char *)memrchr(_notifyBuffer, '{', _notifyLen);
            if (lastBrace && lastBrace > _notifyBuffer)
            {
                size_t keep = _notifyLen - (size_t)(lastBrace - _notifyBuffer);
                memmove(_notifyBuffer, lastBrace, keep);
                _notifyLen = keep;
            }
            else
            {
                _notifyLen = 0;
            }
        }

        _notifyBuffer[_notifyLen++] = c;
        _notifyBuffer[_notifyLen] = '\0';

        if (_notifyLen >= TARGET_LEN &&
            memcmp(_notifyBuffer + (_notifyLen - TARGET_LEN), TARGET_KEY, TARGET_LEN) == 0)
        {
            _skippingAlbumPic = true;
            _picEscape = false;
        }
    }

    if (!_skippingAlbumPic)
    {
        processBuffer();
    }
}

void CarProtocol::tick(unsigned long now)
{
    if (_notifyLen > 0 && (now - _lastRxByteMs > 1500))
    {
        reset();
    }
}

size_t CarProtocol::formatDirectApi(char *outBuf, size_t bufSize, const char *fn, uint32_t id, const char *rawArgsJson) const
{
    if (!outBuf || bufSize == 0 || !fn)
        return 0;

    const char *args = (rawArgsJson && rawArgsJson[0] != '\0') ? rawArgsJson : "[]";
    int len = snprintf(
        outBuf,
        bufSize,
        "{\"api\":\"%s\",\"id\":%lu,\"args\":%s}\n",
        fn,
        (unsigned long)id,
        args);

    if (len <= 0 || len >= (int)bufSize)
        return 0;

    return (size_t)len;
}

size_t CarProtocol::formatCommand(char *outBuf, size_t bufSize, const char *cmd, int value, uint32_t seq) const
{
    if (!outBuf || bufSize == 0 || !cmd)
        return 0;

    if (!USE_JCARTOOLS_DIRECT_API)
    {
        int len = snprintf(
            outBuf,
            bufSize,
            "{\"request\":\"phone_remote\",\"cmd\":\"%s\",\"value\":%d,\"seq\":%lu}\n",
            cmd,
            value,
            (unsigned long)seq);

        if (len <= 0 || len >= (int)bufSize)
            return 0;
        return (size_t)len;
    }

    const CarProfile &prof = getActiveCarProfile();
    char argsBuf[128];

    if (strcmp(cmd, "sync_state") == 0)
    {
        return formatDirectApi(outBuf, bufSize, "getCarData", seq, "[\"all\"]");
    }
    if (strcmp(cmd, "vol_set") == 0)
    {
        int clamped = constrain(value, VOLUME_MIN, VOLUME_MAX);
        snprintf(argsBuf, sizeof(argsBuf), "[%d]", clamped);
        return formatDirectApi(outBuf, bufSize, "setvol", seq, argsBuf);
    }
    if (strcmp(cmd, "vol_up") == 0 || strcmp(cmd, "vol_down") == 0)
    {
        int clamped = _model ? constrain(_model->volume, VOLUME_MIN, VOLUME_MAX) : 20;
        snprintf(argsBuf, sizeof(argsBuf), "[%d]", clamped);
        return formatDirectApi(outBuf, bufSize, "setvol", seq, argsBuf);
    }
    if (strcmp(cmd, "mute_toggle") == 0)
    {
        snprintf(argsBuf, sizeof(argsBuf), "[\"%s\"]", prof.cmdMuteToggle);
        return formatDirectApi(outBuf, bufSize, "runEnum", seq, argsBuf);
    }
    if (strcmp(cmd, "media_toggle") == 0)
    {
        const char *enumName = (_model && _model->isPlaying) ? prof.cmdMediaPlay : prof.cmdMediaPause;
        snprintf(argsBuf, sizeof(argsBuf), "[\"%s\"]", enumName);
        return formatDirectApi(outBuf, bufSize, "runEnum", seq, argsBuf);
    }
    if (strcmp(cmd, "media_next") == 0)
    {
        snprintf(argsBuf, sizeof(argsBuf), "[\"%s\"]", prof.cmdMediaNext);
        return formatDirectApi(outBuf, bufSize, "runEnum", seq, argsBuf);
    }
    if (strcmp(cmd, "media_prev") == 0)
    {
        snprintf(argsBuf, sizeof(argsBuf), "[\"%s\"]", prof.cmdMediaPrev);
        return formatDirectApi(outBuf, bufSize, "runEnum", seq, argsBuf);
    }
    if (strcmp(cmd, "media_run_app") == 0)
    {
        snprintf(argsBuf, sizeof(argsBuf), "[\"%s\"]", prof.defaultMusicApp);
        return formatDirectApi(outBuf, bufSize, "runApp", seq, argsBuf);
    }
    if (strcmp(cmd, "climate_toggle") == 0)
    {
        const char *enumName = (_model && _model->climateOn) ? prof.cmdClimateOn : prof.cmdClimateOff;
        snprintf(argsBuf, sizeof(argsBuf), "[\"%s\"]", enumName);
        return formatDirectApi(outBuf, bufSize, "runEnum", seq, argsBuf);
    }
    if (strcmp(cmd, "temp_set") == 0 || strcmp(cmd, "temp_up") == 0 || strcmp(cmd, "temp_down") == 0)
    {
        int target = (strcmp(cmd, "temp_set") == 0) ? value : (_model ? _model->driverTemp : 22);
        if (target >= prof.absTempMin && target <= prof.absTempMax)
        {
            snprintf(argsBuf, sizeof(argsBuf), "[\"%s%d\"]", prof.cmdDriverTempPrefix, target);
            return formatDirectApi(outBuf, bufSize, "runEnum", seq, argsBuf);
        }
        const char *stepCmd = (strcmp(cmd, "temp_down") == 0) ? prof.cmdDriverTempDown : prof.cmdDriverTempUp;
        snprintf(argsBuf, sizeof(argsBuf), "[\"%s\"]", stepCmd);
        return formatDirectApi(outBuf, bufSize, "runEnum", seq, argsBuf);
    }
    if (strcmp(cmd, "seat_heat_l_next") == 0)
    {
        int lvl = _model ? constrain(_model->driverSeatHeat, 0, prof.seatMaxLevel) : 0;
        snprintf(argsBuf, sizeof(argsBuf), "[\"%s%d\"]", prof.cmdSeatHeatLPrefix, lvl);
        return formatDirectApi(outBuf, bufSize, "runEnum", seq, argsBuf);
    }
    if (strcmp(cmd, "seat_vent_l_next") == 0)
    {
        int lvl = _model ? constrain(_model->driverSeatVent, 0, prof.seatMaxLevel) : 0;
        snprintf(argsBuf, sizeof(argsBuf), "[\"%s%d\"]", prof.cmdSeatVentLPrefix, lvl);
        return formatDirectApi(outBuf, bufSize, "runEnum", seq, argsBuf);
    }
    if (strcmp(cmd, "seat_heat_r_next") == 0)
    {
        int lvl = _model ? constrain(_model->passengerSeatHeat, 0, prof.seatMaxLevel) : 0;
        snprintf(argsBuf, sizeof(argsBuf), "[\"%s%d\"]", prof.cmdSeatHeatRPrefix, lvl);
        return formatDirectApi(outBuf, bufSize, "runEnum", seq, argsBuf);
    }
    if (strcmp(cmd, "seat_vent_r_next") == 0)
    {
        int lvl = _model ? constrain(_model->passengerSeatVent, 0, prof.seatMaxLevel) : 0;
        snprintf(argsBuf, sizeof(argsBuf), "[\"%s%d\"]", prof.cmdSeatVentRPrefix, lvl);
        return formatDirectApi(outBuf, bufSize, "runEnum", seq, argsBuf);
    }
    if (strcmp(cmd, "trunk_action") == 0)
    {
        const char *enumName = (_model && _model->trunkOpen) ? prof.cmdTrunkOpen : prof.cmdTrunkClose;
        snprintf(argsBuf, sizeof(argsBuf), "[\"%s\"]", enumName);
        return formatDirectApi(outBuf, bufSize, "runEnum", seq, argsBuf);
    }
    if (strcmp(cmd, "lock_toggle") == 0)
    {
        const char *enumName = (_model && _model->centralLockOpen) ? prof.cmdLockOpen : prof.cmdLockClose;
        snprintf(argsBuf, sizeof(argsBuf), "[\"%s\"]", enumName);
        return formatDirectApi(outBuf, bufSize, "runEnum", seq, argsBuf);
    }

    return 0;
}

void CarProtocol::processBuffer()
{
    while (_notifyLen > 0)
    {
        char *start = (char *)memchr(_notifyBuffer, '{', _notifyLen);
        if (!start)
        {
            _notifyLen = 0;
            _notifyBuffer[0] = '\0';
            break;
        }

        if (start > _notifyBuffer)
        {
            size_t skip = (size_t)(start - _notifyBuffer);
            memmove(_notifyBuffer, start, _notifyLen - skip);
            _notifyLen -= skip;
            _notifyBuffer[_notifyLen] = '\0';
        }

        int depth = 0;
        bool inString = false;
        bool escape = false;
        char *end = nullptr;

        for (size_t i = 0; i < _notifyLen; i++)
        {
            char c = _notifyBuffer[i];
            if (escape)
            {
                escape = false;
                continue;
            }
            if (c == '\\' && inString)
            {
                escape = true;
                continue;
            }
            if (c == '"')
            {
                inString = !inString;
                continue;
            }
            if (!inString)
            {
                if (c == '{')
                    depth++;
                else if (c == '}')
                {
                    depth--;
                    if (depth == 0)
                    {
                        end = &_notifyBuffer[i];
                        break;
                    }
                }
            }
        }

        if (!end)
            break;

        size_t objLen = (size_t)(end - _notifyBuffer) + 1;
        char savedNext = _notifyBuffer[objLen];
        _notifyBuffer[objLen] = '\0';

        parseJsonLine(_notifyBuffer, objLen);

        _notifyBuffer[objLen] = savedNext;
        size_t consumed = objLen;
        while (consumed < _notifyLen && (_notifyBuffer[consumed] == '\r' || _notifyBuffer[consumed] == '\n' || _notifyBuffer[consumed] == ' '))
        {
            consumed++;
        }

        size_t rem = _notifyLen - consumed;
        if (rem > 0)
        {
            memmove(_notifyBuffer, _notifyBuffer + consumed, rem);
        }
        _notifyLen = rem;
        _notifyBuffer[_notifyLen] = '\0';
    }
}

void CarProtocol::parseJsonLine(char *line, size_t len)
{
    if (!line || len < 2)
        return;

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, line, len);
    if (err)
        return;

    const char *req = doc["request"];
    if (req && strcmp(req, "auth") == 0)
    {
        const char *carId = doc["car_id"];
        const char *carName = doc["car_name"];
        if (carId && strlen(carId) > 0 && _onAuthReceived)
        {
            _onAuthReceived(carId, (carName && strlen(carName) > 0) ? carName : "Unknown Car");
        }
        return;
    }

    if ((doc["hb"] | 0) == 1)
        return;

    if (!_model || !_model->isAuthorized)
        return;

    if (!doc["ack"].isNull())
    {
        if (!_model->isSynced)
        {
            _model->isSynced = true;
            if (_onUpdated)
                _onUpdated();
        }
        return;
    }

    unsigned long now = millis();
    bool changed = false;

    // 1. Прямой формат JCarTools BLE API: {"res":id,"data":...} или {"evt":"type","data":...}
    if (!doc["res"].isNull() || !doc["evt"].isNull())
    {
        const char *evtType = doc["evt"] | "";
        JsonVariantConst payload = doc["data"];

        JsonDocument nestedDoc;
        if (payload.is<const char *>())
        {
            const char *rawStr = payload.as<const char *>();
            if (rawStr && (rawStr[0] == '{' || rawStr[0] == '['))
            {
                if (!deserializeJson(nestedDoc, rawStr))
                {
                    payload = nestedDoc.as<JsonVariantConst>();
                }
            }
        }

        if (strcmp(evtType, "carResponse") == 0 && payload.is<JsonObjectConst>())
        {
            JsonVariantConst innerResp = payload["response"];
            if (innerResp.is<const char *>())
            {
                if (!deserializeJson(nestedDoc, innerResp.as<const char *>()))
                {
                    innerResp = nestedDoc.as<JsonVariantConst>();
                }
            }
            changed = applyJctPayload(innerResp, "", now);
        }
        else
        {
            changed = applyJctPayload(payload, evtType, now);
        }
    }
    else
    {
        // 2. Плоский JSON от старого шлюза ZhabaPipe
        changed = applyLegacyPayload(doc.as<JsonVariantConst>(), now);
    }

    if (changed || !_model->isSynced)
    {
        _model->isSynced = true;
        if (_onUpdated)
            _onUpdated();
    }
}

bool CarProtocol::applyJctPayload(JsonVariantConst data, const char *hintType, unsigned long now)
{
    if (data.isNull())
        return false;

    const CarProfile &prof = getActiveCarProfile();
    bool changed = false;

    // Числовой ответ (например, getvol -> 0..100)
    if (data.is<int>() || data.is<long>() || data.is<float>())
    {
        int val = data.as<int>();
        if (val >= VOLUME_MIN && val <= VOLUME_MAX)
        {
            if (!_model->isSynced || (long)(now - _model->lockVolumeUntil) > 0)
            {
                if (_model->volume != val)
                {
                    _model->volume = val;
                    changed = true;
                }
            }
        }
        return changed;
    }

    if (!data.is<JsonObjectConst>())
        return false;

    JsonObjectConst obj = data.as<JsonObjectConst>();
    const char *objName = obj["name"] | "";
    const char *cmdName = obj["command"] | "";

    // Событие theme: {"mode":"dark"|"light"}
    if (strcmp(hintType, "theme") == 0 && !obj["mode"].isNull())
    {
        const char *m = obj["mode"] | "dark";
        bool nextNight = (strcmp(m, "light") != 0);
        if (_model->isNightTheme != nextNight)
        {
            _model->isNightTheme = nextNight;
            changed = true;
        }
        return changed;
    }

    // Событие speed: {"value":42}
    if (strcmp(hintType, "speed") == 0 && !obj["value"].isNull())
    {
        _model->speed = obj["value"] | 0;
        return true;
    }

    // Событие musicInfo: {"PlayStat":3,"SongName":"..."}
    if (strcmp(hintType, "musicInfo") == 0 || !obj["PlayStat"].isNull())
    {
        int playStat = obj["PlayStat"] | 0;
        bool nextPlaying = (playStat == 3);
        if (_model->isPlaying != nextPlaying)
        {
            _model->isPlaying = nextPlaying;
            changed = true;
        }
        const char *song = obj["SongName"] | "";
        if (strlen(song) > 0 && strcmp(song, "---") != 0 && !_model->hasActiveTrack)
        {
            _model->hasActiveTrack = true;
            changed = true;
        }
        return changed;
    }

    // Ответ на getMusicQueue: {"available":true,"packageName":"..."}
    if (!obj["packageName"].isNull() || (!obj["available"].isNull() && !obj["queue"].isNull()))
    {
        const char *pkg = obj["packageName"] | "";
        bool avail = obj["available"] | false;
        bool nextHasPlayer = avail || (strlen(pkg) > 0);
        if (_model->hasActiveTrack != nextHasPlayer)
        {
            _model->hasActiveTrack = nextHasPlayer;
            changed = true;
        }
        return changed;
    }

    // Снимок getCarData("all") или getCarData("vehicle")
    JsonObjectConst veh = obj["vehicle"].is<JsonObjectConst>() ? obj["vehicle"].as<JsonObjectConst>() : obj;
    if (strcmp(objName, "all") == 0 || strcmp(objName, "vehicle") == 0 || !veh["outTemp"].isNull() || !veh["speed"].isNull())
    {
        if (!veh["speed"].isNull())
        {
            _model->speed = veh["speed"] | 0;
            changed = true;
        }
        if (!veh["outTemp"].isNull())
        {
            int ot = veh["outTemp"] | _model->outTemp;
            if (ot > -80 && ot < 80)
            {
                _model->outTemp = ot;
                changed = true;
            }
        }
    }

    // Снимок сидений внутри getCarData("all")
    if (obj["seats"].is<JsonObjectConst>())
    {
        JsonObjectConst front = obj["seats"]["front"];
        if (!front.isNull() && (!_model->isSynced || (long)(now - _model->lockSeatUntil) > 0))
        {
            auto normSeat = [&](int rawVal) -> int
            {
                if (prof.seatLevelsShifted)
                    return constrain(rawVal - 1, 0, prof.seatMaxLevel);
                return constrain(rawVal, 0, prof.seatMaxLevel);
            };
            if (!front["frontLeft"]["heat"].isNull())
            {
                _model->driverSeatHeat = normSeat(front["frontLeft"]["heat"] | 0);
                changed = true;
            }
            if (!front["frontLeft"]["vent"].isNull())
            {
                _model->driverSeatVent = normSeat(front["frontLeft"]["vent"] | 0);
                changed = true;
            }
            if (!front["frontRight"]["heat"].isNull())
            {
                _model->passengerSeatHeat = normSeat(front["frontRight"]["heat"] | 0);
                changed = true;
            }
            if (!front["frontRight"]["vent"].isNull())
            {
                _model->passengerSeatVent = normSeat(front["frontRight"]["vent"] | 0);
                changed = true;
            }
        }
    }

    // Ответ на climate_get_state (поддерживает и плоский data, и вложенный data.climate)
    JsonObjectConst clim = obj["climate"].is<JsonObjectConst>() ? obj["climate"].as<JsonObjectConst>() : obj;
    bool hasClimateFields = !clim["ac"].isNull() || !clim["power"].isNull() || !clim["driverTemperature"].isNull() || !clim["fanSpeed"].isNull();
    if (strcmp(cmdName, "climate_get_state") == 0 || hasClimateFields)
    {
        bool ok = obj["success"].isNull() ? true : (obj["success"] | false);
        bool avail = obj["available"].isNull() ? true : (obj["available"] | false);
        if (ok && avail)
        {
            if (!clim["ac"].isNull() || !clim["power"].isNull())
            {
                bool rawPower = clim["power"] | false;
                bool rawAc = clim["ac"] | false;
                bool nextClim = prof.swapClimatePowerAndAc ? rawAc : rawPower;
                if (_model->climateOn != nextClim)
                {
                    _model->climateOn = nextClim;
                    changed = true;
                }
            }

            if (!clim["driverTemperature"].isNull() && (!_model->isSynced || (long)(now - _model->lockTempUntil) > 0))
            {
                int t = (int)lroundf(clim["driverTemperature"] | (float)_model->driverTemp);
                if (t >= prof.tempMin && t <= prof.tempMax && _model->driverTemp != t)
                {
                    _model->driverTemp = t;
                    changed = true;
                }
            }

            if (!_model->isSynced || (long)(now - _model->lockSeatUntil) > 0)
            {
                if (!clim["driverSeatHeat"].isNull())
                {
                    _model->driverSeatHeat = constrain(clim["driverSeatHeat"] | 0, 0, prof.seatMaxLevel);
                    changed = true;
                }
                if (!clim["driverSeatVent"].isNull())
                {
                    _model->driverSeatVent = constrain(clim["driverSeatVent"] | 0, 0, prof.seatMaxLevel);
                    changed = true;
                }
                if (!clim["passengerSeatHeat"].isNull())
                {
                    _model->passengerSeatHeat = constrain(clim["passengerSeatHeat"] | 0, 0, prof.seatMaxLevel);
                    changed = true;
                }
                if (!clim["passengerSeatVent"].isNull())
                {
                    _model->passengerSeatVent = constrain(clim["passengerSeatVent"] | 0, 0, prof.seatMaxLevel);
                    changed = true;
                }
            }

            _model->steeringHeat = clim["steeringWheelHeat"] | _model->steeringHeat;
            _model->frontDefrost = clim["frontDefrost"] | _model->frontDefrost;
            _model->frontGlassHeat = clim["frontGlassHeat"] | _model->frontGlassHeat;
            _model->rearDefrost = clim["rearDefrost"] | _model->rearDefrost;
        }
    }

    // Ответ на get_trunk_state
    if (strcmp(cmdName, "get_trunk_state") == 0 && (obj["success"] | false) && (obj["available"] | false))
    {
        const char *st = obj["state"] | "unknown";
        if (strcmp(st, "open") == 0 || strcmp(st, "closed") == 0)
        {
            _model->trunkOpen = (strcmp(st, "open") == 0);
            changed = true;
        }
    }

    // Ответ на get_central_lock_state
    if (strcmp(cmdName, "get_central_lock_state") == 0 && (obj["success"] | false))
    {
        if (!obj["locked"].isNull() && (!_model->isSynced || (long)(now - _model->lockCentralLockUntil) > 0))
        {
            bool isLocked = obj["locked"] | false;
            _model->centralLockOpen = !isLocked;
            changed = true;
        }
    }

    return changed;
}

bool CarProtocol::applyLegacyPayload(JsonVariantConst doc, unsigned long now)
{
    if (!doc.is<JsonObjectConst>())
        return false;

    bool changed = false;

    if (!doc["theme"].isNull())
    {
        const char *t = doc["theme"];
        if (t)
        {
            bool nextNight = (strcmp(t, "light") != 0);
            if (_model->isNightTheme != nextNight)
            {
                _model->isNightTheme = nextNight;
                changed = true;
            }
        }
    }

    if (!doc["speed"].isNull())
    {
        _model->speed = doc["speed"] | 0;
        changed = true;
    }

    const char *mediaSt = doc["media_state"];
    if (mediaSt)
    {
        _model->isPlaying = (strcmp(mediaSt, "playing") == 0);
        if (_model->isPlaying)
        {
            _model->hasActiveTrack = true;
        }
        changed = true;
    }

    if (!doc["volume"].isNull())
    {
        int incomingVol = doc["volume"] | _model->volume;
        if (!_model->isSynced || (long)(now - _model->lockVolumeUntil) > 0)
        {
            if (_model->volume != incomingVol)
            {
                _model->volume = incomingVol;
                changed = true;
            }
        }
    }
    if (!doc["muted"].isNull() && (long)(now - _model->lockVolumeUntil) > 0)
    {
        _model->muted = doc["muted"] | false;
        changed = true;
    }
    const char *climSt = doc["climate_state"];
    if (climSt)
    {
        _model->climateOn = (strcmp(climSt, "on") == 0);
        changed = true;
    }
    if (!doc["driverTemp"].isNull() && (long)(now - _model->lockTempUntil) > 0)
    {
        _model->driverTemp = doc["driverTemp"] | _model->driverTemp;
        changed = true;
    }
    if (!doc["outTemp"].isNull())
    {
        _model->outTemp = doc["outTemp"] | _model->outTemp;
        changed = true;
    }
    if (!_model->isSynced || (long)(now - _model->lockSeatUntil) > 0)
    {
        if (!doc["driverSeatHeat"].isNull())
        {
            _model->driverSeatHeat = doc["driverSeatHeat"] | 0;
            changed = true;
        }
        if (!doc["driverSeatVent"].isNull())
        {
            _model->driverSeatVent = doc["driverSeatVent"] | 0;
            changed = true;
        }
        if (!doc["passengerSeatHeat"].isNull())
        {
            _model->passengerSeatHeat = doc["passengerSeatHeat"] | 0;
            changed = true;
        }
        if (!doc["passengerSeatVent"].isNull())
        {
            _model->passengerSeatVent = doc["passengerSeatVent"] | 0;
            changed = true;
        }
    }
    if (!doc["steeringHeat"].isNull())
    {
        _model->steeringHeat = doc["steeringHeat"] | false;
        changed = true;
    }
    if (!doc["frontDefrost"].isNull())
    {
        _model->frontDefrost = doc["frontDefrost"] | false;
        changed = true;
    }
    if (!doc["frontGlassHeat"].isNull())
    {
        _model->frontGlassHeat = doc["frontGlassHeat"] | false;
        changed = true;
    }
    if (!doc["rearDefrost"].isNull())
    {
        _model->rearDefrost = doc["rearDefrost"] | false;
        changed = true;
    }
    const char *trunkSt = doc["trunk_state"];
    if (trunkSt)
    {
        _model->trunkOpen = (strcmp(trunkSt, "open") == 0);
        changed = true;
    }
    const char *lockSt = doc["lock_state"];
    if (lockSt && (!_model->isSynced || (long)(now - _model->lockCentralLockUntil) > 0))
    {
        _model->centralLockOpen = (strcmp(lockSt, "open") == 0);
        changed = true;
    }
    const char *timeStr = doc["time"];
    if (timeStr && strlen(timeStr) >= 5 && timeStr[2] == ':')
    {
        int hh = atoi(timeStr);
        int mm = atoi(timeStr + 3);
        if (hh >= 0 && hh <= 23 && mm >= 0 && mm <= 59)
        {
            if (_model->timeHour != hh || _model->timeMin != mm)
            {
                _model->timeHour = hh;
                _model->timeMin = mm;
                changed = true;
            }
            _model->timeSyncedAtMs = now;
        }
    }

    return changed;
}