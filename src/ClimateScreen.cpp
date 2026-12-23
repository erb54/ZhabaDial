#include "ClimateScreen.h"
#include "AppConfig.h"
#include "UiTheme.h"
#include "CarIcons.h"

using namespace AppConfig;
using namespace UiTheme;

void ClimateScreen::draw(M5Canvas &canvas, const CarModel &car)
{
    int deg = 0;
    if (car.bleConnected && car.climateOn)
    {
        int clampedTemp = constrain(car.driverTemp, TEMP_MIN, TEMP_MAX);
        deg = map(clampedTemp, TEMP_MIN, TEMP_MAX, 0, 360);
    }

    drawHmiRing(canvas, deg, car.bleConnected && car.climateOn, COL_AMBER_BG, COL_AMBER);

    // Фоновый приглушённый термометр по центру
    CarIcons::drawThermometer(canvas, 120, 120, 192, COL_BORDER);

    uint16_t tempCol = !car.bleConnected ? COL_MUTED : (car.climateOn ? COL_TEXT : COL_MUTED);
    canvas.setTextDatum(MC_DATUM);

    if (!car.bleConnected)
    {
        canvas.setTextFont(4);
        canvas.setTextSize(1.4f);
        canvas.setTextColor(COL_MUTED);
        canvas.drawString("--", 120, 120);
        canvas.setTextSize(1.0f);
        return;
    }

    char tempBuf[4];
    snprintf(tempBuf, sizeof(tempBuf), "%02d", car.driverTemp);
    canvas.setTextFont(7);
    canvas.setTextSize(1.65f);
    canvas.setTextColor(tempCol);
    canvas.drawString(tempBuf, 120, 122);

    int textW = canvas.textWidth(tempBuf);
    int degX = 120 + textW / 2 + 10;
    int degY = 92;
    canvas.fillSmoothCircle(degX, degY, 6, tempCol);
    canvas.fillSmoothCircle(degX, degY, 3, COL_BG);

    canvas.setTextSize(1.0f);
}

int ClimateScreen::onEncoder(CarModel &car, int diff, unsigned long now, bool &needRedraw)
{
    if (!car.bleConnected || !car.climateOn)
        return 0;

    int prevTemp = car.driverTemp;
    car.driverTemp = constrain(car.driverTemp + diff, TEMP_MIN, TEMP_MAX);
    int actualSteps = car.driverTemp - prevTemp;

    if (actualSteps != 0)
    {
        car.lockTempUntil = now + ECHO_LOCK_MS;
        beepClick();
        needRedraw = true;
    }
    return actualSteps;
}

void ClimateScreen::onClick(CarModel &car, BleBridge &bridge, int x, int y, bool &needRedraw)
{
    (void)x;
    (void)y;
    if (!car.bleConnected)
        return;

    car.climateOn = !car.climateOn;
    bridge.sendCommand("climate_toggle", 1);
    beepConfirm();
    needRedraw = true;
}

void ClimateScreen::onHold(CarModel &car, BleBridge &bridge, unsigned long now, bool &needRedraw)
{
    (void)now;
    if (!car.bleConnected)
        return;

    car.climateOn = !car.climateOn;
    bridge.sendCommand("climate_toggle", 1);
    beepConfirm();
    needRedraw = true;
}
