#pragma once
#include <M5Dial.h>

namespace ScreenBackgrounds
{
    inline void draw(M5Canvas &canvas, int modeIndex)
    {
        (void)modeIndex;
        canvas.fillSprite(TFT_BLACK);
    }
}
