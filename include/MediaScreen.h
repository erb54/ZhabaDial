#pragma once
#include "IScreen.h"

class MediaScreen : public IScreen
{
public:
    const char *title() const override { return nullptr; }
    void onLeave() override
    {
        _touchStartQuad = -1;
        _pressedQuad = -1;
        _holdHandled = false;
        _hudUntilMs = 0;
    }
    void tick(const CarModel &car, unsigned long now, bool &needRedraw) override;
    void draw(M5Canvas &canvas, const CarModel &car) override;
    int onEncoder(CarModel &car, int diff, unsigned long now, bool &needRedraw) override;
    void onTouch(CarModel &car, BleBridge &bridge, bool isPressed, bool wasPressed, int x, int y, unsigned long now, bool &needRedraw) override;
    void onClick(CarModel &car, BleBridge &bridge, int x, int y, bool &needRedraw) override;
    void onHold(CarModel &car, BleBridge &bridge, unsigned long now, bool &needRedraw) override;

private:
    int _touchStartX = 0;
    int _touchStartY = 0;
    int _touchStartQuad = -1;
    int _pressedQuad = -1;
    unsigned long _pressUntilMs = 0;
    unsigned long _hudUntilMs = 0;
    bool _holdHandled = false;

    int hitTestQuad(int x, int y) const;
    void triggerQuadAction(int quad, CarModel &car, BleBridge &bridge, bool &needRedraw);
};
