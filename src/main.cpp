#include <M5Dial.h>
#include <esp_task_wdt.h>
#include <esp_bt.h>
#include "AppController.h"

AppController app;

void setup()
{
    setCpuFrequencyMhz(240);
    esp_bt_sleep_disable();

    esp_task_wdt_config_t wdt_config = {
        .timeout_ms = 15000,
        .idle_core_mask = 0,
        .trigger_panic = true};
    esp_task_wdt_reconfigure(&wdt_config);
    esp_task_wdt_add(NULL);

    auto cfg = M5.config();
    M5Dial.begin(cfg, true, false);
    M5Dial.Display.setRotation(0);

    app.begin();
}

void loop()
{
    esp_task_wdt_reset();
    M5Dial.update();
    app.tick();
    delay(2);
}
