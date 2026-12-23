#pragma once
#include <Arduino.h>
#include "CarModel.h"
#include "BleBridge.h"
#include "AppConfig.h"
#include "UiTheme.h"

enum ExtBtnEvent
{
    EXT_EVT_NONE = 0,
    EXT_EVT_DRV_SEAT,
    EXT_EVT_PASS_SEAT,
    EXT_EVT_LOCK_OPEN,
    EXT_EVT_LOCK_CLOSED,
    EXT_EVT_TRUNK_OPEN,
    EXT_EVT_TRUNK_CLOSED
};

class DualButtons
{
public:
    void begin()
    {
        const int pins[4] = {
            AppConfig::BTN_DRV_SEAT_PIN,
            AppConfig::BTN_TRUNK_PIN,
            AppConfig::BTN_LOCK_PIN,
            AppConfig::BTN_PASS_SEAT_PIN};

        for (int i = 0; i < 4; i++)
        {
            _pins[i] = pins[i];
            pinMode(_pins[i], INPUT_PULLUP);
        }
    }

    // Возвращает true, если кнопка багажника сейчас удерживается (для отрисовки прогресса)
    bool isTrunkHolding() const
    {
        return _stableState[1] && !_holdFired[1];
    }

    float getTrunkHoldProgress(unsigned long now) const
    {
        if (!isTrunkHolding())
            return 0.0f;
        unsigned long elapsed = now - _pressStartMs[1];
        return min(1.0f, (float)elapsed / (float)AppConfig::TRUNK_HOLD_MS);
    }

    ExtBtnEvent tick(CarModel &car, BleBridge &bridge, unsigned long now, bool &needRedraw)
    {
        ExtBtnEvent evt = EXT_EVT_NONE;
        const bool canControl = car.bleConnected && car.isSynced;

        for (int i = 0; i < 4; i++)
        {
            bool rawPressed = (digitalRead(_pins[i]) == LOW);
            if (rawPressed != _rawState[i])
            {
                _rawState[i] = rawPressed;
                _changedAtMs[i] = now;
            }

            if ((now - _changedAtMs[i] >= AppConfig::EXT_BTN_DEBOUNCE_MS) && (rawPressed != _stableState[i]))
            {
                _stableState[i] = rawPressed;
                if (rawPressed)
                {
                    _pressStartMs[i] = now;
                    _holdFired[i] = false;
                    needRedraw = true;

                    if (i != 1 && canControl)
                    {
                        evt = handleShortPress(i, car, bridge, now);
                    }
                }
                else
                {
                    needRedraw = true;
                }
            }

            // Кнопка 1 (индекс 1) — дверь багажника по удержанию 1.5 сек
            if (i == 1 && _stableState[1] && !_holdFired[1])
            {
                if (!canControl)
                {
                    _holdFired[1] = true;
                }
                else if (car.speed > 0)
                {
                    _holdFired[1] = true;
                    UiTheme::beepError();
                    needRedraw = true;
                }
                else if (now - _pressStartMs[1] >= AppConfig::TRUNK_HOLD_MS)
                {
                    _holdFired[1] = true;
                    car.trunkOpen = !car.trunkOpen;
                    bridge.sendCommand("trunk_action", 1);
                    UiTheme::beepTrunkDone();
                    needRedraw = true;
                    evt = car.trunkOpen ? EXT_EVT_TRUNK_OPEN : EXT_EVT_TRUNK_CLOSED;
                }
                else
                {
                    needRedraw = true;
                }
            }
        }

        return evt;
    }

private:
    int _pins[4] = {13, 15, 1, 2};
    bool _rawState[4] = {false, false, false, false};
    bool _stableState[4] = {false, false, false, false};
    bool _holdFired[4] = {false, false, false, false};
    unsigned long _changedAtMs[4] = {0, 0, 0, 0};
    unsigned long _pressStartMs[4] = {0, 0, 0, 0};

    ExtBtnEvent handleShortPress(int idx, CarModel &car, BleBridge &bridge, unsigned long now)
    {
        bool isVentMode = (car.outTemp >= 18);
        auto nextSeatLvl = [](int cur)
        { return cur > 0 ? cur - 1 : 3; };

        if (idx == 0) // Кресло водителя
        {
            car.lockSeatUntil = now + AppConfig::ECHO_LOCK_MS;
            if (isVentMode)
            {
                car.driverSeatVent = nextSeatLvl(car.driverSeatVent);
                bridge.sendCommand("seat_vent_l_next", 1);
            }
            else
            {
                car.driverSeatHeat = nextSeatLvl(car.driverSeatHeat);
                bridge.sendCommand("seat_heat_l_next", 1);
            }
            UiTheme::beepConfirm();
            return EXT_EVT_DRV_SEAT;
        }
        else if (idx == 2) // Центральный замок
        {
            car.centralLockOpen = !car.centralLockOpen;
            car.lockCentralLockUntil = now + AppConfig::ECHO_LOCK_MS;
            bridge.sendCommand("lock_toggle", 1);
            UiTheme::beepConfirm();
            return car.centralLockOpen ? EXT_EVT_LOCK_OPEN : EXT_EVT_LOCK_CLOSED;
        }
        else if (idx == 3) // Кресло пассажира
        {
            car.lockSeatUntil = now + AppConfig::ECHO_LOCK_MS;
            if (isVentMode)
            {
                car.passengerSeatVent = nextSeatLvl(car.passengerSeatVent);
                bridge.sendCommand("seat_vent_r_next", 1);
            }
            else
            {
                car.passengerSeatHeat = nextSeatLvl(car.passengerSeatHeat);
                bridge.sendCommand("seat_heat_r_next", 1);
            }
            UiTheme::beepConfirm();
            return EXT_EVT_PASS_SEAT;
        }

        return EXT_EVT_NONE;
    }
};
