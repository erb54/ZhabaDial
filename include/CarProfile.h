#pragma once
#include <Arduino.h>

struct CarProfile
{
    const char *id;
    const char *title;

    // Параметры диапазонов и декодера CAN
    int tempMin;
    int tempMax;
    int absTempMin;
    int absTempMax;
    int seatMaxLevel;
    bool swapClimatePowerAndAc; // true для Chery Tiggo 9 T26 (ac = питание климата)
    bool seatLevelsShifted;     // true для T26 (в getCarData("all") уровни 1..4 -> 0..3)

    // Команды мультимедиа (runEnum / runApp)
    const char *cmdMediaPlay;
    const char *cmdMediaPause;
    const char *cmdMediaNext;
    const char *cmdMediaPrev;
    const char *cmdMuteToggle;
    const char *defaultMusicApp;

    // Команды климата
    const char *cmdClimateOn;
    const char *cmdClimateOff;
    const char *cmdDriverTempPrefix;
    const char *cmdDriverTempUp;
    const char *cmdDriverTempDown;

    // Команды сидений (префиксы, к которым добавляется 0..3)
    const char *cmdSeatHeatLPrefix;
    const char *cmdSeatVentLPrefix;
    const char *cmdSeatHeatRPrefix;
    const char *cmdSeatVentRPrefix;

    // Команды кузова и замков
    const char *cmdTrunkOpen;
    const char *cmdTrunkClose;
    const char *cmdLockOpen;
    const char *cmdLockClose;
};

static constexpr CarProfile PROFILE_CHERY_TIGGO9 = {
    "chery_tiggo9",
    "Chery Tiggo 9 (T26)",
    15,   // tempMin
    31,   // tempMax
    16,   // absTempMin
    30,   // absTempMax
    3,    // seatMaxLevel
    true, // swapClimatePowerAndAc
    true, // seatLevelsShifted

    "MEDIA_PLAY_PAUSE",
    "MEDIA_PLAY_PAUSE",
    "MEDIA_NEXT",
    "MEDIA_BLACK",
    "Volume_Mute_Toggle",
    "ru.yandex.music",

    "profile:climate_ac_on",
    "profile:climate_ac_off",
    "profile:climate_driver_temp_",
    "Driver_Temp_Up",
    "Driver_Temp_Down",

    "heat_seat_l_",
    "vent_seat_l_",
    "heat_seat_r_",
    "vent_seat_r_",

    "profile:open_trunk",
    "profile:close_trunk",
    "profile:open_central_lock",
    "profile:close_central_lock"};

inline const CarProfile &getActiveCarProfile()
{
    return PROFILE_CHERY_TIGGO9;
}
