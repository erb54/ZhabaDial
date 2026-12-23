#pragma once
#include <Arduino.h>

namespace AppConfig
{
    // Режим протокола:
    // true  = прямой протокол JCarTools BLE API ({"api":...,"id":...,"args":[...]})
    // false = совместимость со старым шлюзом ZhabaPipe ({"request":"phone_remote",...})
    static constexpr bool USE_JCARTOOLS_DIRECT_API = true;

    // Идентификаторы BLE GATT
    static constexpr const char *DEVICE_NAME = "ZhabaDial";
    static constexpr const char *SERVICE_UUID = "8F4E2A10-6B9D-4C3A-9E1F-7D2B5A8C4E01";
    static constexpr const char *CHAR_UUID = "8F4E2A11-6B9D-4C3A-9E1F-7D2B5A8C4E01";

    // Параметры BLE и очередей
    static constexpr uint16_t BLE_MTU_SIZE = 517;
    static constexpr int TX_QUEUE_SIZE = 16;
    static constexpr size_t ISR_BUF_SIZE = 2048;
    static constexpr unsigned long TX_MIN_GAP_MS = 140;

    // Параметры автомобиля
    static constexpr int VOLUME_MIN = 0;
    static constexpr int VOLUME_MAX = 100;
    static constexpr int TEMP_MIN = 15;
    static constexpr int TEMP_MAX = 31;

    // Тайминги UI и энергосбережения
    static constexpr uint8_t BRIGHT_DAY_ACTIVE = 255;  // 100% днём при работе
    static constexpr uint8_t BRIGHT_DAY_DIM = 255;     // ~35% днём в ожидании
    static constexpr uint8_t BRIGHT_NIGHT_ACTIVE = 55; // ~21% ночью при работе (не слепит на трассе)
    static constexpr uint8_t BRIGHT_NIGHT_DIM = 55;    // ~5% ночью в ожидании

    static constexpr unsigned long ENCODER_BATCH_MS = 180;
    static constexpr unsigned long ECHO_LOCK_MS = 1500;
    static constexpr unsigned long TRUNK_HOLD_MS = 1500;
    static constexpr unsigned long AUTO_RETURN_MEDIA_MS = 7000;
    static constexpr unsigned long DIM_TIMEOUT_MS = 10000;
    static constexpr bool ENABLE_BUZZER = true;
    static constexpr unsigned long UI_FRAME_INTERVAL_MS = 45;
    static constexpr unsigned long IDLE_CLOCK_TIMEOUT_MS = 8000;

    // Тайминги прямого опроса и сверки JCarTools API
    static constexpr unsigned long JCT_BG_POLL_MS = 4500;
    static constexpr unsigned long JCT_VOL_VERIFY_MS = 800;
    static constexpr unsigned long JCT_TEMP_VERIFY_MS = 1100;
    static constexpr unsigned long JCT_BODY_VERIFY_MS = 900;

    // Внешние кнопки M5Stack Dual Button (слева направо: водитель, багажник | ЦЗ, пассажир)
    static constexpr int BTN_DRV_SEAT_PIN = 15; // Port A (синяя кнопка левого модуля)
    static constexpr int BTN_TRUNK_PIN = 13;    // Port A (красная кнопка левого модуля)
    static constexpr int BTN_LOCK_PIN = 2;      // Port B (красная кнопка правого модуля)
    static constexpr int BTN_PASS_SEAT_PIN = 1; // Port B (синяя кнопка правого модуля)
    static constexpr unsigned long EXT_BTN_DEBOUNCE_MS = 30;
}
