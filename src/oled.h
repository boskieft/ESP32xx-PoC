#pragma once
/*
***********************************************************************************************************************
    OLED Display

    Show text lines on a small OLED display

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include <U8g2lib.h>

void startOled(void);

void oledSetVisible(bool isVisible);
void oledShowLine(const char *line);
void oledClearDisplay(void);