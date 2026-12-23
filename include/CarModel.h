#pragma once
#include <Arduino.h>

enum DialMode
{
    MODE_MEDIA = 0,
    MODE_CLIMATE = 1
};

struct CarModel
{
    bool bleConnected = false;
    bool isAuthorized = false;
    bool authPromptPending = false;
    char pendingCarId[64] = {0};
    char pendingCarName[32] = {0};
    bool isSynced = false;
    bool isNightTheme = true; // true = "dark" (ночь), false = "light" (день)

    // Часы
    int timeHour = -1;
    int timeMin = -1;
    unsigned long timeSyncedAtMs = 0;

    // Телеметрия движения
    int speed = 0;

    // Медиа (media_state, volume, muted)
    int volume = 20;
    bool muted = false;
    bool isPlaying = false;
    bool hasActiveTrack = false;

    // Климат и обогревы
    int outTemp = 10; // Наружная температура (< 18 -> обогрев, >= 18 -> обдув)
    bool climateOn = false;
    int driverTemp = 21;
    bool steeringHeat = false;
    bool frontDefrost = false;
    bool frontGlassHeat = false;
    bool rearDefrost = false;

    int driverSeatHeat = 0;    // 0..3
    int driverSeatVent = 0;    // 0..3
    int passengerSeatHeat = 0; // 0..3
    int passengerSeatVent = 0; // 0..3

    // Багажник (trunk_state) и центральный замок
    bool trunkOpen = false;
    bool centralLockOpen = false;
    unsigned long lockCentralLockUntil = 0;

    // Защита от отката цифр на дисплее пульта при вращении кольца
    unsigned long lockVolumeUntil = 0;
    unsigned long lockTempUntil = 0;
    unsigned long lockSeatUntil = 0;
};
