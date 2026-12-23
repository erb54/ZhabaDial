#pragma once
#include "IScreen.h"

class ClimateScreen : public IScreen
{
public:
    const char *title() const override { return nullptr; }
    void draw(M5Canvas &canvas, const CarModel &car) override;
    int onEncoder(CarModel &car, int diff, unsigned long now, bool &needRedraw) override;
    void onClick(CarModel &car, BleBridge &bridge, int x, int y, bool &needRedraw) override;
    void onHold(CarModel &car, BleBridge &bridge, unsigned long now, bool &needRedraw) override;
};