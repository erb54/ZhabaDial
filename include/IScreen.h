#pragma once
#include <M5Dial.h>
#include "CarModel.h"
#include "BleBridge.h"

class IScreen
{
public:
    virtual ~IScreen() = default;

    // Заголовок экрана (nullptr — без заголовка)
    virtual const char *title() const = 0;

    // Фоновый тик экрана (плавная анимация колец, автоскрытие HUD)
    virtual void tick(const CarModel &car, unsigned long now, bool &needRedraw)
    {
    }

    // Отрисовка содержимого экрана
    virtual void draw(M5Canvas &canvas, const CarModel &car) = 0;

    // Поворот энкодера: возвращает число реальных шагов (или 0)
    virtual int onEncoder(CarModel &car, int diff, unsigned long now, bool &needRedraw)
    {
        return 0;
    }

    // Одиночный тап по экрану
    virtual void onClick(CarModel &car, BleBridge &bridge, int x, int y, bool &needRedraw)
    {
    }

    // Длительное удержание (hold)
    virtual void onHold(CarModel &car, BleBridge &bridge, unsigned long now, bool &needRedraw)
    {
    }

    // Непрерывное отслеживание пальца
    virtual void onTouch(CarModel &car, BleBridge &bridge, bool isPressed, bool wasPressed, int x, int y, unsigned long now, bool &needRedraw)
    {
    }

    // Блокирует ли экран автовозврат в MEDIA
    virtual bool isBusy() const
    {
        return false;
    }

    // Сброс временного состояния при уходе с экрана или потере BLE
    virtual void onLeave()
    {
    }
};
